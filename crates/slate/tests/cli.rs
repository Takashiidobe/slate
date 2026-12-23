mod support;

use std::hash::{Hash, Hasher};
use std::path::{Path, PathBuf};
use std::process::Command;

const LANE: &str = "x86_64-unknown-linux-gnu";

fn tests_dir() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).join("tests")
}

fn fixtures() -> PathBuf {
    tests_dir().join("fixtures.cli")
}

fn work() -> PathBuf {
    support::paths::target_dir().join("difftest-generated/cli")
}

enum Step {
    Run(String),
    Dump(String),
    Copy(String, String),
    Cwd(String),
    CargoRun(String),
    Clang(String),
}

struct Case {
    env: Vec<(String, String)>,
    unset: Vec<String>,
    steps: Vec<Step>,
}

fn parse_case(text: &str) -> Case {
    let mut case = Case {
        env: Vec::new(),
        unset: Vec::new(),
        steps: Vec::new(),
    };
    for line in text.lines() {
        let Some((name, rest)) = line
            .strip_prefix("// cli-")
            .and_then(|line| line.split_once(':'))
        else {
            continue;
        };
        let rest = rest.trim().to_string();
        match name {
            "env" => {
                let (key, value) = rest.split_once('=').expect("cli-env: KEY=VALUE");
                case.env.push((key.to_string(), value.to_string()));
            }
            "unset" => case.unset.push(rest),
            "run" => case.steps.push(Step::Run(rest)),
            "dump" => case.steps.push(Step::Dump(rest)),
            "cwd" => case.steps.push(Step::Cwd(rest)),
            "cargo-run" => case.steps.push(Step::CargoRun(rest)),
            "clang" => case.steps.push(Step::Clang(rest)),
            "copy" => {
                let (source, destination) = rest.split_once(' ').expect("cli-copy: SRC DST");
                case.steps.push(Step::Copy(
                    source.to_string(),
                    destination.trim().to_string(),
                ));
            }
            other => panic!("unknown directive cli-{other}"),
        }
    }
    case
}

fn substitute(text: &str, case_work: &Path) -> String {
    text.replace("{fixtures}", &fixtures().display().to_string())
        .replace(
            "{matrix}",
            &tests_dir().join("fixtures.matrix").display().to_string(),
        )
        .replace("{work}", &case_work.display().to_string())
}

fn transcript(case: &Case, case_work: &Path) -> Result<String, String> {
    let _ = std::fs::remove_dir_all(case_work);
    std::fs::create_dir_all(case_work).map_err(|e| format!("create work: {e}"))?;
    let mut cwd = fixtures();
    let mut text = String::new();
    for step in &case.steps {
        match step {
            Step::Cwd(path) => cwd = PathBuf::from(substitute(path, case_work)),
            Step::Copy(source, destination) => {
                let source = substitute(source, case_work);
                let contents =
                    std::fs::read_to_string(&source).map_err(|e| format!("read {source}: {e}"))?;
                let destination = substitute(destination, case_work);
                std::fs::write(&destination, substitute(&contents, case_work))
                    .map_err(|e| format!("write {destination}: {e}"))?;
            }
            Step::Dump(path) => {
                let contents = std::fs::read_to_string(substitute(path, case_work))
                    .unwrap_or_else(|_| "<missing>\n".into());
                text.push_str(&format!("file {path}\n{contents}"));
            }
            Step::Run(args) => {
                let mut command = Command::new(env!("CARGO_BIN_EXE_slate"));
                command
                    .args(substitute(args, case_work).split_whitespace())
                    .current_dir(&cwd)
                    .env("SLATE_SYSROOTS", slate_parser::sysroot::root())
                    .env_remove("SLATE_TARGET")
                    .env_remove("SLATE_CLANG_ARGS");
                for key in &case.unset {
                    command.env_remove(key);
                }
                for (key, value) in &case.env {
                    command.env(key, substitute(value, case_work));
                }
                let output = command.output().map_err(|e| format!("run slate: {e}"))?;
                text.push_str(&format!(
                    "$ slate {args}\n{}{}exit: {}\n",
                    String::from_utf8_lossy(&output.stdout),
                    String::from_utf8_lossy(&output.stderr),
                    output.status.code().unwrap_or(-1)
                ));
            }
            Step::CargoRun(dir) => {
                let target_dir = support::test_cache_root().join(format!(
                    "cli-{}",
                    case_work.file_name().unwrap().to_string_lossy()
                ));
                let crate_dir = PathBuf::from(substitute(dir, case_work));
                let build = support::build_project_with(
                    Command::new(std::env::var("SLATE_CARGO").unwrap_or_else(|_| "cargo".into()))
                        .args(["build", "--quiet", "--release"])
                        .current_dir(&crate_dir),
                    &crate_dir,
                    &target_dir,
                    None,
                    "release",
                )?;
                let output = Command::new(build.single_executable()?)
                    .current_dir(&crate_dir)
                    .output()
                    .map_err(|e| format!("run {dir}: {e}"))?;
                text.push_str(&format!("$ cargo run {dir}\n{}", program_output(&output)));
            }
            Step::Clang(args) => {
                let binary = case_work.join("clang.out");
                let build = Command::new("clang")
                    .args(substitute(args, case_work).split_whitespace())
                    .arg("-o")
                    .arg(&binary)
                    .current_dir(&cwd)
                    .output()
                    .map_err(|e| format!("run clang: {e}"))?;
                let output = if build.status.success() {
                    Command::new(&binary)
                        .output()
                        .map_err(|e| format!("run C program: {e}"))?
                } else {
                    build
                };
                text.push_str(&format!("$ clang {args}\n{}", program_output(&output)));
            }
        }
    }
    Ok(text)
}

fn program_output(output: &std::process::Output) -> String {
    let stderr = if output.status.success() {
        String::new()
    } else {
        String::from_utf8_lossy(&output.stderr).into_owned()
    };
    format!(
        "{}{stderr}exit: {}\n",
        String::from_utf8_lossy(&output.stdout),
        output.status.code().unwrap_or(-1)
    )
}

fn hash_tree(dir: &Path, hasher: &mut std::hash::DefaultHasher) {
    let Ok(entries) = std::fs::read_dir(dir) else {
        return;
    };
    let mut paths: Vec<PathBuf> = entries.flatten().map(|entry| entry.path()).collect();
    paths.sort();
    for path in paths {
        if path.is_dir() {
            hash_tree(&path, hasher);
        } else {
            path.hash(hasher);
            std::fs::read(&path).unwrap_or_default().hash(hasher);
        }
    }
}

fn inputs_hash() -> String {
    let mut hasher = std::hash::DefaultHasher::new();
    let mut dirs: Vec<PathBuf> = std::fs::read_dir(fixtures())
        .expect("read cli fixtures")
        .flatten()
        .map(|entry| entry.path())
        .filter(|path| path.is_dir())
        .collect();
    dirs.sort();
    for dir in dirs {
        hash_tree(&dir, &mut hasher);
    }
    hash_tree(&tests_dir().join("fixtures.matrix"), &mut hasher);
    format!("{:016x}", hasher.finish())
}

fn cli_fixture(source: &Path, inputs: &str) -> Result<(), String> {
    let stem = source.file_stem().unwrap().to_string_lossy().into_owned();
    let text = std::fs::read_to_string(source).map_err(|e| format!("read: {e}"))?;
    let dir = work().join(LANE);
    std::fs::create_dir_all(&dir).map_err(|e| format!("create {}: {e}", dir.display()))?;
    let generated = dir.join(format!("{stem}.generated.rs"));
    let marker = dir.join(format!("{stem}.runtime-ok"));
    let key = support::translation_key(source, &[inputs.to_string()]);
    let cached = key
        .as_ref()
        .filter(|key| std::fs::read_to_string(&marker).is_ok_and(|old| old == **key))
        .and_then(|_| std::fs::read_to_string(&generated).ok());
    let output = match cached {
        Some(output) => output,
        None => {
            let output = transcript(&parse_case(&text), &work().join("work").join(&stem))?;
            std::fs::write(&generated, &output).map_err(|e| format!("write output: {e}"))?;
            std::fs::write(&marker, key.unwrap_or_default())
                .map_err(|e| format!("write marker: {e}"))?;
            output
        }
    };
    support::filecheck::check_generated_rust(
        source,
        &text,
        &output,
        LANE,
        &dir.join("filecheck").join(&stem),
    )
}

#[test]
fn cli_filecheck() {
    let filter = std::env::var("SLATE_DIFF_FIXTURE").ok();
    let mut sources: Vec<PathBuf> = std::fs::read_dir(fixtures())
        .expect("read cli fixtures")
        .map(|entry| entry.expect("cli fixture").path())
        .filter(|path| path.extension().is_some_and(|extension| extension == "c"))
        .filter(|path| {
            filter
                .as_deref()
                .is_none_or(|filter| path.file_stem().is_some_and(|stem| stem == filter))
        })
        .collect();
    sources.sort();
    assert!(!sources.is_empty(), "no cli fixtures selected");
    let inputs = inputs_hash();
    let failures: Vec<String> = support::parallel_map(&sources, |source| {
        cli_fixture(source, &inputs)
            .err()
            .map(|error| format!("{}: {error}", source.display()))
    })
    .into_iter()
    .flatten()
    .collect();
    assert!(failures.is_empty(), "{}", failures.join("\n"));
}
