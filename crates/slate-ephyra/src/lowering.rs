use crate::fuzz_ir::{Generator, Mode};
use crate::interp::{Interpreter, Scalar};
use crate::pack::{self, Call, Case};
use crate::refine;
use crate::rustc::{Emit, Runtime, parallel};
use c2rust::backend::rust_ast::{Item, Visibility};
use std::collections::HashMap;
use std::path::PathBuf;
use std::time::{Duration, Instant};

const EDGE_LIMIT: usize = 32;

struct Options {
    seed: u64,
    cases: u64,
    depth: u32,
    mode: Mode,
    inputs: usize,
    pack: usize,
    jobs: usize,
    debug_assertions: bool,
    out: Option<PathBuf>,
}

fn parse(mut raw: impl Iterator<Item = String>) -> Result<Options, String> {
    let mut options = Options {
        seed: 0,
        cases: 200,
        depth: 5,
        mode: Mode::ControlFlow,
        inputs: 8,
        pack: 70,
        jobs: std::thread::available_parallelism().map_or(1, usize::from),
        debug_assertions: false,
        out: None,
    };
    while let Some(flag) = raw.next() {
        let mut value = || raw.next().ok_or_else(|| format!("{flag} requires a value"));
        let number = |text: String| {
            text.parse::<u64>()
                .map_err(|_| format!("{flag} requires an unsigned integer"))
        };
        match flag.as_str() {
            "--seed" => options.seed = number(value()?)?,
            "--cases" => options.cases = number(value()?)?,
            "--depth" => options.depth = number(value()?)?.clamp(1, 5) as u32,
            "--mode" => options.mode = Mode::parse(&value()?)?,
            "--inputs" => options.inputs = number(value()?)? as usize,
            "--pack" => options.pack = number(value()?)?.max(1) as usize,
            "--jobs" => options.jobs = number(value()?)?.max(1) as usize,
            "--out" => options.out = Some(PathBuf::from(value()?)),
            "--debug-assertions" => options.debug_assertions = true,
            _ => return Err(format!("unknown fuzz-lowering option {flag}")),
        }
    }
    Ok(options)
}

struct Expected {
    seed: u64,
    arguments: Vec<String>,
    lines: Vec<String>,
    inputs: Vec<Vec<Scalar>>,
}

enum Prepared {
    Case(Case, Expected),
    Excluded,
    Finding(String),
}

fn spell(value: &Option<Scalar>) -> String {
    match value {
        None => "()".into(),
        Some(Scalar::Int(int)) if int.ty.boolean => (int.value != 0.into()).to_string(),
        Some(Scalar::Int(int)) => int.value.to_string(),
        Some(Scalar::Float(float)) => float.to_string(),
    }
}

fn prepare(generator: &Generator, options: &Options, seed: u64) -> Prepared {
    let (mut module, _) = generator.generate_mode(options.mode, seed, options.depth);
    if let Err(error) = slate_ephyra::validate(&module) {
        return Prepared::Finding(format!("generated invalid IR: {error}"));
    }
    let function = format!("test_{seed}");
    module.functions[0].value.name = function.clone();
    let mut interpreter = Interpreter::new(&module);
    let tested = &module.functions[0].value;
    let Ok(parameters) = interpreter.parameter_types(tested) else {
        return Prepared::Excluded;
    };
    let mut expected = Expected {
        seed,
        arguments: Vec::new(),
        lines: Vec::new(),
        inputs: Vec::new(),
    };
    let inputs = refine::Options {
        random: options.inputs,
        seed,
        exhaustive_bits: 0,
        edge_limit: EDGE_LIMIT,
    };
    for input in refine::inputs(&parameters, &inputs) {
        let Ok(value) = interpreter.run(tested, input.clone()) else {
            continue;
        };
        expected
            .arguments
            .extend(input.iter().map(|scalar| spell(&Some(scalar.clone()))));
        expected.lines.push(spell(&value));
        expected.inputs.push(input);
    }
    if expected.inputs.is_empty() {
        return Prepared::Excluded;
    }
    let files = slate_parser::files::Files::default();
    let name = format!("s{seed}");
    match c2rust::api::lower_module_entry(&module, &files, &name) {
        Ok(mut program) => {
            let Some(tested) = program.items.iter_mut().find_map(|item| match item {
                Item::Fn(definition) if definition.name == function => Some(definition),
                _ => None,
            }) else {
                return Prepared::Finding(format!("lowered program has no fn {function}"));
            };
            tested.vis = Visibility::Pub;
            Prepared::Case(
                Case {
                    name,
                    program,
                    call: Some(Call {
                        function,
                        arity: parameters.len(),
                    }),
                },
                expected,
            )
        }
        Err(error) => Prepared::Finding(format!("lowering failed: {error}")),
    }
}

pub fn fuzz(raw: impl Iterator<Item = String>) -> Result<(), String> {
    let options = parse(raw)?;
    let runtime = Runtime::prepare("x86_64-unknown-linux-gnu", options.debug_assertions)?;
    let replay = |seed: u64| {
        format!(
            "replay: slate-ephyra fuzz-ir --seed {seed} --depth {} --mode {} --dump",
            options.depth,
            options.mode.name()
        )
    };
    let mut findings = Vec::new();

    let started = Instant::now();
    let generator = Generator::new();
    let seeds: Vec<u64> = (0..options.cases)
        .map(|offset| options.seed.wrapping_add(offset))
        .collect();
    let prepared = parallel(&seeds, options.jobs, |&seed| {
        prepare(&generator, &options, seed)
    });
    let mut cases = Vec::new();
    let mut expected = HashMap::new();
    let mut excluded = 0;
    for (seed, prepared) in seeds.iter().zip(prepared) {
        match prepared {
            Prepared::Case(case, expect) => {
                expected.insert(case.name.clone(), expect);
                cases.push(case);
            }
            Prepared::Excluded => excluded += 1,
            Prepared::Finding(finding) => {
                findings.push(format!("seed {seed}: {finding}\n{}", replay(*seed)))
            }
        }
    }
    let lowered = cases.len();
    println!(
        "lowered {lowered}/{} cases ({excluded} without defined inputs) in {:.2}s",
        options.cases,
        started.elapsed().as_secs_f64()
    );

    let scratch;
    let dir = match &options.out {
        Some(out) => {
            std::fs::create_dir_all(out).map_err(|e| format!("create {}: {e}", out.display()))?;
            out.clone()
        }
        None => {
            scratch = tempfile::tempdir().map_err(|e| format!("tempdir: {e}"))?;
            scratch.path().to_path_buf()
        }
    };
    let started = Instant::now();
    let batches = pack::pack(cases, options.pack);
    let names: Vec<String> = (0..batches.len()).map(|i| format!("lower{i}")).collect();
    let jobs: Vec<(&pack::Batch, &String)> = batches.iter().zip(&names).collect();
    let outcomes = parallel(&jobs, options.jobs, |(batch, name)| {
        pack::build(&runtime, Emit::Build, batch, &dir, name)
    })
    .into_iter()
    .collect::<Result<Vec<_>, _>>()?;
    println!(
        "built {lowered} cases in {} crates ({} rustc runs) in {:.2}s",
        batches.len(),
        outcomes
            .iter()
            .map(|outcome| outcome.compiles)
            .sum::<usize>(),
        started.elapsed().as_secs_f64()
    );
    for failure in outcomes.iter().flat_map(|outcome| &outcome.failures) {
        let seed = expected[&failure.name].seed;
        findings.push(format!(
            "seed {seed}: lowered Rust does not build\n{}\n{}",
            failure.error,
            replay(seed)
        ));
    }

    let started = Instant::now();
    let runs: Vec<(&str, PathBuf, Vec<String>)> = outcomes
        .iter()
        .flat_map(|outcome| &outcome.built)
        .filter_map(|built| Some((built, built.binary.clone()?)))
        .flat_map(|(built, binary)| {
            let expected = &expected;
            built.names.iter().enumerate().map(move |(index, name)| {
                let mut arguments = vec![index.to_string()];
                arguments.extend(expected[name].arguments.iter().cloned());
                (name.as_str(), binary.clone(), arguments)
            })
        })
        .collect();
    let outputs = parallel(&runs, options.jobs, |(_, binary, arguments)| {
        runtime.run(binary, arguments, Duration::from_secs(5))
    });
    let mut inputs = 0;
    for ((name, _, _), output) in runs.iter().zip(outputs) {
        let expect = &expected[*name];
        inputs += expect.inputs.len();
        let mismatch = match output? {
            None => Some("timed out".to_string()),
            Some(output) => {
                let stdout = String::from_utf8_lossy(&output.stdout);
                let lines: Vec<&str> = stdout.lines().collect();
                let first = expect
                    .lines
                    .iter()
                    .zip(&expect.inputs)
                    .enumerate()
                    .find(|(index, (line, _))| lines.get(*index) != Some(&line.as_str()));
                match first {
                    Some((index, (line, input))) => Some(format!(
                        "input ({}) expected {line}, got {}",
                        input
                            .iter()
                            .map(ToString::to_string)
                            .collect::<Vec<_>>()
                            .join(", "),
                        lines.get(index).copied().unwrap_or("nothing"),
                    )),
                    None if !output.status.success() || lines.len() != expect.lines.len() => {
                        Some(format!(
                            "exit {}, {} lines for {} inputs: {}",
                            output.status,
                            lines.len(),
                            expect.lines.len(),
                            String::from_utf8_lossy(&output.stderr).trim()
                        ))
                    }
                    None => None,
                }
            }
        };
        if let Some(mismatch) = mismatch {
            findings.push(format!(
                "seed {}: lowered Rust differs from the interpreter: {mismatch}\n{}",
                expect.seed,
                replay(expect.seed)
            ));
        }
    }
    let elapsed = started.elapsed().as_secs_f64();
    println!(
        "ran {} cases ({inputs} inputs) in {elapsed:.2}s ({:.1} cases/s)",
        runs.len(),
        runs.len() as f64 / elapsed
    );
    for finding in &findings {
        println!("FINDING {finding}");
    }
    if findings.is_empty() {
        Ok(())
    } else {
        Err(format!("{} findings", findings.len()))
    }
}
