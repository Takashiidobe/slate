#[path = "support/mod.rs"]
mod support;
use support::{cargo_toml, filecheck, fresh_tree, manifest};

use slate_ir::target_info::TargetInfo;
use std::collections::BTreeSet;
use std::path::{Path, PathBuf};
use std::process::Command;
use std::sync::Mutex;
use std::sync::atomic::{AtomicUsize, Ordering};

const TRIPLE: &str = "x86_64-unknown-linux-gnu";
const PROJECTION_TRIPLES: &str =
    "x86_64-unknown-linux-gnu,aarch64-apple-darwin,x86_64-pc-windows-msvc";
fn fixture_workers() -> usize {
    std::env::var("SLATE_TEST_JOBS")
        .ok()
        .and_then(|value| value.parse().ok())
        .filter(|jobs| *jobs > 0)
        .unwrap_or_else(|| {
            std::thread::available_parallelism()
                .map(usize::from)
                .unwrap_or(4)
        })
}

fn fixtures() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).join("tests/fixtures.merge")
}

fn work() -> PathBuf {
    support::paths::target_dir().join("difftest-generated/merge")
}

fn merge(manifest: &Path, crate_dir: &Path, sources: &[PathBuf]) -> (String, String, i32) {
    let manifest_text = std::fs::read_to_string(manifest).unwrap_or_default();
    let key = support::sources_translation_key(
        &fixtures(),
        sources,
        &format!("merge:{PROJECTION_TRIPLES}"),
        &[manifest_text],
    );
    let cache_path = crate_dir.with_file_name(format!(
        "{}.merge-cache.json",
        crate_dir.file_name().unwrap().to_string_lossy()
    ));
    if let Some(key) = key.as_deref()
        && let Some(cached) = std::fs::read(&cache_path)
            .ok()
            .and_then(|bytes| serde_json::from_slice::<serde_json::Value>(&bytes).ok())
        && cached["key"].as_str() == Some(key)
        && let (Some(stdout), Some(stderr), Some(code)) = (
            cached["stdout"].as_str(),
            cached["stderr"].as_str(),
            cached["code"].as_i64(),
        )
        && (code != 0 || crate_dir.join("Cargo.toml").is_file())
    {
        return (stdout.to_string(), stderr.to_string(), code as i32);
    }

    let _ = std::fs::remove_file(&cache_path);
    let previous = support::fresh_crate_dir(crate_dir).expect("prepare crate directory");
    let mut command = Command::new(env!("CARGO_BIN_EXE_slate"));
    command
        .arg("translate-project")
        .arg("--manifest")
        .arg(manifest)
        .args(["--merge", "--check-projection", "all"])
        .args(["--projection-triples", PROJECTION_TRIPLES])
        .arg(fixtures())
        .arg(crate_dir)
        .env("SLATE_SYSROOTS", slate_parser::sysroot::root())
        .env("SLATE_CHECK_MACRO_TEMPLATES", "1")
        .env("SLATE_CHECK_MACRO_STRUCTURE", "1")
        .env_remove("SLATE_TARGET")
        .env_remove("SLATE_CLANG_ARGS");
    let output = command.output().expect("run slate translate-project");
    fresh_tree::keep_unchanged_mtimes(&previous, crate_dir);
    let stdout = String::from_utf8_lossy(&output.stdout).into_owned();
    let stderr = String::from_utf8_lossy(&output.stderr).into_owned();
    let code = output.status.code().unwrap_or(-1);
    if output.status.code().is_some()
        && let Some(key) = key
        && (code != 0 || crate_dir.join("Cargo.toml").is_file())
    {
        let record = serde_json::json!({
            "key": key,
            "stdout": &stdout,
            "stderr": &stderr,
            "code": code,
        });
        let _ = std::fs::write(&cache_path, record.to_string());
    }
    (stdout, stderr, code)
}

fn crate_sources(crate_dir: &Path) -> String {
    let mut paths: Vec<PathBuf> = std::fs::read_dir(crate_dir.join("src"))
        .map(|entries| {
            entries
                .map(|entry| entry.expect("crate file").path())
                .collect()
        })
        .unwrap_or_default();
    paths.retain(|path| path.extension().is_some_and(|extension| extension == "rs"));
    paths.sort();
    let mut text = String::new();
    for path in paths {
        let name = path.file_name().unwrap().to_string_lossy().into_owned();
        text.push_str(&format!("file {name}\n"));
        text.push_str(&std::fs::read_to_string(&path).expect("read generated source"));
    }
    let profiles = cargo_toml::read_manifest(&crate_dir.join("Cargo.toml"))
        .and_then(|manifest| cargo_toml::render_package_profiles(&manifest, "<crate>"))
        .unwrap_or_default();
    if !profiles.is_empty() {
        text.push_str(&format!("file Cargo.toml profiles\n{profiles}"));
    }
    text
}

fn spec_features(spec: &serde_json::Value) -> serde_json::Map<String, serde_json::Value> {
    spec["features"].as_object().cloned().unwrap_or_default()
}

fn feature_sets(spec: &serde_json::Value) -> Vec<Vec<String>> {
    let names: Vec<String> = spec_features(spec).keys().cloned().collect();
    let invalid = |set: &[String]| {
        spec["invalid_features"]
            .as_array()
            .into_iter()
            .flatten()
            .any(|group| {
                group
                    .as_array()
                    .expect("invalid group")
                    .iter()
                    .all(|name| set.iter().any(|known| name == known.as_str()))
            })
    };
    (0u32..1 << names.len())
        .map(|bits| {
            names
                .iter()
                .enumerate()
                .filter(|(index, _)| bits >> index & 1 == 1)
                .map(|(_, name)| name.clone())
                .collect::<Vec<_>>()
        })
        .filter(|set| !invalid(set))
        .collect()
}

fn run_c(sources: &[PathBuf], defines: &[String], out: &Path) -> Option<String> {
    let inputs: Vec<&Path> = sources.iter().map(PathBuf::as_path).collect();
    let key = serde_json::to_string(&(1u32, "clang", "-fcommon", sources, defines)).ok()?;
    support::compile_c_cached(&inputs, out, &key, "clang compile failed", |temporary| {
        Command::new("clang")
            .args(sources)
            .args(defines.iter().map(|define| format!("-D{define}")))
            .arg("-fcommon")
            .arg("-o")
            .arg(temporary)
            .output()
            .map_err(|e| format!("run clang: {e}"))
    })
    .ok()?;
    let output = Command::new(out).output().expect("run C binary");
    Some(format!(
        "{}exit: {:?}\n",
        String::from_utf8_lossy(&output.stdout),
        output.status.code()
    ))
}

fn feature_target_dir(stem: &str, features: &[String]) -> PathBuf {
    let set = if features.is_empty() {
        "default".to_string()
    } else {
        features.join("+")
    };
    work().join("cargo-targets").join(stem).join(set)
}

fn build_library(crate_dir: &Path, features: &[String], stem: &str) -> Result<(), String> {
    support::build_project_release_with_features(
        crate_dir,
        &feature_target_dir(stem, features),
        features,
    )?;
    Ok(())
}

fn run_rust(crate_dir: &Path, features: &[String], stem: &str) -> Result<String, String> {
    let executable = support::build_project_release_with_features(
        crate_dir,
        &feature_target_dir(stem, features),
        features,
    )?
    .ok_or_else(|| format!("no binary artifact built in {}", crate_dir.display()))?;
    let output = Command::new(executable)
        .output()
        .map_err(|error| format!("run binary: {error}"))?;
    if !output.status.success() && output.stdout.is_empty() {
        return Err(String::from_utf8_lossy(&output.stderr).into_owned());
    }
    Ok(format!(
        "{}exit: {:?}\n",
        String::from_utf8_lossy(&output.stdout),
        output.status.code()
    ))
}

fn differential(
    spec: &serde_json::Value,
    crate_dir: &Path,
    stem: &str,
    sources: &[PathBuf],
) -> Vec<String> {
    let features = spec_features(spec);
    let defines = |set: &[String]| -> Vec<String> {
        features
            .iter()
            .filter(|(name, _)| set.contains(name))
            .flat_map(|(_, defines)| defines.as_array().expect("defines"))
            .map(|define| define.as_str().expect("define").to_string())
            .collect()
    };
    let mut failures = Vec::new();
    if !crate_dir.join("src/main.rs").exists() {
        return feature_sets(spec)
            .into_iter()
            .filter_map(|set| {
                build_library(crate_dir, &set, stem)
                    .err()
                    .map(|error| format!("[{}]: {error}", set.join(",")))
            })
            .collect();
    }
    for set in feature_sets(spec) {
        use std::hash::{Hash, Hasher};
        let defines = defines(&set);
        let binary = if defines.is_empty() {
            work().join(format!("{stem}-c"))
        } else {
            let mut hasher = std::hash::DefaultHasher::new();
            defines.hash(&mut hasher);
            work().join(format!("{stem}-{:016x}-c", hasher.finish()))
        };
        let Some(expected) = run_c(sources, &defines, &binary) else {
            continue;
        };
        match run_rust(crate_dir, &set, stem) {
            Ok(actual) if actual == expected => {}
            Ok(actual) => failures.push(format!(
                "[{}]: C printed {expected:?}, Rust printed {actual:?}",
                set.join(",")
            )),
            Err(error) => failures.push(format!("[{}]: {error}", set.join(","))),
        }
    }
    failures
}

fn merge_fixture(source: &Path) -> Result<(), String> {
    let stem = source.file_stem().unwrap().to_string_lossy().into_owned();
    let text = std::fs::read_to_string(source).map_err(|e| format!("read: {e}"))?;
    let base = std::fs::read(fixtures().join("targets.json")).map_err(|e| format!("read: {e}"))?;
    let mut spec: serde_json::Value =
        serde_json::from_slice(&base).map_err(|e| format!("parse targets: {e}"))?;
    let mut sources = vec![format!("{stem}.c")];
    sources.extend(
        text.lines()
            .find_map(|line| line.strip_prefix("// merge-sources:"))
            .into_iter()
            .flat_map(str::split_whitespace)
            .map(str::to_string),
    );
    if let Some(args) = text
        .lines()
        .find_map(|line| line.strip_prefix("// merge-linux-args:"))
    {
        spec["targets"]["linux-x86_64"]["args"] =
            serde_json::json!(args.split_whitespace().collect::<Vec<_>>());
    }
    let targets = spec["targets"].as_object_mut().expect("spec targets");
    if let Some(other) = text
        .lines()
        .find_map(|line| line.strip_prefix("// merge-second-target:"))
    {
        let fields: Vec<&str> = other.split_whitespace().collect();
        targets.remove("windows-x86_64");
        targets.insert(
            fields[0].to_string(),
            serde_json::json!({"triple": fields[1], "flavor": fields[2]}),
        );
    }
    if let Some(extra) = text
        .lines()
        .find_map(|line| line.strip_prefix("// merge-extra-targets:"))
    {
        let fields: Vec<&str> = extra.split_whitespace().collect();
        for target in fields.chunks(3) {
            targets.insert(
                target[0].to_string(),
                serde_json::json!({"triple": target[1], "flavor": target[2]}),
            );
        }
    }
    for line in text.lines() {
        if let Some(fields) = line.strip_prefix("// merge-target-args:") {
            let mut fields = fields.split_whitespace();
            let name = fields.next().expect("merge-target-args target");
            targets[name]["args"] = serde_json::json!(fields.collect::<Vec<_>>());
        }
    }
    if let Some(names) = text
        .lines()
        .find_map(|line| line.strip_prefix("// merge-features:"))
    {
        spec["features"] = names
            .split_whitespace()
            .map(|name| (name.to_string(), serde_json::json!([name.to_uppercase()])))
            .collect::<serde_json::Map<_, _>>()
            .into();
        spec["invalid_features"] = serde_json::json!([]);
    }
    let manifest_path = manifest::write_manifest(
        &spec,
        &sources,
        &fixtures(),
        &work().join(format!("{stem}.json")),
    );
    let crate_dir = work().join("crates").join(&stem);
    let source_paths: Vec<PathBuf> = sources.iter().map(|path| fixtures().join(path)).collect();
    let (stdout, stderr, code) = merge(&manifest_path, &crate_dir, &source_paths);
    let generated = crate_sources(&crate_dir);
    let report: String = stdout
        .lines()
        .filter(|line| !line.starts_with("wrote "))
        .map(|line| format!("{line}\n"))
        .collect();
    let output = format!("{report}{stderr}exit: {code}\n{generated}");
    let dir = work().join(TRIPLE);
    std::fs::create_dir_all(&dir).map_err(|e| format!("create {}: {e}", dir.display()))?;
    std::fs::write(dir.join(format!("{stem}.generated.rs")), &output)
        .map_err(|e| format!("write output: {e}"))?;
    std::fs::write(dir.join(format!("{stem}.runtime-ok")), b"")
        .map_err(|e| format!("write marker: {e}"))?;
    let mut failures = Vec::new();
    match std::fs::read_to_string(crate_dir.join("merge-report.txt")) {
        Ok(written) if written == report => {}
        Ok(written) => failures.push(format!("merge-report.txt differs: {written}")),
        Err(error) if error.kind() == std::io::ErrorKind::NotFound && report.is_empty() => {}
        Err(error) => failures.push(format!("read merge-report.txt: {error}")),
    }
    let expected_code = text
        .lines()
        .find_map(|line| line.strip_prefix("// merge-expect-exit:"))
        .map_or(0, |code| code.trim().parse().expect("expected exit code"));
    if code != expected_code {
        failures.push(format!("merge exited {code}: {stderr}"));
    }
    if let Err(error) = filecheck::check_generated_rust(
        source,
        &text,
        &sort_items(&output),
        TRIPLE,
        &dir.join("filecheck").join(&stem),
    ) {
        failures.push(error);
    }
    if code == 0 {
        failures.extend(differential(&spec, &crate_dir, &stem, &source_paths));
    }
    if failures.is_empty() {
        Ok(())
    } else {
        Err(failures.join("\n"))
    }
}

fn prune_stale_merge_entries(sources: &[PathBuf]) {
    let active: BTreeSet<String> = sources
        .iter()
        .filter_map(|path| path.file_stem().map(|s| s.to_string_lossy().into_owned()))
        .collect();
    let base = work();
    if let Ok(entries) = std::fs::read_dir(base.join("crates")) {
        for entry in entries.flatten() {
            let path = entry.path();
            let Some(name) = path.file_name().and_then(|n| n.to_str()) else {
                continue;
            };
            let stem = name.strip_suffix(".merge-cache.json").unwrap_or(name);
            if stem != "zlib-sample" && !active.contains(stem) {
                if path.is_dir() {
                    let _ = std::fs::remove_dir_all(&path);
                } else {
                    let _ = std::fs::remove_file(&path);
                }
            }
        }
    }
    if let Ok(entries) = std::fs::read_dir(base.join("cargo-targets")) {
        for entry in entries.flatten() {
            let path = entry.path();
            let Some(name) = path.file_name().and_then(|n| n.to_str()) else {
                continue;
            };
            if path.is_dir() && !active.contains(name) {
                let _ = std::fs::remove_dir_all(&path);
            }
        }
    }
    if let Ok(entries) = std::fs::read_dir(&base) {
        for entry in entries.flatten() {
            let path = entry.path();
            let Some(name) = path.file_name().and_then(|n| n.to_str()) else {
                continue;
            };
            if path.is_dir() && (name == "cargo-target" || name.starts_with("cargo-target-")) {
                let _ = std::fs::remove_dir_all(&path);
            }
        }
    }
}

#[test]
fn merge_filecheck() {
    let filter = std::env::var("SLATE_DIFF_FIXTURE").ok();
    let mut sources: Vec<PathBuf> = std::fs::read_dir(fixtures())
        .expect("read merge fixtures")
        .map(|entry| entry.expect("merge fixture").path())
        .filter(|path| path.extension().is_some_and(|extension| extension == "c"))
        .filter(|path| {
            filter
                .as_deref()
                .is_none_or(|filter| path.file_stem().is_some_and(|stem| stem == filter))
        })
        .collect();
    sources.sort();
    assert!(!sources.is_empty(), "no merge fixtures selected");
    if filter.is_none() {
        prune_stale_merge_entries(&sources);
    }
    let next = AtomicUsize::new(0);
    let failures = Mutex::new(Vec::new());
    std::thread::scope(|scope| {
        for _ in 0..fixture_workers() {
            let (next, failures, sources) = (&next, &failures, &sources);
            scope.spawn(move || {
                while let Some(source) = sources.get(next.fetch_add(1, Ordering::Relaxed)) {
                    if let Err(error) = merge_fixture(source) {
                        failures
                            .lock()
                            .expect("failure list")
                            .push(format!("{}: {error}", source.display()));
                    }
                }
            });
        }
    });
    let mut failures = failures.into_inner().expect("failure list");
    failures.sort();
    assert!(failures.is_empty(), "{}", failures.join("\n"));
}

#[test]
fn target_properties_match_rustc() {
    let workspace = Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
    let manifest =
        std::fs::read(workspace.join("tools/corpus/manifests/zlib.json")).expect("manifest");
    let manifest: serde_json::Value = serde_json::from_slice(&manifest).expect("parse manifest");
    let targets: Vec<(String, BTreeSet<String>, BTreeSet<String>)> = manifest["targets"]
        .as_object()
        .expect("manifest targets")
        .values()
        .map(|target| {
            let triple = target["triple"].as_str().expect("triple");
            let info = TargetInfo::for_triple(triple).expect("known triple");
            let ours = slate::project::cfg::target_properties(&info)
                .iter()
                .map(|atom| atom.render().replace(" = ", "="))
                .collect();
            let printed = Command::new("rustc")
                .args(["--print", "cfg", "--target", triple])
                .output()
                .expect("run rustc");
            let theirs = String::from_utf8_lossy(&printed.stdout)
                .lines()
                .map(str::to_string)
                .collect();
            (triple.to_string(), ours, theirs)
        })
        .collect();
    let atoms: BTreeSet<&String> = targets.iter().flat_map(|(_, ours, _)| ours).collect();
    for (triple, ours, theirs) in &targets {
        for atom in &atoms {
            assert_eq!(
                ours.contains(*atom),
                theirs.contains(*atom),
                "{triple}: {atom}"
            );
        }
    }
}

#[test]
fn zlib_projection_sample() {
    let Some(home) = std::env::var_os("HOME") else {
        return;
    };
    let project = Path::new(&home).join("c-corpus/zlib");
    if !project.join("build-clang").is_dir() {
        eprintln!("skipping: {} is not configured", project.display());
        return;
    }
    let workspace = Path::new(env!("CARGO_MANIFEST_DIR")).join("../..");
    let manifest = workspace.join("tools/corpus/manifests/zlib.json");
    let crate_dir = work().join("crates/zlib-sample");
    let marker = work().join("zlib-sample.ok");
    let key = support::project_translation_key(
        &project,
        "zlib-projection",
        &[std::fs::read_to_string(&manifest).expect("read zlib manifest")],
    );
    if key
        .as_ref()
        .is_some_and(|key| std::fs::read_to_string(&marker).is_ok_and(|old| old == *key))
    {
        return;
    }
    let _ = std::fs::remove_file(&marker);
    let _ = std::fs::remove_dir_all(&crate_dir);
    let output = Command::new(env!("CARGO_BIN_EXE_slate"))
        .arg("translate-project")
        .arg("--manifest")
        .arg(manifest)
        .args(["--merge", "--manifest-target", "linux-x86_64"])
        .args(["--check-projection", "8"])
        .arg(&project)
        .arg(&crate_dir)
        .env("SLATE_SYSROOTS", slate_parser::sysroot::root())
        .env_remove("SLATE_TARGET")
        .env_remove("SLATE_CLANG_ARGS")
        .output()
        .expect("run slate translate-project");
    let stdout = String::from_utf8_lossy(&output.stdout);
    assert!(
        output.status.success() && stdout.contains(" 0 mismatches"),
        "{stdout}{}",
        String::from_utf8_lossy(&output.stderr)
    );
    if let Some(key) = key {
        std::fs::write(&marker, key).expect("write zlib marker");
    }
}

fn sort_items(output: &str) -> String {
    fn flush(out: &mut String, chunks: &mut Vec<Vec<&str>>) {
        chunks.sort();
        for (index, chunk) in chunks.drain(..).enumerate() {
            if index > 0 {
                out.push('\n');
            }
            for line in chunk {
                out.push_str(line);
                out.push('\n');
            }
        }
    }
    let mut out = String::new();
    let mut chunks: Vec<Vec<&str>> = Vec::new();
    let mut open = false;
    let mut in_file = false;
    for line in output.lines() {
        if line.starts_with("file ") {
            flush(&mut out, &mut chunks);
            open = false;
            in_file = true;
            out.push_str(line);
            out.push('\n');
        } else if !in_file {
            out.push_str(line);
            out.push('\n');
        } else if line.trim().is_empty() {
            open = false;
        } else {
            if !open {
                chunks.push(Vec::new());
                open = true;
            }
            chunks.last_mut().unwrap().push(line);
        }
    }
    flush(&mut out, &mut chunks);
    out
}
