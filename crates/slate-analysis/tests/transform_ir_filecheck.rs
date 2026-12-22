use slate_analysis::transform::{PASSES, Passes, Slot};
use slate_ir::parse::parse_module;
use std::io::Write;
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};

fn parse_slot(source: &str, passes: &str) -> Result<Slot, String> {
    if let Some(value) = source
        .lines()
        .find_map(|line| line.trim().strip_prefix("// SLOT:"))
        .map(str::trim)
    {
        return match value {
            "before" | "before-macro-keep" => Ok(Slot::BeforeMacroKeep),
            "after" | "after-macro-strip" => Ok(Slot::AfterMacroStrip),
            other => Err(format!("unknown slot `{other}` (expected before or after)")),
        };
    }
    let first = passes.split(',').next().unwrap_or(passes);
    let pass = PASSES
        .iter()
        .find(|pass| pass.name == first)
        .ok_or_else(|| format!("unknown pass `{first}`"))?;
    Ok(pass.slots[0])
}

fn check_fixture(fixture: &Path) -> Result<(), String> {
    let passes = fixture
        .parent()
        .and_then(Path::file_name)
        .and_then(|name| name.to_str())
        .ok_or("fixture is not in a pass directory")?;
    let source = std::fs::read_to_string(fixture).map_err(|error| error.to_string())?;
    let slot = parse_slot(&source, passes)?;
    let mut module = parse_module(&source).map_err(|error| error.to_string())?;
    Passes::named(passes)?.run(&mut module, slot);
    let printed = module.display(false).to_string();
    let filecheck = std::env::var("SLATE_FILECHECK").unwrap_or_else(|_| "FileCheck".into());
    let mut child = Command::new(filecheck)
        .args(["--match-full-lines", "--input-file=-"])
        .arg(fixture)
        .stdin(Stdio::piped())
        .stderr(Stdio::piped())
        .spawn()
        .map_err(|error| error.to_string())?;
    if let Some(mut stdin) = child.stdin.take() {
        stdin
            .write_all(printed.as_bytes())
            .map_err(|error| error.to_string())?;
    }
    let result = child
        .wait_with_output()
        .map_err(|error| error.to_string())?;
    if result.status.success() {
        Ok(())
    } else {
        Err(String::from_utf8_lossy(&result.stderr).into_owned())
    }
}

#[test]
fn transform_ir_filecheck() -> Result<(), String> {
    let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("tests/fixtures/transforms");
    let selected = std::env::var("SLATE_DIFF_FIXTURE").ok();
    let mut fixtures = Vec::<PathBuf>::new();
    for pass in std::fs::read_dir(&root).map_err(|error| error.to_string())? {
        for fixture in std::fs::read_dir(pass.map_err(|error| error.to_string())?.path())
            .map_err(|error| error.to_string())?
        {
            let path = fixture.map_err(|error| error.to_string())?.path();
            if path.extension().is_some_and(|extension| extension == "ir")
                && selected.as_ref().is_none_or(|selected| {
                    path.file_stem()
                        .is_some_and(|stem| stem == selected.as_str())
                })
            {
                fixtures.push(path);
            }
        }
    }
    fixtures.sort();
    if fixtures.is_empty() {
        return Err("no IR transform fixtures selected".to_owned());
    }
    let failures: Vec<String> = fixtures
        .iter()
        .filter_map(|fixture| {
            check_fixture(fixture)
                .err()
                .map(|error| format!("{}:\n{error}", fixture.display()))
        })
        .collect();
    if failures.is_empty() {
        Ok(())
    } else {
        Err(failures.join("\n\n"))
    }
}
