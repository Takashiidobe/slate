use std::io::Write;
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};

const ARGS: &str = "// INTERP-ARGS:";

fn fixtures() -> Vec<PathBuf> {
    let dir = Path::new(env!("CARGO_MANIFEST_DIR")).join("tests/fixtures/interp");
    let mut fixtures: Vec<PathBuf> = std::fs::read_dir(dir)
        .into_iter()
        .flatten()
        .flatten()
        .map(|entry| entry.path())
        .filter(|path| path.extension().is_some_and(|extension| extension == "c"))
        .collect();
    fixtures.sort();
    fixtures
}

fn check(fixture: &Path) -> Result<(), String> {
    let source = std::fs::read_to_string(fixture).map_err(|e| e.to_string())?;
    let args: Vec<&str> = source
        .lines()
        .filter_map(|line| line.trim().strip_prefix(ARGS))
        .flat_map(str::split_whitespace)
        .collect();
    let output = Command::new(env!("CARGO_BIN_EXE_slate-ephyra"))
        .arg("interp")
        .arg(fixture)
        .args(&args)
        .output()
        .map_err(|e| e.to_string())?;
    if !output.status.success() {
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

#[test]
fn interp_filecheck() {
    let fixtures = fixtures();
    assert!(!fixtures.is_empty(), "no interpreter fixtures found");
    let failures: Vec<String> = fixtures
        .iter()
        .filter_map(|fixture| {
            check(fixture)
                .err()
                .map(|error| format!("{}:\n{error}", fixture.display()))
        })
        .collect();
    assert!(failures.is_empty(), "{}", failures.join("\n"));
}
