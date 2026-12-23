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
            path.extension().is_some_and(|extension| {
                extension == "c" || (matches!(kind, "lift" | "interp") && extension == "ir")
            }) && !path.to_string_lossy().ends_with(".tgt.c")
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
    let mut run = Command::new(env!("CARGO_BIN_EXE_slate-fuzz"));
    run.arg(command).arg(fixture);
    if command == "refine" {
        run.arg(refine_target(fixture)?)
            .args(directive_args(&source, "// REFINE-ARGS:"));
    } else if command == "passes" {
        run.args(directive_args(&source, "// PASSES-ARGS:"));
    } else {
        run.args(directive_args(&source, "// INTERP-ARGS:"));
    }
    let output = run.output().map_err(|e| e.to_string())?;
    if !output.stderr.is_empty() {
        return Err(String::from_utf8_lossy(&output.stderr).into_owned());
    }
    let filecheck = std::env::var("SLATE_FILECHECK").unwrap_or_else(|_| "FileCheck".into());
    let mut filecheck_command = Command::new(filecheck);
    if command == "lift" {
        filecheck_command.arg("--check-prefix=LIFT");
    }
    let mut child = filecheck_command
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

fn expected_outcomes(source: &str) -> Vec<(String, String)> {
    source
        .lines()
        .filter_map(|line| {
            let rest = line
                .strip_prefix("// CHECK: @")
                .or_else(|| line.strip_prefix("// CHECK-NEXT: @"))?;
            let (name, outcome) = rest.split_once(": ")?;
            Some((name.to_owned(), outcome.to_owned()))
        })
        .collect()
}

fn outcome_class(outcome: &str) -> String {
    if outcome.starts_with("return") {
        return outcome.to_owned();
    }
    outcome
        .split_whitespace()
        .take(2)
        .collect::<Vec<_>>()
        .join(" ")
        .replace("trap in", "trap")
}

fn native_blind(outcome: &str) -> bool {
    [
        "ub uninitialized-read",
        "ub missing-return",
        "ub use-after-scope",
        "ub out-of-bounds",
        "ub pointer-overflow",
        "ub pointer-difference",
        "ub invalid-pointer",
        "ub readonly-write",
    ]
    .iter()
    .any(|class| outcome.starts_with(class))
}

fn check_native(
    lifted: &Path,
    compiler: &str,
    flags: &[&str],
    expected: &[(String, String)],
) -> Result<bool, String> {
    let exe = lifted.with_extension(format!("{compiler}{}", flags.join("")));
    let compile = Command::new(compiler)
        .args([
            "-std=gnu23",
            "-O0",
            "-w",
            "-fsanitize=undefined",
            "-fno-sanitize-recover=all",
        ])
        .args(flags)
        .arg(lifted)
        .arg("-o")
        .arg(&exe)
        .output()
        .map_err(|e| format!("{compiler}: {e}"))?;
    if !compile.status.success() {
        let text = std::fs::read_to_string(lifted).unwrap_or_default();
        let stderr = String::from_utf8_lossy(&compile.stderr);
        if (flags.contains(&"-m32") && text.contains("__int128"))
            || stderr.contains("lifted C targets")
        {
            return Ok(false);
        }
        return Err(format!(
            "{compiler} {flags:?} failed:\n{}",
            String::from_utf8_lossy(&compile.stderr)
        ));
    }
    for (name, outcome) in expected {
        if native_blind(outcome)
            || !(outcome.starts_with("return")
                || outcome.starts_with("ub")
                || outcome.starts_with("trap"))
        {
            continue;
        }
        let run = Command::new(&exe)
            .arg(name)
            .output()
            .map_err(|e| e.to_string())?;
        let stdout = String::from_utf8_lossy(&run.stdout);
        let stderr = String::from_utf8_lossy(&run.stderr);
        let ok = if outcome.starts_with("return") {
            run.status.success() && stdout.trim_end() == format!("@{name}: {outcome}")
        } else if outcome.starts_with("ub") {
            !run.status.success() && stderr.contains("runtime error")
        } else {
            run.status.code().is_none() && !stderr.contains("runtime error")
        };
        if !ok {
            return Err(format!(
                "{compiler} {flags:?} @{name}: interpreter says `{outcome}`, native gave status {:?}, stdout `{}`, stderr `{}`",
                run.status.code(),
                stdout.trim_end(),
                stderr
                    .lines()
                    .find(|line| line.contains("runtime error"))
                    .unwrap_or("")
            ));
        }
    }
    Ok(true)
}

fn check_lift(fixture: &Path, scratch: &Path) -> Result<(), String> {
    let source = std::fs::read_to_string(fixture).map_err(|e| e.to_string())?;
    if source.lines().any(|line| line.trim() == "// INTERP-ONLY") {
        return Ok(());
    }
    let binary = env!("CARGO_BIN_EXE_slate-fuzz");
    let output = Command::new(binary)
        .arg("lift")
        .arg(fixture)
        .args(directive_args(&source, "// INTERP-ARGS:"))
        .output()
        .map_err(|e| e.to_string())?;
    if !output.status.success() || !output.stderr.is_empty() {
        return Err(String::from_utf8_lossy(&output.stderr).into_owned());
    }
    let text = String::from_utf8_lossy(&output.stdout).into_owned();
    let stem = fixture.file_stem().unwrap_or_default().to_string_lossy();
    let lifted = scratch.join(format!("{stem}.lifted.c"));
    std::fs::write(&lifted, &text).map_err(|e| e.to_string())?;
    let expected: Vec<(String, String)> = expected_outcomes(&source)
        .into_iter()
        .filter(|(_, outcome)| !outcome.starts_with("unsupported"))
        .collect();
    let missing: Vec<&str> = expected
        .iter()
        .filter(|(name, _)| !text.contains(&format!("{name}(")))
        .map(|(name, _)| name.as_str())
        .collect();
    if !missing.is_empty() {
        return Err(format!("not lifted: {missing:?}\n{text}"));
    }
    let interp_args = directive_args(&source, "// INTERP-ARGS:");
    let target = interp_args
        .iter()
        .position(|arg| arg == "-target")
        .map(|index| interp_args[index..=index + 1].to_vec())
        .unwrap_or_default();
    let reparsed = Command::new(binary)
        .arg("interp")
        .arg(&lifted)
        .args(target)
        .output()
        .map_err(|e| e.to_string())?;
    let reparsed = String::from_utf8_lossy(&reparsed.stdout).into_owned();
    for (name, outcome) in &expected {
        let line = reparsed
            .lines()
            .find_map(|line| line.strip_prefix(&format!("@{name}: ")));
        let actual = line.map(outcome_class);
        let expected_class = outcome_class(outcome);
        let ub_matches = source.contains("// LIFT-UB-CLASS")
            && expected_class.starts_with("ub ")
            && actual
                .as_deref()
                .is_some_and(|class| class.starts_with("ub "));
        if !ub_matches && actual != Some(expected_class) {
            return Err(format!(
                "slate-parser on the lifted C: @{name} gave {line:?}, expected `{outcome}`"
            ));
        }
    }
    let zero_parameter: Vec<(String, String)> = expected
        .into_iter()
        .filter(|(name, _)| text.contains(&format!("strcmp(only, \"{name}\")")))
        .collect();
    let verified = Command::new(binary)
        .arg("lift")
        .arg(fixture)
        .arg("--verify")
        .args(&interp_args)
        .output()
        .map_err(|e| e.to_string())?;
    let verified = String::from_utf8_lossy(&verified.stdout).into_owned();
    for (name, outcome) in &zero_parameter {
        let line = format!("@{name}: verified");
        if outcome.starts_with("return") && !verified.lines().any(|l| l == line) {
            return Err(format!(
                "reproducer check of the lifted C: {}",
                verified
                    .lines()
                    .find(|l| l.starts_with(&format!("@{name}: ")))
                    .unwrap_or("no verdict")
            ));
        }
    }
    let mut ran = false;
    for compiler in ["clang", "gcc"] {
        for flags in [&[][..], &["-m32"][..]] {
            ran |= check_native(&lifted, compiler, flags, &zero_parameter)?;
        }
    }
    if !ran {
        return Err(format!(
            "no native configuration compiles {}",
            lifted.display()
        ));
    }
    Ok(())
}

#[test]
fn lift_native() {
    let fixtures = fixtures("interp");
    let scratch = tempfile::tempdir().expect("scratch directory");
    let failures: Vec<String> = fixtures
        .iter()
        .filter_map(|fixture| {
            check_lift(fixture, scratch.path())
                .err()
                .map(|error| format!("{}:\n{error}", fixture.display()))
        })
        .collect();
    assert!(failures.is_empty(), "{}", failures.join("\n"));
}

#[test]
fn lift_verification_filecheck() {
    let scratch = tempfile::tempdir().expect("scratch directory");
    for fixture in fixtures("lift_verify") {
        let target = refine_target(&fixture).expect("target fixture");
        let output = Command::new(env!("CARGO_BIN_EXE_slate-fuzz"))
            .arg("refine")
            .arg(&fixture)
            .arg(target)
            .arg("--emit-c")
            .arg(scratch.path())
            .output()
            .expect("refine");
        assert!(!output.status.success());
        assert!(
            output.stderr.is_empty(),
            "{}",
            String::from_utf8_lossy(&output.stderr)
        );
        let filecheck = std::env::var("SLATE_FILECHECK").unwrap_or_else(|_| "FileCheck".into());
        let mut checker = Command::new(filecheck)
            .args(["--match-full-lines", "--input-file=-"])
            .arg(&fixture)
            .stdin(Stdio::piped())
            .spawn()
            .expect("FileCheck");
        checker
            .stdin
            .take()
            .unwrap()
            .write_all(&output.stdout)
            .unwrap();
        assert!(checker.wait().unwrap().success());
        let stem = fixture.file_stem().unwrap().to_string_lossy();
        assert!(scratch.path().join(format!("{stem}.f.source.ir")).exists());
        assert!(scratch.path().join(format!("{stem}.f.target.ir")).exists());
        assert!(!scratch.path().join(format!("{stem}.f.c")).exists());
    }
}

#[test]
fn lift_rejection_filecheck() {
    let fixtures = fixtures("lift_reject");
    assert!(!fixtures.is_empty(), "no lift rejection fixtures found");
    let failures: Vec<String> = fixtures
        .iter()
        .filter_map(|fixture| {
            check(fixture, "lift")
                .err()
                .map(|error| format!("{}:\n{error}", fixture.display()))
        })
        .collect();
    assert!(failures.is_empty(), "{}", failures.join("\n"));
}

#[test]
fn lift_filecheck() {
    let fixtures = fixtures("lift");
    assert!(!fixtures.is_empty(), "no lift fixtures found");
    let scratch = tempfile::tempdir().expect("scratch directory");
    let failures: Vec<String> = fixtures
        .iter()
        .filter_map(|fixture| {
            check(fixture, "interp")
                .and_then(|()| check(fixture, "lift"))
                .and_then(|()| check_lift(fixture, scratch.path()))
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
fn validate_filecheck() {
    run_all("validate");
}

#[test]
fn refine_filecheck() {
    run_all("refine");
}

#[test]
fn passes_filecheck() {
    run_all("passes");
}
