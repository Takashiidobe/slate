mod support;

use std::path::{Path, PathBuf};
use std::process::{Command, Output};

const LANE: &str = "x86_64-unknown-linux-gnu";

fn fixtures() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).join("tests/fixtures.arch-mode")
}

fn units() -> PathBuf {
    fixtures().join("units")
}

fn work() -> PathBuf {
    support::paths::target_dir().join("difftest-generated/arch-mode")
}

struct Case {
    units: Vec<(String, Vec<String>)>,
    args: Vec<String>,
    dump: Vec<String>,
    link: Option<Vec<String>>,
}

fn directives<'a>(text: &'a str, name: &str) -> impl Iterator<Item = Vec<String>> + 'a {
    let prefix = format!("// arch-mode-{name}:");
    text.lines().filter_map(move |line| {
        line.strip_prefix(prefix.as_str())
            .map(|rest| rest.split_whitespace().map(str::to_string).collect())
    })
}

fn parse_case(text: &str) -> Case {
    Case {
        units: directives(text, "unit")
            .map(|mut words| {
                let file = words.remove(0);
                (file, words)
            })
            .collect(),
        args: directives(text, "args").flatten().collect(),
        dump: directives(text, "dump")
            .next()
            .unwrap_or_else(|| vec![".cargo/config.toml".into()]),
        link: directives(text, "link").next(),
    }
}

fn translate(case: &Case, crate_dir: &Path, database: &Path) -> Output {
    let entries: Vec<_> = case
        .units
        .iter()
        .map(|(file, flags)| {
            let source = units().join(file);
            let mut arguments = vec!["clang".to_string()];
            if !flags.iter().any(|flag| flag.starts_with("--target=")) {
                arguments.push("--target=x86_64-linux-gnu".into());
            }
            arguments.extend(flags.iter().cloned());
            arguments.extend(["-c".into(), source.display().to_string()]);
            serde_json::json!({"directory": units(), "file": source, "arguments": arguments})
        })
        .collect();
    std::fs::write(database, serde_json::to_vec(&entries).unwrap()).expect("write database");
    let previous = support::fresh_crate_dir(crate_dir).expect("prepare crate directory");
    let output = Command::new(env!("CARGO_BIN_EXE_slate"))
        .env("SLATE_SYSROOTS", slate_parser::sysroot::root())
        .env_remove("SLATE_TARGET")
        .env_remove("SLATE_CLANG_ARGS")
        .arg("translate-project")
        .args(&case.args)
        .arg("--compile-commands")
        .arg(database)
        .arg(units())
        .arg(crate_dir)
        .output()
        .expect("run translate-project");
    support::fresh_tree::keep_unchanged_mtimes(&previous, crate_dir);
    output
}

fn captured(output: &Output, case: &Case, crate_dir: &Path) -> String {
    let mut text = format!(
        "{}{}exit: {}\n",
        String::from_utf8_lossy(&output.stdout),
        String::from_utf8_lossy(&output.stderr),
        output.status.code().unwrap_or(-1)
    );
    if !output.status.success() {
        return text;
    }
    for file in &case.dump {
        match std::fs::read_to_string(crate_dir.join(file)) {
            Ok(contents) => text.push_str(&format!("file {file}\n{contents}")),
            Err(_) => text.push_str(&format!("no file {file}\n")),
        }
    }
    text
}

fn run(command: &mut Command) -> Result<(), String> {
    let output = command
        .output()
        .map_err(|error| format!("{command:?}: {error}"))?;
    if output.status.success() {
        Ok(())
    } else {
        Err(format!(
            "{command:?}:\n{}",
            String::from_utf8_lossy(&output.stderr)
        ))
    }
}

fn build(case: &Case, stem: &str, crate_dir: &Path) -> Result<(), String> {
    let target_dir = support::test_cache_root().join(format!("arch-mode-{stem}"));
    let rust_target = support::cargo_toml::read_cargo_config(crate_dir)
        .ok()
        .and_then(|config| config.build.and_then(|build| build.target));
    let mut cargo = Command::new(std::env::var("SLATE_CARGO").unwrap_or_else(|_| "cargo".into()));
    cargo
        .args(["build", "--quiet", "--release"])
        .current_dir(crate_dir);
    if let Some(cross) = rust_target
        .as_deref()
        .filter(|triple| triple.contains("-linux-"))
        .and_then(support::CrossTarget::for_triple)
    {
        cargo.env(&cross.cargo_linker_env, &cross.linker);
    }
    support::build_project_with(
        &mut cargo,
        crate_dir,
        &target_dir,
        rust_target.as_deref(),
        "release",
    )?;
    let Some(link) = &case.link else {
        return Ok(());
    };
    let archive = target_dir
        .join(rust_target.as_deref().unwrap_or(""))
        .join(format!("release/lib{stem}.a"));
    run(Command::new("cc")
        .current_dir(units())
        .args(link.iter().map(|arg| {
            if arg == "{archive}" {
                archive.display().to_string()
            } else {
                arg.clone()
            }
        }))
        .arg("-o")
        .arg(work().join("crates").join(format!("{stem}.linked"))))
}

fn arch_mode_fixture(source: &Path) -> Result<(), String> {
    let stem = source.file_stem().unwrap().to_string_lossy().into_owned();
    let text = std::fs::read_to_string(source).map_err(|e| format!("read: {e}"))?;
    let case = parse_case(&text);
    let dir = work().join(LANE);
    std::fs::create_dir_all(&dir).map_err(|e| format!("create {}: {e}", dir.display()))?;
    let generated = dir.join(format!("{stem}.generated.rs"));
    let marker = dir.join(format!("{stem}.runtime-ok"));
    let inputs: Vec<String> = case
        .units
        .iter()
        .map(|(file, _)| std::fs::read_to_string(units().join(file)).unwrap_or_default())
        .chain(
            case.link
                .iter()
                .flatten()
                .filter_map(|arg| std::fs::read_to_string(units().join(arg)).ok()),
        )
        .collect();
    let key = support::translation_key(source, &inputs);
    let cached = key
        .as_ref()
        .filter(|key| std::fs::read_to_string(&marker).is_ok_and(|old| old == **key))
        .and_then(|_| std::fs::read_to_string(&generated).ok());
    let output = match cached {
        Some(output) => output,
        None => {
            let _ = std::fs::remove_file(&marker);
            let crates = work().join("crates");
            std::fs::create_dir_all(&crates).map_err(|e| format!("create crates: {e}"))?;
            let crate_dir = crates.join(&stem);
            let translated = translate(&case, &crate_dir, &crates.join(format!("{stem}.json")));
            let output = captured(&translated, &case, &crate_dir);
            std::fs::write(&generated, &output).map_err(|e| format!("write output: {e}"))?;
            if translated.status.success() {
                build(&case, &stem, &crate_dir)?;
            }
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
fn arch_mode_filecheck() {
    let filter = std::env::var("SLATE_DIFF_FIXTURE").ok();
    let mut sources: Vec<PathBuf> = std::fs::read_dir(fixtures())
        .expect("read arch-mode fixtures")
        .map(|entry| entry.expect("arch-mode fixture").path())
        .filter(|path| path.extension().is_some_and(|extension| extension == "c"))
        .filter(|path| {
            filter
                .as_deref()
                .is_none_or(|filter| path.file_stem().is_some_and(|stem| stem == filter))
        })
        .collect();
    sources.sort();
    assert!(!sources.is_empty(), "no arch-mode fixtures selected");
    let failures: Vec<String> = support::parallel_map(&sources, |source| {
        arch_mode_fixture(source)
            .err()
            .map(|error| format!("{}: {error}", source.display()))
    })
    .into_iter()
    .flatten()
    .collect();
    assert!(failures.is_empty(), "{}", failures.join("\n"));
}
