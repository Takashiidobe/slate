mod support;

use std::path::{Path, PathBuf};

fn gcc_torture_jobs() -> usize {
    std::env::var("SLATE_GCC_TORTURE_JOBS")
        .ok()
        .and_then(|value| value.parse().ok())
        .filter(|jobs| *jobs > 0)
        .or_else(|| {
            std::env::var("SLATE_TEST_JOBS")
                .ok()
                .and_then(|value| value.parse().ok())
                .filter(|jobs| *jobs > 0)
        })
        .unwrap_or_else(|| {
            std::thread::available_parallelism()
                .map(usize::from)
                .unwrap_or(1)
        })
}

struct Corpus {
    dir: &'static str,
    gcc: bool,
}

const CLANG: Corpus = Corpus {
    dir: "fixtures.gcc-torture",
    gcc: false,
};

const GCC_ONLY: Corpus = Corpus {
    dir: "fixtures.gcc-torture.gcc-only",
    gcc: true,
};

impl Corpus {
    fn supported_root(&self) -> PathBuf {
        Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("tests")
            .join(self.dir)
    }

    fn unsupported_root(&self) -> PathBuf {
        Path::new(env!("CARGO_MANIFEST_DIR"))
            .join("tests")
            .join(format!("{}.unsupported", self.dir))
    }
}

fn collect_cases_in(dir: &Path, selected: &Option<String>, out: &mut Vec<(String, PathBuf)>) {
    if !dir.exists() {
        return;
    }
    for entry in std::fs::read_dir(dir).unwrap_or_else(|e| panic!("read {}: {e}", dir.display())) {
        let Ok(entry) = entry else {
            continue;
        };
        let path = entry.path();
        if path.extension().and_then(|e| e.to_str()) != Some("c") {
            continue;
        }
        let name = path.file_stem().unwrap().to_string_lossy().into_owned();
        if selected.as_ref().is_none_or(|selected| selected == &name) {
            out.push((name, path));
        }
    }
}

fn collect_cases(dir: &Path, triple: &str) -> Vec<(String, PathBuf)> {
    let selected = std::env::var("SLATE_GCC_TORTURE_FIXTURE").ok();
    let mut cases = Vec::new();
    collect_cases_in(dir, &selected, &mut cases);
    let arch = support::CrossTarget::fixture_arch(triple);
    collect_cases_in(&dir.join(arch), &selected, &mut cases);
    cases.sort();
    cases
}

fn run_cases(
    corpus: &Corpus,
    group: &str,
    dir: &Path,
    triple: &str,
    cross: Option<&support::CrossTarget>,
) -> Vec<(String, Result<(), String>)> {
    let cases = collect_cases(dir, triple);
    let jobs = gcc_torture_jobs();
    let work = Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("target/gcc-torture-suite")
        .join(triple)
        .join(corpus.dir)
        .join(group);
    std::fs::create_dir_all(&work).expect("create work dir");

    let translated = support::parallel_map_with_jobs(&cases, jobs, |(name, path)| {
        let generated = work.join(format!("{name}.generated.rs"));
        let extra_args = support::gnu_dg_option_flags_for_target(path, triple);
        let mut translate_args = extra_args.clone();
        if corpus.gcc {
            translate_args.push("--flavor=gcc".into());
        }
        if let Some(cross) = cross {
            translate_args.push(format!("-target={}", cross.rust_triple));
        }
        support::translate_slate(path, &generated, &translate_args).map(|()| support::Case {
            name: name.clone(),
            c_src: path.clone(),
            rs_src: generated,
            config: support::RunConfig {
                timeout_seconds: Some(5),
                c_args: extra_args,
                cc: corpus.gcc.then(|| "gcc".to_string()),
                ..support::RunConfig::default()
            },
        })
    });

    let mut compiled = Vec::new();
    let mut results = Vec::new();
    for ((name, _), result) in cases.iter().zip(translated) {
        match result {
            Ok(case) => compiled.push(case),
            Err(e) => results.push((name.clone(), Err(format!("translate failed: {e}")))),
        }
    }

    results.extend(support::compare_batch_with_jobs_for_target(
        &compiled, &work, jobs, cross,
    ));
    results.sort_by(|a, b| a.0.cmp(&b.0));
    results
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

fn assert_supported(corpus: &Corpus) {
    let mut failures = Vec::new();
    for triple in support::test_targets() {
        let cross = support::CrossTarget::for_triple(&triple);
        let list = corpus.unsupported_root().join(format!("{triple}.txt"));
        let mut expected_failures = target_unsupported(&list);
        let results = run_cases(
            corpus,
            "supported",
            &corpus.supported_root(),
            &triple,
            cross.as_ref(),
        );
        for (name, result) in results {
            let expected = expected_failures.remove(&name);
            match result {
                Err(_) if expected => {
                    eprintln!("xfail {triple} {name}");
                }
                Ok(()) if expected => {
                    failures.push((
                        format!("{triple}/{name}"),
                        format!("now passes on {triple}; remove it from {}", list.display()),
                    ));
                }
                Ok(()) => {}
                Err(e) => {
                    failures.push((format!("{triple}/{name}"), e));
                }
            }
        }
        if std::env::var("SLATE_GCC_TORTURE_FIXTURE").is_err() {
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
    assert!(
        failures.is_empty(),
        "{} supported tests failed:\n{}",
        corpus.dir,
        support::failure_report(&failures, &[])
    );
}

fn assert_unsupported_still_fail(corpus: &Corpus) {
    let mut unexpected_passes = Vec::new();
    for triple in support::test_targets() {
        let cross = support::CrossTarget::for_triple(&triple);
        let results = run_cases(
            corpus,
            "unsupported",
            &corpus.unsupported_root(),
            &triple,
            cross.as_ref(),
        );
        for (name, result) in results {
            if result.is_ok() {
                unexpected_passes.push(format!("{triple}/{name}"));
            }
        }
    }
    assert!(
        unexpected_passes.is_empty(),
        "{} test(s) now pass end-to-end -- promote them:\n{}",
        corpus.dir,
        unexpected_passes
            .iter()
            .map(|name| format!(
                "  git mv crates/slate/tests/{dir}.unsupported/{name}.c crates/slate/tests/{dir}/{name}.c",
                dir = corpus.dir
            ))
            .collect::<Vec<_>>()
            .join("\n")
    );
}

#[test]
fn gcc_torture_supported_tests_match_c() {
    assert_supported(&CLANG);
}

#[test]
fn gcc_torture_unsupported_tests_still_fail() {
    assert_unsupported_still_fail(&CLANG);
}

#[test]
fn gcc_torture_gcc_only_supported_tests_match_c() {
    assert_supported(&GCC_ONLY);
}

#[test]
fn gcc_torture_gcc_only_unsupported_tests_still_fail() {
    assert_unsupported_still_fail(&GCC_ONLY);
}

#[test]
#[ignore]
fn gcc_torture_unsupported_triage_report() {
    for triple in support::test_targets() {
        let cross = support::CrossTarget::for_triple(&triple);
        support::print_triage(
            &format!("{triple} "),
            &run_cases(
                &CLANG,
                "unsupported",
                &CLANG.unsupported_root(),
                &triple,
                cross.as_ref(),
            ),
        );
        support::print_triage(
            &format!("{triple} gcc-only "),
            &run_cases(
                &GCC_ONLY,
                "unsupported",
                &GCC_ONLY.unsupported_root(),
                &triple,
                cross.as_ref(),
            ),
        );
    }
}
