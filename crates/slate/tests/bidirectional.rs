mod support;

use std::path::{Path, PathBuf};
use std::process::Command;

const AARCH64_TRIPLE: &str = "aarch64-unknown-linux-gnu";
const ARMV7_TRIPLE: &str = "armv7-unknown-linux-gnueabihf";
const I686_TRIPLE: &str = "i686-unknown-linux-gnu";
const SIDES: [&str; 2] = ["caller", "callee"];
const LEGS: [(&str, Side, Side); 3] = [
    ("native-slate", Side::Native, Side::Slate),
    ("slate-native", Side::Slate, Side::Native),
    ("slate-slate", Side::Slate, Side::Slate),
];

#[derive(Clone, Copy)]
enum Side {
    Native,
    Slate,
}

fn manifest_dir() -> &'static Path {
    Path::new(env!("CARGO_MANIFEST_DIR"))
}

fn fixtures_root() -> PathBuf {
    manifest_dir().join("tests/fixtures.bidirectional")
}

fn driver() -> PathBuf {
    fixtures_root().join("driver.c")
}

fn files_with_extension(dir: &Path, extension: &str) -> Vec<PathBuf> {
    let mut files: Vec<PathBuf> = std::fs::read_dir(dir)
        .into_iter()
        .flatten()
        .filter_map(|entry| entry.ok().map(|entry| entry.path()))
        .filter(|path| path.extension().is_some_and(|ext| ext == extension))
        .collect();
    files.sort();
    files
}

#[derive(Default)]
struct FixtureConfig {
    platforms: Option<Vec<String>>,
    args: Vec<String>,
    translate_args: Vec<String>,
}

impl FixtureConfig {
    fn path(fixture: &Path) -> PathBuf {
        fixture.join("bidirectional.json")
    }

    fn load(fixture: &Path) -> Self {
        let path = Self::path(fixture);
        let Ok(text) = std::fs::read_to_string(&path) else {
            return Self::default();
        };
        let value: serde_json::Value = serde_json::from_str(&text)
            .unwrap_or_else(|error| panic!("{}: {error}", path.display()));
        let strings = |key: &str| {
            value.get(key).map(|list| {
                list.as_array()
                    .unwrap_or_else(|| panic!("{}: `{key}` must be a list", path.display()))
                    .iter()
                    .map(|item| {
                        item.as_str()
                            .unwrap_or_else(|| panic!("{}: `{key}` holds strings", path.display()))
                            .to_owned()
                    })
                    .collect::<Vec<_>>()
            })
        };
        Self {
            platforms: strings("platforms"),
            args: strings("args").unwrap_or_default(),
            translate_args: strings("translate_args").unwrap_or_default(),
        }
    }

    fn runs_on(&self, platform: &Platform) -> bool {
        match &self.platforms {
            Some(platforms) => platforms
                .iter()
                .any(|name| name == platform.name || name == platform.triple),
            None => !platform.opt_in,
        }
    }
}

fn fixtures(
    platform: &Platform,
    root: &Path,
    unsupported: bool,
) -> Vec<(String, PathBuf, FixtureConfig)> {
    let selected = std::env::var("SLATE_DIFF_FIXTURE").ok();
    let entries = match std::fs::read_dir(root) {
        Ok(entries) => entries,
        Err(error) if unsupported && error.kind() == std::io::ErrorKind::NotFound => {
            return Vec::new();
        }
        Err(error) => panic!("read bidirectional fixtures in {}: {error}", root.display()),
    };
    let mut fixtures: Vec<_> = entries
        .filter_map(|entry| {
            let path = entry.ok()?.path();
            let name = path.file_name()?.to_string_lossy().into_owned();
            if SIDES
                .iter()
                .any(|side| !path.join(format!("{side}.c")).is_file())
                || selected.as_ref().is_some_and(|selected| *selected != name)
            {
                return None;
            }
            let config = FixtureConfig::load(&path);
            config.runs_on(platform).then_some((name, path, config))
        })
        .collect();
    fixtures.sort_by(|left, right| left.0.cmp(&right.0));
    fixtures
}

struct Platform {
    name: &'static str,
    triple: &'static str,
    cross: Option<support::CrossTarget>,
    opt_in: bool,
}

impl Platform {
    fn linux() -> Self {
        Self {
            name: "linux",
            triple: env!("SLATE_BUILD_TARGET"),
            cross: None,
            opt_in: false,
        }
    }

    fn cross(name: &'static str, cross: support::CrossTarget, opt_in: bool) -> Self {
        Self {
            name,
            triple: cross.rust_triple,
            cross: Some(cross),
            opt_in,
        }
    }

    fn cc(&self) -> (String, Vec<String>) {
        match &self.cross {
            Some(cross) => (cross.cc.clone(), cross.cc_extra_args.clone()),
            None => (support::cc(), Vec::new()),
        }
    }

    fn translate_args(&self) -> Vec<String> {
        let mut args = vec!["-std=c23".to_string()];
        if self.cross.is_some() {
            args.push(format!("--target={}", self.triple));
        }
        args
    }

    fn compile_object(
        &self,
        fixture: &Path,
        config: &FixtureConfig,
        source: &Path,
        out: &Path,
    ) -> Result<(), String> {
        let mut inputs = vec![source.to_path_buf()];
        inputs.extend(files_with_extension(fixture, "h"));
        inputs.extend(Some(FixtureConfig::path(fixture)).filter(|path| path.is_file()));
        let (cc, cc_args) = self.cc();
        let key = serde_json::to_string(&(1, self.triple, &cc, &cc_args, source, &config.args))
            .map_err(|e| format!("encode bidirectional C cache key: {e}"))?;
        let inputs: Vec<&Path> = inputs.iter().map(PathBuf::as_path).collect();
        let what = format!("{} build of {}", self.name, out.display());
        support::compile_c_cached(&inputs, out, &key, &what, |temporary| {
            Command::new(&cc)
                .args(&cc_args)
                .args(["-O0", "-std=c23", "-c"])
                .args(&config.args)
                .arg(format!("-I{}", fixture.display()))
                .arg("-o")
                .arg(temporary)
                .arg(source)
                .output()
                .map_err(|e| format!("spawn {cc}: {e}"))
        })
    }

    fn translate(
        &self,
        fixture: &Path,
        config: &FixtureConfig,
        work: &Path,
        side: &str,
    ) -> Result<PathBuf, String> {
        let source = fixture.join(format!("{side}.c"));
        let crate_dir = work.join(side);
        let previous = support::fresh_tree::set_aside(&crate_dir);
        std::fs::create_dir_all(&crate_dir).map_err(|e| e.to_string())?;
        let mut arguments = vec!["clang".to_string()];
        arguments.extend(self.translate_args());
        arguments.extend(config.args.iter().cloned());
        arguments.extend(config.translate_args.iter().cloned());
        arguments.push(format!("-I{}", fixture.display()));
        arguments.push(source.display().to_string());
        let database = work.join(format!("{side}.json"));
        let entries = serde_json::json!([{
            "directory": fixture, "file": source, "arguments": arguments,
        }]);
        std::fs::write(&database, serde_json::to_vec(&entries).unwrap())
            .map_err(|e| e.to_string())?;
        let output = Command::new(env!("CARGO_BIN_EXE_slate"))
            .env("SLATE_SYSROOTS", slate_parser::sysroot::root())
            .arg("translate-project")
            .arg("--compile-commands")
            .arg(&database)
            .args(["--crate-type", "staticlib"])
            .arg(fixture)
            .arg(&crate_dir)
            .output()
            .map_err(|e| format!("spawn slate translate-project: {e}"))?;
        support::fresh_tree::keep_unchanged_mtimes(&previous, &crate_dir);
        if !output.status.success() {
            let stderr = String::from_utf8_lossy(&output.stderr);
            assert!(
                !stderr.contains("invalid slate-parser IR"),
                "{}: {stderr}",
                fixture.display()
            );
            return Err(format!(
                "slate translate-project {side}.c failed:\n{stderr}"
            ));
        }
        support::build_project_staticlib_for_target(&crate_dir, self.cross.as_ref())
    }

    fn link(&self, inputs: &[&Path], out: &Path) -> Result<(), String> {
        let (cc, cc_args) = self.cc();
        let output = Command::new(&cc)
            .args(&cc_args)
            .arg("-o")
            .arg(out)
            .args(inputs)
            .args(self.cross.iter().flat_map(|cross| &cross.cc_link_args))
            .args(["-lm", "-lpthread", "-ldl"])
            .output()
            .map_err(|e| format!("spawn {cc}: {e}"))?;
        if output.status.success() {
            Ok(())
        } else {
            Err(format!(
                "link failed:\n{}",
                String::from_utf8_lossy(&output.stderr)
            ))
        }
    }

    fn run(&self, binary: &Path, work: &Path) -> Result<support::Run, String> {
        let config = support::RunConfig {
            timeout_seconds: Some(120),
            ..Default::default()
        };
        support::run_with_config_for_target(binary, &config, work, self.cross.as_ref())
    }

    fn check(
        &self,
        fixture: &Path,
        name: &str,
        config: &FixtureConfig,
        unsupported: bool,
    ) -> Result<(), String> {
        let bucket = if unsupported {
            "bidirectional-unsupported"
        } else {
            "bidirectional"
        };
        let work = manifest_dir()
            .join("target/difftest-generated")
            .join(bucket)
            .join(self.triple)
            .join(name);
        std::fs::create_dir_all(&work).map_err(|e| e.to_string())?;
        let driver_object = work.join("driver.o");
        self.compile_object(fixture, config, &driver(), &driver_object)?;
        let mut native = Vec::new();
        for side in SIDES {
            let object = work.join(format!("{side}.o"));
            self.compile_object(fixture, config, &fixture.join(format!("{side}.c")), &object)?;
            native.push(object);
        }
        let oracle_binary = work.join("native");
        self.link(&[&driver_object, &native[0], &native[1]], &oracle_binary)?;
        let oracle = self.run(&oracle_binary, &work)?;
        if oracle.exit() != Some(0) || oracle.stdout().is_empty() {
            return Err(format!(
                "native caller and callee are not a usable oracle (exit {:?}):\n{}",
                oracle.exit(),
                String::from_utf8_lossy(oracle.stdout())
            ));
        }
        let translated: Vec<Result<PathBuf, String>> = SIDES
            .iter()
            .map(|side| self.translate(fixture, config, &work, side))
            .collect();
        let pick = |index: usize, side: Side| match side {
            Side::Native => Ok(native[index].clone()),
            Side::Slate => translated[index].clone(),
        };
        let failures: Vec<String> = LEGS
            .iter()
            .filter_map(|&(leg, caller, callee)| {
                let result = pick(0, caller).and_then(|caller| {
                    let callee = pick(1, callee)?;
                    let binary = work.join(leg);
                    self.link(&[&driver_object, &caller, &callee], &binary)?;
                    let run = self.run(&binary, &work)?;
                    support::compare_runs(&oracle, &run, false)
                });
                result.err().map(|error| format!("{leg}: {error}"))
            })
            .collect();
        if unsupported {
            if failures.is_empty() {
                return Err(format!(
                    "every leg now matches C. Promote it with:\n  git mv crates/slate/tests/fixtures.bidirectional.unsupported/{name} crates/slate/tests/fixtures.bidirectional/{name}"
                ));
            }
            eprintln!(
                "[{}/{name}] unsupported:\n{}",
                self.name,
                failures.join("\n")
            );
            return Ok(());
        }
        if failures.is_empty() {
            Ok(())
        } else {
            Err(failures.join("\n"))
        }
    }
}

fn run_platform(platform: &Platform) {
    let supported_root = fixtures_root();
    let unsupported_root = supported_root.with_extension("bidirectional.unsupported");
    let mut failures = Vec::new();
    for (root, unsupported) in [(supported_root, false), (unsupported_root, true)] {
        let fixtures = fixtures(platform, &root, unsupported);
        failures.extend(
            support::parallel_map(&fixtures, |(name, path, config)| {
                platform
                    .check(path, name, config, unsupported)
                    .err()
                    .map(|error| format!("[{}/{name}] {error}", platform.name))
            })
            .into_iter()
            .flatten(),
        );
    }
    assert!(failures.is_empty(), "{}", failures.join("\n\n"));
}

fn missing_tools(tools: &[&str]) -> Option<String> {
    tools
        .iter()
        .find(|tool| Command::new(tool).arg("--version").output().is_err())
        .map(|tool| tool.to_string())
}

#[test]
fn bidirectional_linux() {
    run_platform(&Platform::linux());
}

#[test]
fn bidirectional_linux_aarch64() {
    if !support::rust_target_installed(AARCH64_TRIPLE)
        || !Path::new("/usr/aarch64-linux-gnu").is_dir()
    {
        eprintln!(
            "bidirectional: skipping linux-aarch64, missing rust target or /usr/aarch64-linux-gnu"
        );
        return;
    }
    if let Some(tool) = missing_tools(&["qemu-aarch64-static"]) {
        eprintln!("bidirectional: skipping linux-aarch64, missing {tool}");
        return;
    }
    run_platform(&Platform::cross(
        "linux-aarch64",
        support::CrossTarget::aarch64_linux(),
        false,
    ));
}

#[test]
fn bidirectional_linux_i686() {
    if !support::rust_target_installed(I686_TRIPLE) {
        eprintln!("bidirectional: skipping linux-i686, missing rust target {I686_TRIPLE}");
        return;
    }
    run_platform(&Platform::cross(
        "linux-i686",
        support::CrossTarget::i686_linux(),
        true,
    ));
}

#[test]
fn bidirectional_linux_armv7() {
    if !support::rust_target_installed(ARMV7_TRIPLE) {
        eprintln!("bidirectional: skipping linux-armv7, missing rust target {ARMV7_TRIPLE}");
        return;
    }
    if let Some(tool) = missing_tools(&["qemu-arm-static", "arm-linux-gnueabihf-gcc"]) {
        eprintln!("bidirectional: skipping linux-armv7, missing {tool}");
        return;
    }
    run_platform(&Platform::cross(
        "linux-armv7",
        support::CrossTarget::armv7_linux(),
        true,
    ));
}
