use std::io::Write;
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};

fn fixtures(kind: &str) -> Vec<PathBuf> {
    let dir = Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("tests/fixtures")
        .join(kind);
    let mut fixtures: Vec<PathBuf> = std::fs::read_dir(dir)
        .into_iter()
        .flatten()
        .flatten()
        .map(|entry| entry.path())
        .filter(|path| {
            path.extension().is_some_and(|extension| extension == "c")
                && !path.to_string_lossy().ends_with(".tgt.c")
        })
        .collect();
    fixtures.sort();
    fixtures
}

fn directive_args(source: &str, directive: &str) -> Vec<String> {
    source
        .lines()
        .filter_map(|line| line.trim().strip_prefix(directive))
        .flat_map(str::split_whitespace)
        .map(str::to_owned)
        .collect()
}

fn refine_target(fixture: &Path) -> Result<PathBuf, String> {
    ["tgt.c", "tgt.ir"]
        .into_iter()
        .map(|extension| fixture.with_extension(extension))
        .find(|path| path.exists())
        .ok_or_else(|| "no .tgt.c or .tgt.ir next to the fixture".to_owned())
}

fn check(fixture: &Path, command: &str) -> Result<(), String> {
    let source = std::fs::read_to_string(fixture).map_err(|e| e.to_string())?;
    let mut run = Command::new(env!("CARGO_BIN_EXE_slate-ephyra"));
    run.arg(command).arg(fixture);
    if command == "refine" {
        run.arg(refine_target(fixture)?)
            .args(directive_args(&source, "// REFINE-ARGS:"));
    } else {
        run.args(directive_args(&source, "// INTERP-ARGS:"));
    }
    let output = run.output().map_err(|e| e.to_string())?;
    if !output.stderr.is_empty() {
        return Err(String::from_utf8_lossy(&output.stderr).into_owned());
    }
    let filecheck = std::env::var("SLATE_FILECHECK").unwrap_or_else(|_| "FileCheck".into());
    let mut child = Command::new(filecheck)
        .args(["--match-full-lines", "--input-file=-"])
        .arg(fixture)
        .stdin(Stdio::piped())
        .stderr(Stdio::piped())
        .spawn()
        .map_err(|e| e.to_string())?;
    if let Some(mut stdin) = child.stdin.take() {
        stdin.write_all(&output.stdout).map_err(|e| e.to_string())?;
    }
    let result = child.wait_with_output().map_err(|e| e.to_string())?;
    if result.status.success() {
        Ok(())
    } else {
        Err(String::from_utf8_lossy(&result.stderr).into_owned())
    }
}

fn run_all(command: &str) {
    let fixtures = fixtures(command);
    assert!(!fixtures.is_empty(), "no {command} fixtures found");
    let failures: Vec<String> = fixtures
        .iter()
        .filter_map(|fixture| {
            check(fixture, command)
                .err()
                .map(|error| format!("{}:\n{error}", fixture.display()))
        })
        .collect();
    assert!(failures.is_empty(), "{}", failures.join("\n"));
}

#[test]
fn interp_filecheck() {
    run_all("interp");
}

#[test]
fn refine_filecheck() {
    run_all("refine");
}
