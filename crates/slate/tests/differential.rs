#[path = "mutation/mod.rs"]
mod mutation;
mod support;

use std::path::{Path, PathBuf};
use std::process::Output;
use support::cargo_toml;

fn fixtures_dir() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).join("tests/fixtures")
}

fn unsupported_dir() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).join("tests/fixtures.unsupported")
}

struct Fixture {
    name: String,
    relative: PathBuf,
    path: PathBuf,
    flavor: Flavor,
}

#[derive(Clone, Copy, PartialEq)]
enum Flavor {
    Clang,
    Gcc,
    Msvc,
}

const FLAVOR_FIXTURES: [(&str, Flavor); 2] = [("gcc", Flavor::Gcc), ("msvc", Flavor::Msvc)];

fn fixture_flavor(sub: &Path) -> Flavor {
    FLAVOR_FIXTURES
        .iter()
        .find(|(dir, _)| sub.starts_with(dir))
        .map_or(Flavor::Clang, |&(_, flavor)| flavor)
}

fn collect_fixtures(root: &Path, sub: &Path, selected: &Option<String>, out: &mut Vec<Fixture>) {
    let Ok(entries) = std::fs::read_dir(root.join(sub)) else {
        return;
    };
    for entry in entries {
        let path = entry.expect("dir entry").path();
        if path.extension().and_then(|e| e.to_str()) != Some("c") {
            continue;
        }
        let name = path.file_stem().unwrap().to_string_lossy().into_owned();
        if selected.as_ref().is_some_and(|selected| selected != &name) {
            continue;
        }
        let relative = sub.join(path.file_name().unwrap());
        out.push(Fixture {
            name,
            relative,
            path,
            flavor: fixture_flavor(sub),
        });
    }
}

fn fixtures(root: &Path) -> Vec<Fixture> {
    let selected = std::env::var("SLATE_DIFF_FIXTURE").ok();
    let mut fixtures = Vec::new();
    collect_fixtures(root, Path::new(""), &selected, &mut fixtures);
    if cfg!(target_arch = "x86_64") {
        collect_fixtures(root, Path::new("x86_64"), &selected, &mut fixtures);
    }
    fixtures.sort_by(|a, b| a.name.cmp(&b.name));
    fixtures
}

fn target_unsupported(list: &Path) -> std::collections::BTreeSet<String> {
    std::fs::read_to_string(list)
        .unwrap_or_default()
        .lines()
        .map(str::trim)
        .filter(|line| !line.is_empty())
        .map(str::to_string)
        .collect()
}

fn selected_flavor() -> Option<Flavor> {
    let flavor = std::env::var("SLATE_DIFF_FLAVOR").ok()?;
    match flavor.as_str() {
        "clang" => Some(Flavor::Clang),
        "gcc" => Some(Flavor::Gcc),
        "msvc" => Some(Flavor::Msvc),
        _ => panic!("SLATE_DIFF_FLAVOR={flavor}: expected clang, gcc or msvc"),
    }
}

fn target_fixtures(root: &Path, triple: &str) -> Vec<Fixture> {
    let selected = std::env::var("SLATE_DIFF_FIXTURE").ok();
    let flavor = selected_flavor();
    let arch = support::CrossTarget::fixture_arch(triple);
    let runs = |candidate: Flavor| {
        flavor.is_none_or(|flavor| flavor == candidate)
            && (candidate != Flavor::Msvc || support::CrossTarget::has_msvc_target(arch))
    };
    let mut fixtures = Vec::new();
    if runs(Flavor::Clang) {
        collect_fixtures(root, Path::new(""), &selected, &mut fixtures);
        collect_fixtures(root, Path::new(arch), &selected, &mut fixtures);
    }
    for (dir, _) in FLAVOR_FIXTURES
        .into_iter()
        .filter(|&(_, dir_flavor)| runs(dir_flavor))
    {
        collect_fixtures(root, Path::new(dir), &selected, &mut fixtures);
        collect_fixtures(root, &Path::new(dir).join(arch), &selected, &mut fixtures);
    }
    fixtures.sort_by(|a, b| a.name.cmp(&b.name));
    fixtures
}

fn run_cases_with_mode(
    group: &str,
    fixtures: &[Fixture],
    project: bool,
) -> Vec<(String, Result<(), String>)> {
    run_cases_for_target(group, fixtures, project, None)
}

fn run_cases_for_target(
    group: &str,
    fixtures: &[Fixture],
    project: bool,
    cross: Option<&support::CrossTarget>,
) -> Vec<(String, Result<(), String>)> {
    let (msvc, rest): (Vec<&Fixture>, Vec<&Fixture>) =
        fixtures.iter().partition(|f| f.flavor == Flavor::Msvc);
    let triple = cross.map_or(env!("SLATE_BUILD_TARGET"), |cross| cross.rust_triple);
    let windows = (!msvc.is_empty())
        .then(|| support::CrossTarget::windows_msvc(triple.split('-').next().unwrap()))
        .flatten();
    let Some(windows) = windows else {
        return run_batch(group, &fixtures.iter().collect::<Vec<_>>(), project, cross);
    };
    let mut results = run_batch(group, &rest, project, cross);
    results.extend(run_batch(
        &format!("{group}-windows"),
        &msvc,
        project,
        Some(&windows),
    ));
    results.sort_by(|a, b| a.0.cmp(&b.0));
    results
}

fn run_batch(
    group: &str,
    fixtures: &[&Fixture],
    project: bool,
    cross: Option<&support::CrossTarget>,
) -> Vec<(String, Result<(), String>)> {
    let tmp = Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("target/difftest-generated")
        .join(group);
    std::fs::create_dir_all(&tmp).expect("create tmp dir");

    let translated = support::parallel_map(fixtures, |f| {
        let generated = tmp.join(format!("{}.generated.rs", f.name));
        let dg_options = support::fixture_dg_options(&f.path);
        let mut extra_args = match f.flavor {
            Flavor::Clang => Vec::new(),
            Flavor::Gcc => vec!["--flavor=gcc".into()],
            Flavor::Msvc => vec!["--flavor=msvc".into()],
        };
        extra_args.extend(dg_options.iter().cloned());
        extra_args.extend(support::fixture_dg_additional_options(&f.path));
        if let Some(cross) = cross {
            extra_args.push(format!("-target={}", cross.rust_triple));
        }
        let filecheck_target = (!project && !group.starts_with("unsupported"))
            .then(|| support::translation_target(&extra_args));
        let result = if project {
            let crate_dir = tmp.join(&f.name);
            translate_fixture_project(std::slice::from_ref(&f.path), &crate_dir, extra_args, &[])
                .and_then(|()| {
                    std::fs::copy(crate_dir.join("src/main.rs"), &generated)
                        .map(|_| ())
                        .map_err(|e| e.to_string())
                })
        } else {
            support::translate_slate(&f.path, &generated, &extra_args)
        };
        result.map(|()| {
            let config = support::RunConfig {
                c_args: dg_options,
                msvc: f.flavor == Flavor::Msvc,
                env: [("WINEDEBUG".to_string(), "-all".to_string())]
                    .into_iter()
                    .filter(|_| f.flavor == Flavor::Msvc)
                    .collect(),
                filecheck_target,
                assert_failures: support::fixture_assert_failures(&f.path),
                debug_assert_failures: support::fixture_debug_assert_failures(&f.path),
                cc: (f.flavor == Flavor::Gcc).then(|| "gcc".to_string()),
                ..support::RunConfig::default()
            };
            support::Case {
                name: f.name.clone(),
                c_src: f.path.clone(),
                rs_src: generated,
                config,
            }
        })
    });
    let mut cases = Vec::new();
    let mut results = Vec::new();
    for (f, result) in fixtures.iter().zip(translated) {
        match result {
            Ok(case) => cases.push(case),
            Err(e) => results.push((f.name.clone(), Err(e))),
        }
    }
    results.extend(support::compare_batch_with_jobs_for_target(
        &cases,
        &tmp,
        support::test_jobs(),
        cross,
    ));
    results.sort_by(|a, b| a.0.cmp(&b.0));
    results
}

fn translate_fixture_project(
    sources: &[PathBuf],
    crate_dir: &Path,
    extra_args: Vec<String>,
    translate_args: &[&str],
) -> Result<(), String> {
    std::fs::create_dir_all(crate_dir).expect("create project directory");
    let directory = sources[0].parent().unwrap();
    let checked_in = directory.join("compile_commands.json");
    let database = if checked_in.is_file() {
        checked_in
    } else {
        let database = crate_dir.join("compile_commands.json");
        let entries: Vec<_> = sources
            .iter()
            .map(|source| {
                let mut arguments = vec!["clang".to_string(), "-std=c23".into()];
                arguments.extend(extra_args.iter().cloned());
                arguments.push(source.display().to_string());
                serde_json::json!({
                    "directory": directory, "file": source, "arguments": arguments,
                })
            })
            .collect();
        std::fs::write(&database, serde_json::to_vec(&entries).unwrap()).unwrap();
        database
    };
    let output = std::process::Command::new(env!("CARGO_BIN_EXE_slate"))
        .env("SLATE_SYSROOTS", slate_parser::sysroot::root())
        .envs(
            sources
                .iter()
                .flat_map(|source| support::fixture_environment(source)),
        )
        .arg("translate-project")
        .args(translate_args)
        .arg("--compile-commands")
        .arg(database)
        .arg(directory)
        .arg(crate_dir)
        .output()
        .unwrap();
    if output.status.success() {
        Ok(())
    } else {
        Err(String::from_utf8_lossy(&output.stderr).into_owned())
    }
}

#[test]
fn generated_differential() {
    let mut failures = Vec::new();
    let mut filecheck_fixtures = Vec::new();
    let mut total = 0;
    for triple in support::test_targets() {
        let fixtures = target_fixtures(&fixtures_dir(), &triple);
        assert!(
            !fixtures.is_empty() || std::env::var("SLATE_DIFF_FIXTURE").is_ok(),
            "no fixtures found in {:?} for {triple}",
            fixtures_dir()
        );
        total += fixtures.len();
        let list = unsupported_dir().join(format!("{triple}.txt"));
        let mut expected_failures = target_unsupported(&list);
        let cross = support::CrossTarget::for_triple(&triple);
        let results = run_cases_for_target(&triple, &fixtures, false, cross.as_ref());
        for (fixture, (name, result)) in fixtures.into_iter().zip(results) {
            assert_eq!(fixture.name, name);
            let expected = expected_failures.remove(&name);
            match result {
                Err(e) if expected && !support::is_filecheck_failure(&e) => {
                    eprintln!("xfail {triple} {name}");
                }
                Ok(()) if expected => {
                    eprintln!("FAIL  {triple} {name}");
                    failures.push((
                        format!("{triple}/{name}"),
                        format!("now passes on {triple}; remove it from {}", list.display()),
                    ));
                }
                Ok(()) => eprintln!("ok    {triple} {name}"),
                Err(e) => {
                    if support::is_filecheck_failure(&e) {
                        let path = Path::new("crates/slate/tests/fixtures").join(fixture.relative);
                        filecheck_fixtures.push(path);
                    }
                    eprintln!("FAIL  {triple} {name}");
                    failures.push((format!("{triple}/{name}"), e));
                }
            }
        }
        if std::env::var("SLATE_DIFF_FIXTURE").is_err()
            && selected_flavor().is_none_or(|flavor| flavor == Flavor::Clang)
        {
            for name in expected_failures {
                failures.push((
                    format!("{triple}/{name}"),
                    format!(
                        "listed in {} but no such fixture runs on {triple}",
                        list.display()
                    ),
                ));
            }
        }
    }

    if !failures.is_empty() {
        panic!(
            "{} of {total} generated fixtures failed:\n\n{}",
            failures.len(),
            support::failure_report(&failures, &filecheck_fixtures),
        );
    }
}

#[test]
fn project_control_flow_differential() {
    let fixtures: Vec<_> = fixtures(&fixtures_dir())
        .into_iter()
        .filter(|f| f.name.starts_with("goto_") || f.name.starts_with("switch_"))
        .collect();
    let failures: Vec<_> = run_cases_with_mode("project-control-flow", &fixtures, true)
        .into_iter()
        .filter_map(|(name, result)| result.err().map(|error| format!("[{name}] {error}")))
        .collect();
    assert!(failures.is_empty(), "{}", failures.join("\n\n"));
}

#[test]
fn release_build_differential() {
    let work = Path::new(env!("CARGO_MANIFEST_DIR")).join("target/difftest-generated/release");
    let root = Path::new(env!("CARGO_MANIFEST_DIR")).join("tests/fixtures.release");
    let selected = std::env::var("SLATE_DIFF_FIXTURE").ok();
    let mut projects: Vec<(String, Vec<PathBuf>)> = std::fs::read_dir(&root)
        .expect("read release fixtures")
        .filter_map(|entry| {
            let path = entry.ok()?.path();
            let name = path.file_stem()?.to_string_lossy().into_owned();
            let mut sources: Vec<PathBuf> = if path.is_dir() {
                std::fs::read_dir(&path)
                    .ok()?
                    .filter_map(|entry| entry.ok().map(|entry| entry.path()))
                    .filter(|source| source.extension().is_some_and(|ext| ext == "c"))
                    .collect()
            } else if path.extension().is_some_and(|ext| ext == "c") {
                vec![path]
            } else {
                return None;
            };
            sources.sort();
            (selected.as_ref().is_none_or(|selected| *selected == name) && !sources.is_empty())
                .then_some((name, sources))
        })
        .collect();
    projects.sort();
    let failures: Vec<_> = support::parallel_map(&projects, |(name, sources)| {
        let crate_dir = work.join(name);
        let runtime_ok = crate_dir.join("runtime-ok");
        let _ = std::fs::remove_file(&runtime_ok);
        let result = (|| {
            let options = support::fixture_dg_options(&sources[0]);
            let target = support::translation_target(&options);
            let translate_args = release_directive(sources, "// translate-args:");
            let link_args = release_directive(sources, "// link-args:");
            let mut c_args = options.clone();
            c_args.push("-O2".to_owned());
            c_args.extend(link_args.iter().cloned());
            let translate_args: Vec<&str> = translate_args.iter().map(String::as_str).collect();
            translate_fixture_project(sources, &crate_dir, options, &translate_args)?;
            let rs_bin = support::build_project_release_with_link_args(&crate_dir, &link_args)?;
            let c_bin = work.join(format!("{name}_c"));
            support::compile_c_multi_with_std_include_and_args(
                sources,
                &c_bin,
                "c23",
                sources[0].parent(),
                &c_args,
            )?;
            let config = support::RunConfig::default();
            let c = support::run_with_config(&c_bin, &config, &work)?;
            let r = support::run_with_config(&rs_bin, &config, &work)?;
            support::compare_runs(&c, &r, false)?;
            std::fs::write(&runtime_ok, b"")
                .map_err(|e| format!("write {}: {e}", runtime_ok.display()))?;
            for source in sources {
                let fixture = std::fs::read_to_string(source)
                    .map_err(|e| format!("read {}: {e}", source.display()))?;
                if !fixture.contains("SLATE-FILECHECK-BEGIN") {
                    continue;
                }
                let generated = release_unit_output(&crate_dir, source);
                let rust = std::fs::read_to_string(&generated)
                    .map_err(|e| format!("read {}: {e}", generated.display()))?;
                let stem = source.file_stem().unwrap().to_string_lossy();
                support::filecheck::check_generated_rust(
                    source,
                    &fixture,
                    &rust,
                    &target,
                    &crate_dir.join("filecheck").join(stem.as_ref()),
                )
                .map_err(|e| format!("{}: {e}", source.display()))?;
            }
            Ok::<(), String>(())
        })();
        result.err().map(|error| format!("[{name}] {error}"))
    })
    .into_iter()
    .flatten()
    .collect();
    assert!(failures.is_empty(), "{}", failures.join("\n\n"));
}

fn release_directive(sources: &[PathBuf], prefix: &str) -> Vec<String> {
    sources
        .iter()
        .filter_map(|source| std::fs::read_to_string(source).ok())
        .flat_map(|text| {
            text.lines()
                .filter_map(|line| line.strip_prefix(prefix))
                .flat_map(str::split_whitespace)
                .map(str::to_string)
                .collect::<Vec<_>>()
        })
        .collect()
}

fn release_unit_output(crate_dir: &Path, source: &Path) -> PathBuf {
    let stem = source.file_stem().unwrap().to_string_lossy();
    let unit = if matches!(&*stem, "main" | "lib") {
        format!("__slate_unit_{stem}")
    } else {
        stem.into_owned()
    };
    let path = crate_dir.join("src").join(format!("{unit}.rs"));
    if path.is_file() {
        path
    } else {
        crate_dir.join("src/main.rs")
    }
}

fn c_sources_in(dir: &Path) -> Vec<PathBuf> {
    let mut sources: Vec<PathBuf> = std::fs::read_dir(dir)
        .into_iter()
        .flatten()
        .filter_map(|entry| entry.ok().map(|entry| entry.path()))
        .filter(|source| source.extension().is_some_and(|ext| ext == "c"))
        .collect();
    sources.sort();
    sources
}

fn c_sources_under(dir: &Path) -> Vec<PathBuf> {
    let mut sources = c_sources_in(dir);
    let mut subdirs: Vec<PathBuf> = std::fs::read_dir(dir)
        .into_iter()
        .flatten()
        .filter_map(|entry| entry.ok().map(|entry| entry.path()))
        .filter(|path| path.is_dir())
        .collect();
    subdirs.sort();
    for subdir in subdirs {
        sources.extend(c_sources_under(&subdir));
    }
    sources
}

fn library_projects(bucket: &str) -> Vec<(String, PathBuf)> {
    let root = Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("tests")
        .join(bucket);
    let selected = std::env::var("SLATE_DIFF_FIXTURE").ok();
    let mut projects: Vec<(String, PathBuf)> = std::fs::read_dir(&root)
        .into_iter()
        .flatten()
        .filter_map(|entry| {
            let path = entry.ok()?.path();
            let name = path.file_name()?.to_string_lossy().into_owned();
            (path.join("src").is_dir() && selected.as_ref().is_none_or(|s| *s == name))
                .then_some((name, path))
        })
        .collect();
    projects.sort();
    projects
}

fn run_library_project(work: &Path, name: &str, project: &Path) -> Result<(), String> {
    let src = project.join("src");
    let sources = c_sources_under(&src);
    let options = support::fixture_dg_options(&sources[0]);
    let crate_dir = work.join(name);
    translate_fixture_project(
        &sources,
        &crate_dir,
        options.clone(),
        &["--crate-type", "staticlib"],
    )?;
    let archive = support::build_project_staticlib(&crate_dir)?;
    for driver in c_sources_in(&project.join("tests")) {
        let stem = driver.file_stem().unwrap().to_string_lossy().into_owned();
        let c_bin = work.join(format!("{name}_{stem}_c"));
        let rs_bin = work.join(format!("{name}_{stem}_rs"));
        let mut native = sources.clone();
        native.push(driver.clone());
        support::compile_c_multi_with_std_include_and_args(
            &native,
            &c_bin,
            "c23",
            Some(&src),
            &options,
        )?;
        support::link_c_with_archive(
            std::slice::from_ref(&driver),
            &archive,
            &rs_bin,
            Some(&src),
            &options,
        )?;
        let config = support::RunConfig::default();
        let c = support::run_with_config(&c_bin, &config, work)?;
        let r = support::run_with_config(&rs_bin, &config, work)?;
        support::compare_runs(&c, &r, false).map_err(|e| format!("{stem}: {e}"))?;
    }
    Ok(())
}

#[test]
fn library_differential() {
    let work = Path::new(env!("CARGO_MANIFEST_DIR")).join("target/difftest-generated/library");
    let projects = library_projects("fixtures.library");
    let failures: Vec<_> = support::parallel_map(&projects, |(name, project)| {
        run_library_project(&work, name, project)
            .err()
            .map(|error| format!("[{name}] {error}"))
    })
    .into_iter()
    .flatten()
    .collect();
    assert!(failures.is_empty(), "{}", failures.join("\n\n"));
}

#[test]
fn library_unsupported_tests_still_fail() {
    let work =
        Path::new(env!("CARGO_MANIFEST_DIR")).join("target/difftest-generated/library-unsupported");
    let projects = library_projects("fixtures.library.unsupported");
    let promotions: Vec<_> = support::parallel_map(&projects, |(name, project)| {
        run_library_project(&work, name, project).is_ok().then(|| {
            format!(
                "{name} passes:\n  git mv crates/slate/tests/fixtures.library.unsupported/{name} crates/slate/tests/fixtures.library/{name}"
            )
        })
    })
    .into_iter()
    .flatten()
    .collect();
    assert!(
        promotions.is_empty(),
        "library fixture(s) now pass end-to-end -- promote them:\n{}",
        promotions.join("\n")
    );
}

type FixtureResults = Vec<(Fixture, Result<(), String>)>;

fn unsupported_results() -> Vec<(String, FixtureResults)> {
    support::test_targets()
        .into_iter()
        .map(|triple| {
            let fixtures = target_fixtures(&unsupported_dir(), &triple);
            let cross = support::CrossTarget::for_triple(&triple);
            let results = run_cases_for_target(
                &format!("unsupported/{triple}"),
                &fixtures,
                false,
                cross.as_ref(),
            );
            let paired = fixtures
                .into_iter()
                .zip(results)
                .map(|(fixture, (name, result))| {
                    assert_eq!(fixture.name, name);
                    (fixture, result)
                })
                .collect();
            (triple, paired)
        })
        .collect()
}

#[test]
fn fixtures_unsupported_tests_still_fail() {
    let mut passed = std::collections::BTreeMap::<PathBuf, Vec<String>>::new();
    let mut failed = std::collections::BTreeMap::<PathBuf, Vec<String>>::new();
    for (triple, results) in unsupported_results() {
        for (fixture, result) in results {
            let bucket = if result.is_ok() {
                &mut passed
            } else {
                &mut failed
            };
            bucket
                .entry(fixture.relative)
                .or_default()
                .push(triple.clone());
        }
    }
    let promotions: Vec<String> = passed
        .iter()
        .map(|(relative, triples)| {
            let name = relative.file_stem().unwrap().to_string_lossy();
            let mut steps = vec![
                format!("{} passes on {}:", relative.display(), triples.join(", ")),
                format!(
                    "  git mv crates/slate/tests/fixtures.unsupported/{0} crates/slate/tests/fixtures/{0}",
                    relative.display()
                ),
                format!(
                    "  python3 crates/slate/tools/update_filecheck.py --target {} crates/slate/tests/fixtures/{}",
                    triples.join(" --target "),
                    relative.display()
                ),
            ];
            for triple in failed.get(relative).into_iter().flatten() {
                steps.push(format!(
                    "  echo {name} >> crates/slate/tests/fixtures.unsupported/{triple}.txt"
                ));
            }
            steps.join("\n")
        })
        .collect();
    assert!(
        promotions.is_empty(),
        "fixture(s) now pass end-to-end -- promote them:\n{}",
        promotions.join("\n")
    );
}

#[test]
#[ignore]
fn fixtures_unsupported_triage_report() {
    for (triple, results) in unsupported_results() {
        let results: Vec<_> = results
            .into_iter()
            .map(|(fixture, result)| (fixture.relative.display().to_string(), result))
            .collect();
        support::print_triage(&format!("{triple} "), &results);
    }
}

#[test]
fn translation_uses_builtin_frontend() {
    let source = fixtures_dir().join("atoi_atol_prelude_dynamic.c");
    let work = Path::new(env!("CARGO_MANIFEST_DIR")).join("target/difftest-generated/self-hosted");
    std::fs::create_dir_all(&work).expect("create self-hosted test directory");
    let commands = work.join("compile_commands.json");
    std::fs::write(
        &commands,
        serde_json::to_vec(&serde_json::json!([{
            "directory": env!("CARGO_MANIFEST_DIR"),
            "file": source,
            "arguments": ["clang", "--target=x86_64-unknown-linux-gnu", "-c", source],
        }]))
        .expect("encode compile commands"),
    )
    .expect("write compile commands");
    let target = "--target=x86_64-unknown-linux-gnu";
    let inputs = [
        vec!["translate", target, source.to_str().unwrap()],
        vec![
            "translate-project",
            "--compile-commands",
            commands.to_str().unwrap(),
            env!("CARGO_MANIFEST_DIR"),
            work.to_str().unwrap(),
        ],
    ];
    for args in inputs {
        let output = std::process::Command::new(env!("CARGO_BIN_EXE_slate"))
            .args(&args)
            .env("PATH", "")
            .env("SLATE_SYSROOTS", slate_parser::sysroot::root())
            .env("SLATE_TARGET", "invalid-default-target")
            .env_remove("SLATE_CLANG_ARGS")
            .output()
            .expect("run Slate without external C tools");
        assert!(
            output.status.success(),
            "{} failed without external C tools:\n{}",
            args[0],
            String::from_utf8_lossy(&output.stderr)
        );
    }
}

fn translate_arch_mode_project(work: &str, units: &[(&str, &[&str])]) -> (PathBuf, Output) {
    translate_arch_mode_project_with(work, units, &[])
}

fn translate_arch_mode_project_with(
    work: &str,
    units: &[(&str, &[&str])],
    args: &[&str],
) -> (PathBuf, Output) {
    let fixtures = Path::new(env!("CARGO_MANIFEST_DIR")).join("tests/fixtures.arch-mode");
    let crate_dir = Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("target/difftest-generated/arch-mode")
        .join(work);
    let previous = support::fresh_tree::set_aside(&crate_dir.join("crate"));
    std::fs::create_dir_all(&crate_dir).expect("create arch-mode crate directory");
    let entries: Vec<_> = units
        .iter()
        .map(|(file, flags)| {
            let source = fixtures.join(file);
            let mut arguments = vec!["clang".to_string()];
            if !flags.iter().any(|flag| flag.starts_with("--target=")) {
                arguments.push("--target=x86_64-linux-gnu".into());
            }
            arguments.extend(flags.iter().map(|flag| flag.to_string()));
            arguments.extend(["-c".into(), source.display().to_string()]);
            serde_json::json!({"directory": fixtures, "file": source, "arguments": arguments})
        })
        .collect();
    let commands = crate_dir.join("compile_commands.json");
    std::fs::write(&commands, serde_json::to_vec(&entries).unwrap()).unwrap();
    let output = std::process::Command::new(env!("CARGO_BIN_EXE_slate"))
        .env("SLATE_SYSROOTS", slate_parser::sysroot::root())
        .arg("translate-project")
        .args(args)
        .arg("--compile-commands")
        .arg(&commands)
        .arg(&fixtures)
        .arg(crate_dir.join("crate"))
        .output()
        .expect("run translate-project");
    support::fresh_tree::keep_unchanged_mtimes(&previous, &crate_dir.join("crate"));
    (crate_dir.join("crate"), output)
}

fn arch_mode_target_dir(crate_dir: &Path) -> PathBuf {
    let work = crate_dir
        .parent()
        .and_then(Path::file_name)
        .expect("arch-mode work name");
    support::test_cache_root().join(format!("arch-mode-{}", work.to_string_lossy()))
}

fn cargo_in(crate_dir: &Path, command: &str) -> Output {
    std::process::Command::new("cargo")
        .args([command, "--quiet", "--release"])
        .current_dir(crate_dir)
        .env("CARGO_TARGET_DIR", arch_mode_target_dir(crate_dir))
        .output()
        .expect("run cargo")
}

#[test]
fn arch_mode_projects_select_their_rust_target() {
    for (work, flags, rustflags) in [
        ("m32", &["-m32"][..], false),
        ("m16", &["-m16", "-march=i386"][..], true),
    ] {
        let (crate_dir, output) = translate_arch_mode_project(work, &[("realmode.c", flags)]);
        assert!(
            output.status.success(),
            "{work}: {}",
            String::from_utf8_lossy(&output.stderr)
        );
        let config = cargo_toml::read_cargo_config(&crate_dir).expect("read .cargo/config.toml");
        assert_eq!(
            config
                .build
                .as_ref()
                .and_then(|build| build.target.as_deref()),
            Some("i686-unknown-linux-gnu"),
            "{work}: {config:?}"
        );
        assert_eq!(
            cargo_toml::config_rustflags(&config)
                .iter()
                .any(|flag| flag == "-Ctarget-feature=+16bit-mode,-32bit-mode"),
            rustflags,
            "{work}: {config:?}"
        );
        let build = cargo_in(&crate_dir, "build");
        assert!(
            build.status.success(),
            "{work}: {}",
            String::from_utf8_lossy(&build.stderr)
        );
    }
    let (crate_dir, output) = translate_arch_mode_project("m64", &[("long_mode.c", &[])]);
    assert!(
        output.status.success(),
        "{}",
        String::from_utf8_lossy(&output.stderr)
    );
    assert!(!crate_dir.join(".cargo/config.toml").exists());
    let (_, output) =
        translate_arch_mode_project("mixed", &[("realmode.c", &["-m16"]), ("long_mode.c", &[])]);
    let stderr = String::from_utf8_lossy(&output.stderr);
    assert!(
        !output.status.success() && stderr.contains("build for different targets"),
        "{stderr}"
    );
}

#[test]
fn strict_align_projects_pass_the_llvm_feature() {
    const AARCH64: &str = "--target=aarch64-linux-gnu";
    const FEATURE: &str = "-Ctarget-feature=+strict-align";
    let (crate_dir, output) = translate_arch_mode_project(
        "strict-align",
        &[("packed_read.c", &[AARCH64, "-mstrict-align"])],
    );
    assert!(
        output.status.success(),
        "{}",
        String::from_utf8_lossy(&output.stderr)
    );
    let config = cargo_toml::read_cargo_config(&crate_dir).expect("read .cargo/config.toml");
    assert!(
        cargo_toml::config_rustflags(&config)
            .iter()
            .any(|flag| flag == FEATURE),
        "{config:?}"
    );
    let target = support::CrossTarget::aarch64_linux();
    let build = std::process::Command::new("cargo")
        .args(["build", "--quiet", "--release"])
        .current_dir(&crate_dir)
        .env("CARGO_TARGET_DIR", arch_mode_target_dir(&crate_dir))
        .env(&target.cargo_linker_env, &target.linker)
        .output()
        .expect("run cargo");
    assert!(
        build.status.success(),
        "{}",
        String::from_utf8_lossy(&build.stderr)
    );

    let (crate_dir, output) =
        translate_arch_mode_project("unaligned", &[("packed_read.c", &[AARCH64])]);
    assert!(
        output.status.success(),
        "{}",
        String::from_utf8_lossy(&output.stderr)
    );
    let config = cargo_toml::read_cargo_config(&crate_dir).expect("read .cargo/config.toml");
    assert!(
        !cargo_toml::config_rustflags(&config)
            .iter()
            .any(|flag| flag == FEATURE),
        "{config:?}"
    );

    let (_, output) = translate_arch_mode_project(
        "mixed-align",
        &[
            ("packed_read.c", &[AARCH64, "-mstrict-align"]),
            ("long_mode.c", &[AARCH64]),
        ],
    );
    let stderr = String::from_utf8_lossy(&output.stderr);
    assert!(
        !output.status.success() && stderr.contains("build for different targets"),
        "{stderr}"
    );
}

const KERNEL_FLAGS: &[&str] = &[
    "-nostdinc",
    "-ffreestanding",
    "-mcmodel=kernel",
    "-fno-PIE",
    "-mno-red-zone",
    "-mno-sse",
    "-mno-sse2",
    "-mno-mmx",
    "-mno-80387",
    "-fcf-protection=branch",
    "-mretpoline-external-thunk",
    "-mindirect-branch-cs-prefix",
    "-mfunction-return=thunk-extern",
];

#[test]
fn freestanding_projects_build_for_bare_metal_targets() {
    let code16: Vec<&str> = KERNEL_FLAGS[..2]
        .iter()
        .copied()
        .chain(["-m16", "-march=i386", "-mno-sse", "-mno-mmx", "-fno-pic"])
        .collect();
    for (work, file, flags, target, expected_rustflags, expected_unstable) in [
        (
            "kernel",
            "long_mode.c",
            KERNEL_FLAGS,
            "x86_64-unknown-none",
            &[
                "-Crelocation-model=static",
                "-Zcf-protection=branch",
                "-Zretpoline-external-thunk",
                "-Zindirect-branch-cs-prefix",
                "-Zfunction-return=thunk-extern",
                "-Ctarget-feature=-x87",
                "-Zmerge-functions=disabled",
                "-Zplt=yes",
                "-Zunstable-options",
                "-Cpanic=immediate-abort",
            ][..],
            cargo_toml::UnstableConfig {
                build_std: vec![
                    cargo_toml::StdCrate::Core,
                    cargo_toml::StdCrate::CompilerBuiltins,
                ],
                json_target_spec: None,
            },
        ),
        (
            "freestanding-m16",
            "realmode.c",
            &code16[..],
            "i386-unknown-none.json",
            &[
                "-Crelocation-model=static",
                "-Zmerge-functions=disabled",
                "-Cpanic=immediate-abort",
            ][..],
            cargo_toml::UnstableConfig {
                build_std: vec![
                    cargo_toml::StdCrate::Core,
                    cargo_toml::StdCrate::CompilerBuiltins,
                ],
                json_target_spec: Some(true),
            },
        ),
    ] {
        let (crate_dir, output) = translate_arch_mode_project(work, &[(file, flags)]);
        assert!(
            output.status.success(),
            "{work}: {}",
            String::from_utf8_lossy(&output.stderr)
        );
        let config = cargo_toml::read_cargo_config(&crate_dir).expect("read .cargo/config.toml");
        let build = config
            .build
            .as_ref()
            .expect("[build] in .cargo/config.toml");
        assert_eq!(build.target.as_deref(), Some(target), "{work}: {config:?}");
        for flag in expected_rustflags {
            assert!(
                build.rustflags.iter().any(|actual| actual == flag),
                "{work}: missing {flag} in {config:?}"
            );
        }
        assert_eq!(
            config.unstable.as_ref(),
            Some(&expected_unstable),
            "{work}: {config:?}"
        );
        assert!(
            !build
                .rustflags
                .iter()
                .any(|flag| flag.contains("code-model") || flag.contains("no-redzone")),
            "{work}: {config:?}"
        );
        let build = cargo_in(&crate_dir, "build");
        assert!(
            build.status.success(),
            "{work}: {}",
            String::from_utf8_lossy(&build.stderr)
        );
    }
    let vdso: Vec<&str> = KERNEL_FLAGS
        .iter()
        .copied()
        .filter(|flag| !matches!(*flag, "-mcmodel=kernel" | "-fno-PIE"))
        .chain(["-fpic"])
        .collect();
    let (_, output) = translate_arch_mode_project(
        "kernel-mixed",
        &[("long_mode.c", KERNEL_FLAGS), ("realmode.c", &vdso)],
    );
    let stderr = String::from_utf8_lossy(&output.stderr);
    assert!(
        !output.status.success()
            && stderr.contains("build for different targets")
            && stderr.contains("-Ccode-model=small"),
        "{stderr}"
    );
}

#[test]
fn freestanding_main_links_as_an_ordinary_symbol() {
    let (crate_dir, output) = translate_arch_mode_project_with(
        "freestanding-entry",
        &[("freestanding_entry.c", KERNEL_FLAGS)],
        &["--crate-type", "staticlib"],
    );
    assert!(
        output.status.success(),
        "{}",
        String::from_utf8_lossy(&output.stderr)
    );
    let build = cargo_in(&crate_dir, "build");
    assert!(
        build.status.success(),
        "{}",
        String::from_utf8_lossy(&build.stderr)
    );
    let archive =
        arch_mode_target_dir(&crate_dir).join("x86_64-unknown-none/release/libslate_crate.a");
    let link = std::process::Command::new("cc")
        .args([
            "-nostdlib",
            "-static",
            "-Wl,-e,main",
            "-Wl,--gc-sections",
            "-o",
        ])
        .arg(crate_dir.join("../entry"))
        .arg(Path::new(env!("CARGO_MANIFEST_DIR")).join("tests/fixtures.arch-mode/seven.S"))
        .arg(&archive)
        .args(["-Wl,-u,main"])
        .output()
        .expect("run cc");
    assert!(
        link.status.success(),
        "{}",
        String::from_utf8_lossy(&link.stderr)
    );
}

#[test]
fn freestanding_panic_handler_ends_on_a_noreturn_c_panic() {
    for (work, units) in [
        (
            "noreturn-panic-caller",
            &[
                ("noreturn_panic_definition.c", KERNEL_FLAGS),
                ("noreturn_panic_caller.c", KERNEL_FLAGS),
            ][..],
        ),
        (
            "noreturn-panic-definition",
            &[("noreturn_panic_definition.c", KERNEL_FLAGS)][..],
        ),
    ] {
        let (crate_dir, output) =
            translate_arch_mode_project_with(work, units, &["--crate-type", "staticlib"]);
        assert!(
            output.status.success(),
            "{work}: {}",
            String::from_utf8_lossy(&output.stderr)
        );
        let root = std::fs::read_to_string(crate_dir.join("src/lib.rs")).expect("read lib.rs");
        let handler = &root[root
            .find("mod __slate_panic")
            .expect("panic handler module")..];
        assert!(
            handler.contains("fn panic(fmt: *const core::ffi::c_char, ...) -> !;")
                && !handler.contains("loop {}"),
            "{work}: {handler}"
        );
        let build = cargo_in(&crate_dir, "build");
        assert!(
            build.status.success(),
            "{work}: {}",
            String::from_utf8_lossy(&build.stderr)
        );
    }
}

fn matrix_fixture(name: &str) -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("tests/fixtures.matrix")
        .join(name)
}

fn translate_manifest(
    work: &str,
    manifest: &Path,
    project: &Path,
    selection: &[&str],
) -> (PathBuf, Result<(), String>) {
    let crate_dir = Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("target/difftest-generated/matrix")
        .join(work);
    let previous = support::fresh_tree::set_aside(&crate_dir);
    let output = std::process::Command::new(env!("CARGO_BIN_EXE_slate"))
        .arg("translate-project")
        .arg("--manifest")
        .arg(manifest)
        .args(selection)
        .arg(project)
        .arg(&crate_dir)
        .env("SLATE_SYSROOTS", slate_parser::sysroot::root())
        .env_remove("SLATE_TARGET")
        .env_remove("SLATE_CLANG_ARGS")
        .output()
        .expect("run slate translate-project");
    support::fresh_tree::keep_unchanged_mtimes(&previous, &crate_dir);
    let result = if output.status.success() {
        Ok(())
    } else {
        Err(String::from_utf8_lossy(&output.stderr).into_owned())
    };
    (crate_dir, result)
}

fn run_cargo_binary(crate_dir: &Path) -> String {
    let output = std::process::Command::new(std::env::var("SLATE_CARGO").unwrap_or("cargo".into()))
        .args(["run", "--quiet", "--release"])
        .current_dir(crate_dir)
        .env(
            "CARGO_TARGET_DIR",
            support::test_cache_root().join(format!(
                "matrix-{}",
                crate_dir
                    .file_name()
                    .expect("matrix work name")
                    .to_string_lossy()
            )),
        )
        .output()
        .expect("run cargo");
    assert!(
        output.status.success(),
        "generated crate failed:\n{}",
        String::from_utf8_lossy(&output.stderr)
    );
    String::from_utf8_lossy(&output.stdout).into_owned()
}

fn run_clang_binary(project: &Path, work: &str, args: &[&str]) -> String {
    run_clang_sources(project, work, args, &["main.c", "value.c"])
}

fn run_clang_sources(project: &Path, work: &str, args: &[&str], sources: &[&str]) -> String {
    let dir = Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("target/difftest-generated/matrix")
        .join(format!("{work}-c"));
    std::fs::create_dir_all(&dir).expect("create C output directory");
    let binary = dir.join("program");
    let status = std::process::Command::new("clang")
        .current_dir(project)
        .args(args)
        .args(sources)
        .arg("-o")
        .arg(&binary)
        .status()
        .expect("run clang");
    assert!(status.success(), "clang failed for {args:?}");
    let output = std::process::Command::new(&binary)
        .output()
        .expect("run C program");
    String::from_utf8_lossy(&output.stdout).into_owned()
}

#[test]
fn manifest_targets_use_their_own_compile_commands() {
    let project = matrix_fixture("generated");
    let manifest = project.join("manifest.json");
    for (target, sum, config) in [
        ("linux-x86_64", "100 + CONFIG_VALUE + 7", 1),
        ("linux-x86_64-gcc", "100 + CONFIG_VALUE + 7", 1),
        ("windows-x86_64", "100 + CONFIG_VALUE + TARGET_EXTRA", 2),
    ] {
        let work = format!("manifest-{target}");
        let (crate_dir, result) =
            translate_manifest(&work, &manifest, &project, &["--manifest-target", target]);
        result.unwrap_or_else(|error| panic!("{target}: {error}"));
        let value = std::fs::read_to_string(crate_dir.join("src/value.rs")).expect("read value.rs");
        assert!(value.contains(sum), "{target}: {value}");
        let constant = format!("const CONFIG_VALUE: i32 = {config}i32;");
        assert!(value.contains(&constant), "{target}: {value}");
    }
}

#[test]
fn manifest_selection_and_merge_match_c_with_same_configuration() {
    let project = matrix_fixture("generated");
    let manifest = project.join("manifest.json");
    let base = [
        "-DPROJECT_BASE=100",
        "-Iinclude",
        "-Igen-linux",
        "-DTARGET_EXTRA=7",
    ];
    for (work, selection, extra) in [
        (
            "manifest-plain",
            vec!["--manifest-target", "linux-x86_64"],
            vec![],
        ),
        (
            "manifest-fast",
            vec!["--manifest-target", "linux-x86_64", "--features", "fast"],
            vec!["-DFAST"],
        ),
        (
            "manifest-level",
            vec![
                "--manifest-target",
                "linux-x86_64",
                "--features",
                "level-two,small",
            ],
            vec!["-DLEVEL=2", "-DHAS_LEVEL", "-DSMALL"],
        ),
        (
            "manifest-merge",
            vec![
                "--merge",
                "--manifest-target",
                "linux-x86_64,windows-x86_64",
            ],
            vec![],
        ),
    ] {
        let (crate_dir, result) = translate_manifest(work, &manifest, &project, &selection);
        result.unwrap_or_else(|error| panic!("{work}: {error}"));
        let c_args: Vec<&str> = base.iter().chain(&extra).copied().collect();
        assert_eq!(
            run_cargo_binary(&crate_dir),
            run_clang_binary(&project, work, &c_args),
            "{work}"
        );
    }
}

#[test]
fn manifest_merge_gates_units_compiled_for_some_targets() {
    let project = matrix_fixture("split");
    let (crate_dir, result) = translate_manifest(
        "manifest-split",
        &project.join("manifest.json"),
        &project,
        &["--merge"],
    );
    result.unwrap_or_else(|error| panic!("manifest-split: {error}"));
    assert_eq!(
        run_cargo_binary(&crate_dir),
        run_clang_sources(
            &project,
            "manifest-split",
            &["-Iinclude"],
            &["main.c", "common.c", "unix.c"]
        )
    );
    let root = std::fs::read_to_string(crate_dir.join("src/main.rs")).expect("read main.rs");
    for declaration in [
        "#[path = \"common.rs\"]\nmod __slate_unit_common;\n#[cfg(unix)]\n",
        "#[cfg(unix)]\n#[path = \"unix.rs\"]\nmod __slate_unit_unix;\n",
        "#[cfg(windows)]\n#[path = \"win.rs\"]\nmod __slate_unit_win;\n",
    ] {
        assert!(root.contains(declaration), "{declaration} missing:\n{root}");
    }
}

#[test]
fn manifest_rejects_invalid_input() {
    let project = matrix_fixture("generated");
    let dir = Path::new(env!("CARGO_MANIFEST_DIR")).join("target/difftest-generated/matrix");
    std::fs::create_dir_all(&dir).expect("create manifest directory");
    let write = |name: &str, contents: serde_json::Value| {
        let path = dir.join(format!("{name}.json"));
        std::fs::write(&path, contents.to_string()).expect("write manifest");
        path
    };
    let database = |name: &str, args: &[&str], files: &[&str]| {
        let entries: Vec<serde_json::Value> = files
            .iter()
            .map(|file| {
                let mut arguments = vec!["/usr/bin/clang", "-c", file, "-Iinclude", "-Igen-linux"];
                arguments.extend(args);
                serde_json::json!({
                    "directory": project.display().to_string(),
                    "file": file,
                    "arguments": arguments,
                })
            })
            .collect();
        write(name, serde_json::json!(entries))
            .display()
            .to_string()
    };
    let linux = |compile_commands: &str| {
        serde_json::json!({
            "triple": "x86_64-unknown-linux-gnu",
            "flavor": "clang",
            "compile_commands": compile_commands,
        })
    };
    let both = database("manifest-db-both", &[], &["main.c", "value.c"]);
    let foreign = database(
        "manifest-db-foreign",
        &["--target=aarch64-linux-gnu"],
        &["main.c", "value.c"],
    );
    let extra = database(
        "manifest-db-extra",
        &["-DTARGET_EXTRA=1"],
        &["main.c", "value.c"],
    );
    let selected = ["--manifest-target", "a"];
    for (name, contents, expected) in [
        (
            "manifest-version",
            serde_json::json!({"version": 2, "targets": {"a": linux(&both)}}),
            "has version 2, the supported version is 1",
        ),
        (
            "manifest-no-targets",
            serde_json::json!({"version": 1, "targets": {}}),
            "manifest has no targets",
        ),
        (
            "manifest-unsupported-triple",
            serde_json::json!({"version": 1, "targets": {"a": {
                "triple": "mips-unknown-linux-gnu", "flavor": "clang", "compile_commands": both
            }}}),
            "manifest target a: unsupported target triple mips-unknown-linux-gnu",
        ),
        (
            "manifest-flavor-mismatch",
            serde_json::json!({"version": 1, "targets": {"a": {
                "triple": "x86_64-unknown-linux-musl", "flavor": "gcc", "compile_commands": both
            }}}),
            "manifest target a: x86_64-unknown-linux-musl does not support flavor gcc",
        ),
        (
            "manifest-bad-feature-name",
            serde_json::json!({"version": 1, "targets": {"a": linux(&both)},
                "features": {"not valid": ["X"]}}),
            "manifest feature \"not valid\" is not a valid Cargo feature name",
        ),
        (
            "manifest-feature-without-defines",
            serde_json::json!({"version": 1, "targets": {"a": linux(&both)},
                "features": {"x": []}}),
            "manifest feature x has no defines",
        ),
        (
            "manifest-invalid-names-unknown-feature",
            serde_json::json!({"version": 1, "targets": {"a": linux(&both)},
                "features": {"x": ["X"]}, "invalid_features": [["x", "y"]]}),
            "invalid_features names unknown manifest feature y",
        ),
        (
            "manifest-empty-invalid-group",
            serde_json::json!({"version": 1, "targets": {"a": linux(&both)},
                "invalid_features": [[]]}),
            "invalid_features entries need at least two features",
        ),
        (
            "manifest-unknown-field",
            serde_json::json!({"version": 1, "targets": {"a": {
                "triple": "x86_64-unknown-linux-gnu", "flavor": "clang",
                "compile_commands": both, "typo": 1
            }}}),
            "unknown field `typo`",
        ),
        (
            "manifest-foreign-target",
            serde_json::json!({"version": 1, "targets": {"a": linux(&foreign)}}),
            "is compiled for aarch64-linux-gnu, not x86_64-unknown-linux-gnu",
        ),
        (
            "manifest-feature-in-base",
            serde_json::json!({"version": 1, "targets": {"a": linux(&extra)},
                "features": {"extra": ["TARGET_EXTRA=2"]}}),
            "already sets feature macro TARGET_EXTRA, so feature extra cannot be turned off",
        ),
        (
            "manifest-missing-database",
            serde_json::json!({"version": 1, "targets": {"a": linux("missing.json")}}),
            "manifest target a: read compile commands",
        ),
    ] {
        let path = write(name, contents);
        let (_, result) = translate_manifest(name, &path, &project, &selected);
        let error = result.expect_err(name);
        assert!(error.contains(expected), "{name}: {error}");
    }
    let manifest = project.join("manifest.json");
    for (name, selection, expected) in [
        (
            "manifest-twice",
            vec!["--manifest", "manifest.json", "--manifest-target", "a"],
            "pass one --manifest",
        ),
        (
            "manifest-no-target-selected",
            vec![],
            "--manifest requires --manifest-target",
        ),
        (
            "manifest-unknown-target",
            vec!["--manifest-target", "nope"],
            "unknown manifest target nope",
        ),
        (
            "manifest-unknown-feature",
            vec!["--manifest-target", "linux-x86_64", "--features", "nope"],
            "unknown manifest feature nope",
        ),
        (
            "manifest-invalid-combination",
            vec![
                "--manifest-target",
                "linux-x86_64",
                "--features",
                "small,fast",
            ],
            "manifest features fast, small cannot be combined",
        ),
        (
            "manifest-and-compile-commands",
            vec![
                "--manifest-target",
                "linux-x86_64",
                "--compile-commands",
                "x.json",
            ],
            "--manifest cannot be combined with --compile-commands",
        ),
    ] {
        let (_, result) = translate_manifest(name, &manifest, &project, &selection);
        let error = result.expect_err(name);
        assert!(error.contains(expected), "{name}: {error}");
    }
}

fn slate_project(directory: &Path, args: &[&str]) -> Result<String, String> {
    let output = std::process::Command::new(env!("CARGO_BIN_EXE_slate"))
        .arg("project")
        .args(args)
        .current_dir(directory)
        .env("SLATE_SYSROOTS", slate_parser::sysroot::root())
        .env_remove("SLATE_TARGET")
        .env_remove("SLATE_CLANG_ARGS")
        .output()
        .expect("run slate project");
    if output.status.success() {
        Ok(String::from_utf8_lossy(&output.stdout).into_owned())
    } else {
        Err(String::from_utf8_lossy(&output.stderr).into_owned())
    }
}

fn read_manifest(path: &Path) -> serde_json::Value {
    serde_json::from_slice(&std::fs::read(path).expect("read manifest")).expect("parse manifest")
}

#[test]
fn project_commands_build_the_fixture_manifest() {
    let project = matrix_fixture("generated");
    let work = Path::new(env!("CARGO_MANIFEST_DIR")).join("target/difftest-generated/project-edit");
    std::fs::create_dir_all(&work).expect("create project edit directory");
    let manifest = work.join("manifest.json");
    let _ = std::fs::remove_file(&manifest);
    let manifest = manifest.display().to_string();
    let run = |args: &[&str]| {
        let mut full = vec![args[0], args[1], manifest.as_str()];
        full.extend(&args[2..]);
        slate_project(&project, &full)
    };
    let linux = ["build-linux/compile_commands.json"];
    let error = run(&["target", "add", "linux-x86_64", linux[0]]).expect_err("no triple");
    assert!(error.contains("names a triple, pass --triple"), "{error}");
    for args in [
        &[
            "target",
            "add",
            "linux-x86_64",
            linux[0],
            "--triple",
            "x86_64-linux-gnu",
        ][..],
        &[
            "target",
            "add",
            "linux-x86_64-gcc",
            linux[0],
            "--triple",
            "x86_64-unknown-linux-gnu",
            "--flavor",
            "gcc",
        ],
        &[
            "target",
            "add",
            "windows-x86_64",
            "build-windows/compile_commands.json",
            "--triple",
            "x86_64-pc-windows-msvc",
        ],
        &["feature", "add", "FAST", "SMALL", "NO_THING"],
        &[
            "feature",
            "add",
            "--name",
            "level-two",
            "LEVEL=2",
            "--define",
            "HAS_LEVEL",
        ],
        &["feature", "conflict", "fast", "SMALL"],
        &["feature", "conflict", "no-thing", "small"],
        &["feature", "remove", "NO_THING"],
    ] {
        run(args).unwrap_or_else(|error| panic!("{args:?}: {error}"));
    }
    assert_eq!(
        read_manifest(Path::new(&manifest)),
        read_manifest(&project.join("manifest.json"))
    );
    for (args, expected) in [
        (
            &[
                "target",
                "add",
                "windows-x86_64",
                "build-windows/compile_commands.json",
            ][..],
            "manifest already has target windows-x86_64, pass --replace to overwrite it",
        ),
        (
            &["feature", "add", "TARGET_EXTRA"],
            "the compile commands of targets linux-x86_64, linux-x86_64-gcc already set TARGET_EXTRA",
        ),
        (
            &["feature", "add", "FAST"],
            "manifest already has feature fast",
        ),
        (
            &["feature", "add", "HAS_LEVEL"],
            "feature level-two already defines HAS_LEVEL",
        ),
        (
            &["feature", "add", "NO_GZIP", "no_gzip"],
            "NO_GZIP and no_gzip both become feature no-gzip",
        ),
        (
            &["feature", "add", "9.X"],
            "feature name \"9.x\" from 9.X is not a valid Cargo feature name, pass --name",
        ),
        (
            &["feature", "remove", "MISSING"],
            "manifest has no feature or define MISSING",
        ),
        (
            &["feature", "conflict", "fast", "FAST"],
            "a conflict needs at least two different features",
        ),
        (
            &["target", "remove", "linux-x86_64", "missing"],
            "manifest has no target missing",
        ),
    ] {
        let error = run(args).expect_err(args[2]);
        assert!(error.contains(expected), "{args:?}: {error}");
    }
    assert_eq!(
        read_manifest(Path::new(&manifest)),
        read_manifest(&project.join("manifest.json"))
    );
    run(&[
        "target",
        "add",
        "windows-x86_64",
        "build-linux/compile_commands.json",
        "--triple",
        "x86_64-pc-windows-msvc",
        "--flavor",
        "msvc",
        "--replace",
    ])
    .expect("replace target");
    run(&["feature", "remove", "small"]).expect("remove feature");
    run(&["target", "remove", "linux-x86_64-gcc"]).expect("remove target");
    assert_eq!(
        read_manifest(Path::new(&manifest)),
        serde_json::json!({
            "version": 1,
            "targets": {
                "linux-x86_64": {
                    "triple": "x86_64-unknown-linux-gnu",
                    "flavor": "clang",
                    "compile_commands": "build-linux/compile_commands.json",
                },
                "windows-x86_64": {
                    "triple": "x86_64-pc-windows-msvc",
                    "flavor": "msvc",
                    "compile_commands": "build-linux/compile_commands.json",
                },
            },
            "features": {"fast": ["FAST"], "level-two": ["LEVEL=2", "HAS_LEVEL"]},
        })
    );
}

#[test]
fn project_target_add_infers_triple_flavor_and_build_target() {
    let project = matrix_fixture("generated");
    let work =
        Path::new(env!("CARGO_MANIFEST_DIR")).join("target/difftest-generated/project-infer");
    std::fs::create_dir_all(&work).expect("create project infer directory");
    let manifest = work.join("manifest.json");
    let _ = std::fs::remove_file(&manifest);
    let database = |name: &str, entries: &[(&str, &[&str], &str)]| {
        let entries: Vec<serde_json::Value> = entries
            .iter()
            .map(|(file, arguments, output)| {
                serde_json::json!({
                    "directory": project.display().to_string(),
                    "file": file,
                    "arguments": arguments,
                    "output": output,
                })
            })
            .collect();
        std::fs::write(work.join(name), serde_json::json!(entries).to_string())
            .expect("write compile commands");
    };
    let gcc: &[&str] = &[
        "/usr/bin/x86_64-linux-gnu-gcc",
        "-c",
        "main.c",
        "-Iinclude",
        "-Igen-linux",
    ];
    let gcc_value: &[&str] = &[
        "/usr/bin/x86_64-linux-gnu-gcc",
        "-c",
        "value.c",
        "-Iinclude",
        "-Igen-linux",
    ];
    let gcc_shared: &[&str] = &[
        "/usr/bin/x86_64-linux-gnu-gcc",
        "-c",
        "value.c",
        "-fPIC",
        "-Iinclude",
        "-Igen-linux",
    ];
    database(
        "gcc.json",
        &[
            ("main.c", gcc, "CMakeFiles/app.dir/main.c.o"),
            ("value.c", gcc_shared, "CMakeFiles/shared.dir/value.c.o"),
            ("value.c", gcc_value, "CMakeFiles/static.dir/value.c.o"),
        ],
    );
    let clang_cl: &[&str] = &[
        "clang-cl.exe",
        "--target=x86_64-pc-windows-msvc",
        "/c",
        "main.c",
        "/Iinclude",
        "/Igen-windows",
    ];
    database("clang-cl.json", &[("main.c", clang_cl, "app.dir/main.obj")]);
    let mixed: &[&str] = &[
        "/usr/bin/clang",
        "--target=aarch64-linux-gnu",
        "-c",
        "value.c",
    ];
    database(
        "mixed.json",
        &[("main.c", gcc, "a/main.o"), ("value.c", mixed, "a/value.o")],
    );
    let manifest = manifest.display().to_string();
    let work_dir = work.display().to_string();
    let add = |name: &str, database: &str, extra: &[&str]| {
        let mut args = vec![
            "target",
            "add",
            manifest.as_str(),
            name,
            database,
            "--project",
            work_dir.as_str(),
        ];
        args.extend(extra);
        slate_project(&work, &args)
    };
    let report = add("gnu", "gcc.json", &[]).expect("add gcc target");
    assert!(
        report.contains("target gnu: x86_64-unknown-linux-gnu gcc, 1 units from gcc.json"),
        "{report}"
    );
    assert!(
        report.contains(
            "build target static (others: app, shared, pass --build-target to choose one)"
        ),
        "{report}"
    );
    let report = add("gnu-app", "gcc.json", &["--build-target", "app"]).expect("add app target");
    assert!(
        report.contains("build target app (others: shared, static"),
        "{report}"
    );
    add("windows", "clang-cl.json", &[]).expect("add clang-cl target");
    let error = add("mixed", "mixed.json", &["--flavor", "gcc"]).expect_err("mixed triples");
    assert!(error.contains("compiles for several triples (aarch64-unknown-linux-gnu, x86_64-unknown-linux-gnu), pass --triple"), "{error}");
    let error =
        add("mixed", "mixed.json", &["--triple", "x86_64-linux-gnu"]).expect_err("mixed flavors");
    assert!(
        error.contains("uses compilers of several flavors (clang, gcc), pass --flavor"),
        "{error}"
    );
    let error = add(
        "mixed",
        "mixed.json",
        &["--triple", "x86_64-linux-gnu", "--flavor", "gcc"],
    )
    .expect_err("foreign command target");
    assert!(
        error.contains("is compiled for aarch64-linux-gnu, not x86_64-unknown-linux-gnu"),
        "{error}"
    );
    let error =
        add("bad", "gcc.json", &["--build-target", "nope"]).expect_err("unknown build target");
    assert!(
        error.contains("unknown build target nope, the compile commands have: app, shared, static"),
        "{error}"
    );
    assert_eq!(
        read_manifest(Path::new(&manifest)),
        serde_json::json!({
            "version": 1,
            "targets": {
                "gnu": {
                    "triple": "x86_64-unknown-linux-gnu",
                    "flavor": "gcc",
                    "compile_commands": "gcc.json",
                    "build_target": "static",
                },
                "gnu-app": {
                    "triple": "x86_64-unknown-linux-gnu",
                    "flavor": "gcc",
                    "compile_commands": "gcc.json",
                    "build_target": "app",
                },
                "windows": {
                    "triple": "x86_64-pc-windows-msvc",
                    "flavor": "msvc",
                    "compile_commands": "clang-cl.json",
                },
            },
        })
    );
}

#[test]
fn translation_uses_native_headers_without_sysroot() {
    let work =
        Path::new(env!("CARGO_MANIFEST_DIR")).join("target/difftest-generated/native-headers");
    let empty = work.join("empty-data");
    std::fs::create_dir_all(&empty).expect("create native header test directory");
    let source = work.join("hello.c");
    std::fs::write(
        &source,
        "#include <stdio.h>\n#include <stdlib.h>\nint main(void) { printf(\"%d\\n\", abs(-3)); return 0; }\n",
    )
    .expect("write native header source");
    let output = std::process::Command::new(env!("CARGO_BIN_EXE_slate"))
        .arg("translate")
        .arg(&source)
        .env_remove("SLATE_SYSROOTS")
        .env_remove("SLATE_COMPILER_HEADERS")
        .env_remove("SLATE_TARGET")
        .env_remove("SLATE_CLANG_ARGS")
        .env("XDG_DATA_HOME", &empty)
        .env("HOME", &empty)
        .env("LOCALAPPDATA", &empty)
        .env("APPDATA", &empty)
        .output()
        .expect("run Slate with native headers");
    assert!(
        output.status.success(),
        "translate failed without an installed sysroot:\n{}",
        String::from_utf8_lossy(&output.stderr)
    );
    assert!(String::from_utf8_lossy(&output.stdout).contains("println!"));
}

#[cfg(unix)]
#[test]
fn translate_project_uses_compile_database_compiler_headers() {
    use std::os::unix::fs::PermissionsExt;
    let work =
        Path::new(env!("CARGO_MANIFEST_DIR")).join("target/difftest-generated/compiler-headers");
    let headers = work.join("wrapper-include");
    let source_dir = work.join("src");
    std::fs::create_dir_all(&headers).expect("create wrapper include directory");
    std::fs::create_dir_all(&source_dir).expect("create source directory");
    std::fs::write(
        headers.join("slate_wrapper_marker.h"),
        "#define SLATE_WRAPPER_MARKER 42\n",
    )
    .expect("write marker header");
    let compiler = work.join("wrapper-cc");
    std::fs::write(
        &compiler,
        format!(
            "#!/bin/sh\nexec clang -isystem '{}' \"$@\"\n",
            headers.display()
        ),
    )
    .expect("write wrapper compiler");
    std::fs::set_permissions(&compiler, std::fs::Permissions::from_mode(0o755))
        .expect("make wrapper compiler executable");
    let source = source_dir.join("main.c");
    std::fs::write(
        &source,
        "#include <stdio.h>\n#include <slate_wrapper_marker.h>\nint main(void) { printf(\"%d\\n\", SLATE_WRAPPER_MARKER); return 0; }\n",
    )
    .expect("write source");
    let database = work.join("compile_commands.json");
    std::fs::write(
        &database,
        serde_json::to_vec(&serde_json::json!([{
            "directory": source_dir,
            "file": source,
            "arguments": [compiler, "-c", source],
        }]))
        .expect("encode compile commands"),
    )
    .expect("write compile commands");
    let output = std::process::Command::new(env!("CARGO_BIN_EXE_slate"))
        .arg("translate-project")
        .arg("--compile-commands")
        .arg(&database)
        .arg(&source_dir)
        .arg(work.join("out"))
        .env_remove("SLATE_SYSROOTS")
        .env_remove("SLATE_TARGET")
        .env_remove("SLATE_CLANG_ARGS")
        .output()
        .expect("run Slate with a compile database compiler");
    assert!(
        output.status.success(),
        "translate-project did not use the compile database compiler's headers:\n{}",
        String::from_utf8_lossy(&output.stderr)
    );
}
