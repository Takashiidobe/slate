use crate::fuzz_ir::{Generator, Mode};
use crate::interp::{Interpreter, ReturnVal, Scalar};
use crate::pack::{self, Call, Case};
use crate::refine;
use crate::rustc::{Emit, Runtime, parallel};
use c2rust::backend::rust_ast::{Item, Visibility};
use std::collections::HashMap;
use std::path::PathBuf;
use std::time::{Duration, Instant};

const EDGE_LIMIT: usize = 32;
const MULTI_TIMEOUT: Duration = Duration::from_secs(60);

struct Options {
    seed: u64,
    cases: u64,
    depth: u32,
    mode: Mode,
    inputs: usize,
    pack: usize,
    jobs: usize,
    target: String,
    object_only: bool,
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
        target: "x86_64-unknown-linux-gnu".into(),
        object_only: false,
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
            "--target" => options.target = value()?,
            "--out" => options.out = Some(PathBuf::from(value()?)),
            "--object-only" => options.object_only = true,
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

fn spell(value: &Scalar) -> String {
    match value {
        Scalar::Int(int) if int.ty.boolean => (int.value != 0.into()).to_string(),
        Scalar::Int(int) => int.value.to_string(),
        Scalar::Float(float) => float.to_string(),
    }
}

fn prepare(generator: &Generator, options: &Options, seed: u64) -> Prepared {
    let (mut module, _) = generator.generate_mode(options.mode, seed, options.depth);
    if let Err(error) = slate_fuzz::validate(&module) {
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
        let line = match interpreter.run(tested, input.clone()) {
            Ok(ReturnVal::Scalar(value)) => spell(&value),
            Ok(ReturnVal::Void) => "()".into(),
            _ => continue,
        };
        expected.arguments.extend(input.iter().map(spell));
        expected.lines.push(line);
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

fn sections(stdout: &str) -> HashMap<usize, Vec<&str>> {
    let mut sections: HashMap<usize, Vec<&str>> = HashMap::new();
    let mut current = None;
    for line in stdout.lines() {
        if let Some(case) = line.strip_prefix('#').and_then(|case| case.parse().ok()) {
            current = Some(case);
            sections.entry(case).or_default();
        } else if let Some(case) = current {
            sections.entry(case).or_default().push(line);
        }
    }
    sections
}

fn compare(expect: &Expected, lines: &[&str], success: bool, stderr: &str) -> Option<String> {
    let first = expect
        .lines
        .iter()
        .zip(&expect.inputs)
        .enumerate()
        .find(|(index, (line, _))| lines.get(*index) != Some(&line.as_str()));
    if let Some((index, (line, input))) = first {
        let input: Vec<String> = input.iter().map(ToString::to_string).collect();
        return Some(format!(
            "input ({}) expected {line}, got {}",
            input.join(", "),
            lines.get(index).copied().unwrap_or("nothing"),
        ));
    }
    (!success || lines.len() != expect.lines.len()).then(|| {
        format!(
            "{} lines for {} inputs: {stderr}",
            lines.len(),
            expect.lines.len()
        )
    })
}

pub fn fuzz(raw: impl Iterator<Item = String>) -> Result<(), String> {
    let options = parse(raw)?;
    let target = slate_ir::target_info::TargetInfo::for_triple(&options.target)
        .map_err(|e| format!("--target {}: {e}", options.target))?;
    let total = Instant::now();
    let runtime = Runtime::prepare(
        &options.target,
        options.debug_assertions,
        options.object_only,
    )?;
    let replay = |seed: u64| {
        format!(
            "replay: slate-fuzz fuzz-lowering --target {}{} --seed {seed} --cases 1 --depth {} --mode {} --out DIR",
            options.target,
            if runtime.build_mode() == Emit::Object {
                " --object-only"
            } else {
                ""
            },
            options.depth,
            options.mode.name()
        )
    };
    let mut findings = Vec::new();

    let started = Instant::now();
    let generator = Generator::for_target(target);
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
    let emit = runtime.build_mode();
    let outcomes = parallel(&jobs, options.jobs, |(batch, name)| {
        pack::build(&runtime, emit, batch, &dir, name)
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

    if !runtime.can_run() {
        let mode = if emit == Emit::Object {
            "object compilation"
        } else {
            "build"
        };
        println!(
            "{}: {mode} only, no execution, {} findings",
            options.target,
            findings.len()
        );
        return report(&findings);
    }

    let started = Instant::now();
    let binaries: Vec<(&pack::Built, PathBuf)> = outcomes
        .iter()
        .flat_map(|outcome| &outcome.built)
        .filter_map(|built| Some((built, built.binary.clone()?)))
        .collect();
    let batched = parallel(&binaries, options.jobs, |(built, binary)| {
        let mut arguments = vec!["multi".to_string()];
        for (index, name) in built.names.iter().enumerate() {
            let case = &expected[name].arguments;
            arguments.extend([index.to_string(), case.len().to_string()]);
            arguments.extend(case.iter().cloned());
        }
        runtime.run_cases(binary, &arguments, MULTI_TIMEOUT)
    });
    let mut processes = binaries.len();
    let mut suspects: Vec<(&str, PathBuf, Vec<String>)> = Vec::new();
    let mut inputs = 0;
    let mut cases_run = 0;
    for ((built, binary), output) in binaries.iter().zip(batched) {
        cases_run += built.names.len();
        let output = output?.filter(|output| output.status.success());
        let stdout = output
            .as_ref()
            .map(|output| String::from_utf8_lossy(&output.stdout).into_owned());
        let sections = stdout.as_deref().map(sections).unwrap_or_default();
        for (index, name) in built.names.iter().enumerate() {
            let expect = &expected[name];
            inputs += expect.inputs.len();
            let clean = sections
                .get(&index)
                .is_some_and(|lines| compare(expect, lines, true, "").is_none());
            if !clean {
                let mut arguments = vec![index.to_string()];
                arguments.extend(expect.arguments.iter().cloned());
                suspects.push((name.as_str(), binary.clone(), arguments));
            }
        }
    }
    processes += suspects.len();
    let alone = parallel(&suspects, options.jobs, |(_, binary, arguments)| {
        runtime.run_cases(binary, arguments, Duration::from_secs(5))
    });
    for ((name, _, _), output) in suspects.iter().zip(alone) {
        let expect = &expected[*name];
        let mismatch = match output? {
            None => Some("timed out".to_string()),
            Some(output) => {
                let stdout = String::from_utf8_lossy(&output.stdout);
                let lines: Vec<&str> = stdout.lines().collect();
                let stderr = String::from_utf8_lossy(&output.stderr);
                compare(expect, &lines, output.status.success(), stderr.trim())
                    .map(|mismatch| format!("{mismatch} (exit {})", output.status))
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
        "ran {cases_run} cases ({inputs} inputs, {processes} processes) in {elapsed:.2}s ({:.1} cases/s)",
        cases_run as f64 / elapsed
    );
    let total = total.elapsed().as_secs_f64();
    println!(
        "{}: {} seeds end to end in {total:.2}s ({:.1} seeds/s, {:.1} run cases/s), {} findings",
        options.target,
        options.cases,
        options.cases as f64 / total,
        cases_run as f64 / total,
        findings.len()
    );
    report(&findings)
}

fn report(findings: &[String]) -> Result<(), String> {
    for finding in findings {
        println!("FINDING {finding}");
    }
    if findings.is_empty() {
        Ok(())
    } else {
        Err(format!("{} findings", findings.len()))
    }
}

#[test]
#[ignore = "requires the Windows Rust targets, MSVC, Windows SDK, lld-link and Wine"]
fn windows_lowering() {
    for arch in ["x86_64", "i686", "aarch64"] {
        let triple = format!("{arch}-pc-windows-msvc");
        fuzz(
            [
                "--target", &triple, "--mode", "expr", "--seed", "200", "--cases", "100",
            ]
            .into_iter()
            .map(String::from),
        )
        .unwrap();
    }
}
