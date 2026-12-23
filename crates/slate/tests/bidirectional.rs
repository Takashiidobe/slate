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
const MSVC_RUST_LIBS: [&str; 7] = [
    "legacy_stdio_definitions.lib",
    "kernel32.lib",
    "ntdll.lib",
    "userenv.lib",
    "ws2_32.lib",
    "dbghelp.lib",
    "synchronization.lib",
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
            Some(platforms) => platforms.iter().any(|name| name == platform.name),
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

enum Compiler {
    Clang,
    Gcc,
    Msvc { root: PathBuf, arch: &'static str },
}

struct Platform {
    name: &'static str,
    triple: &'static str,
    cross: Option<support::CrossTarget>,
    compiler: Compiler,
    opt_in: bool,
}

impl Platform {
    fn linux(name: &'static str, compiler: Compiler) -> Self {
        Self {
            name,
            triple: env!("SLATE_BUILD_TARGET"),
            cross: None,
            compiler,
            opt_in: false,
        }
    }

    fn cross(
        name: &'static str,
        cross: support::CrossTarget,
        compiler: Compiler,
        opt_in: bool,
    ) -> Self {
        Self {
            name,
            triple: cross.rust_triple,
            cross: Some(cross),
            compiler,
            opt_in,
        }
    }

    fn windows(name: &'static str, arch: &'static str, opt_in: bool) -> Option<Self> {
        let cross = support::CrossTarget::windows_msvc(arch)?;
        let root = support::msvc_wine_root()?;
        let arch = match arch {
            "x86_64" => "x64",
            _ => "x86",
        };
        Some(Self::cross(
            name,
            cross,
            Compiler::Msvc { root, arch },
            opt_in,
        ))
    }

    fn is_msvc(&self) -> bool {
        matches!(self.compiler, Compiler::Msvc { .. })
    }

    fn linker_cc(&self) -> (String, Vec<String>) {
        match &self.cross {
            Some(cross) => (cross.cc.clone(), cross.cc_extra_args.clone()),
            None => (support::cc(), Vec::new()),
        }
    }

    fn native_cc(&self) -> Result<(String, Vec<String>), String> {
        match (&self.compiler, &self.cross) {
            (Compiler::Gcc, Some(cross)) => cross.gcc(),
            (Compiler::Gcc, None) => Ok(("gcc".into(), Vec::new())),
            (Compiler::Msvc { arch, .. }, _) => Ok(("cl.exe".into(), vec![arch.to_string()])),
            (Compiler::Clang, _) => Ok(self.linker_cc()),
        }
    }

    fn cl(&self, dir: &Path) -> Command {
        let Compiler::Msvc { root, arch } = &self.compiler else {
            unreachable!("cl.exe on a non-msvc platform")
        };
        let mut command = Command::new(manifest_dir().join("../slate-parser/tools/cl.exe"));
        command
            .current_dir(dir)
            .env("MSVC_WINE_ROOT", root)
            .env("MSVC_ARCH", arch)
            .env("WINEDEBUG", "-all")
            .args(["/nologo", "/MD"]);
        command
    }

    fn file_name(&self, stem: &str, kind: &str) -> String {
        match (self.is_msvc(), kind) {
            (true, "object") => format!("{stem}.obj"),
            (true, _) => format!("{stem}.exe"),
            (false, "object") => format!("{stem}.o"),
            (false, _) => stem.to_string(),
        }
    }

    fn translate_args(&self) -> Vec<String> {
        let mut args = match self.compiler {
            Compiler::Clang => vec!["clang".to_string(), "-std=c23".to_string()],
            Compiler::Gcc => vec!["gcc".to_string(), "-std=c23".to_string()],
            Compiler::Msvc { .. } => vec!["cl.exe".to_string(), "/std:c17".to_string()],
        };
        if self.cross.is_some() {
            args.push(format!("--target={}", self.triple));
        }
        args
    }

    fn include(&self, dir: &Path) -> String {
        let flag = if self.is_msvc() { "/I" } else { "-I" };
        format!("{flag}{}", dir.display())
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
        let (cc, cc_args) = self.native_cc()?;
        let key = serde_json::to_string(&(2, self.triple, &cc, &cc_args, source, &config.args))
            .map_err(|e| format!("encode bidirectional C cache key: {e}"))?;
        let inputs: Vec<&Path> = inputs.iter().map(PathBuf::as_path).collect();
        let what = format!("{} build of {}", self.name, out.display());
        support::compile_c_cached(&inputs, out, &key, &what, |temporary| {
            if self.is_msvc() {
                let dir = temporary.parent().ok_or("object has no directory")?;
                let built = format!("{}.obj", temporary.file_name().unwrap().to_string_lossy());
                let output = self
                    .cl(dir)
                    .args(["/std:c17", "/c"])
                    .args(&config.args)
                    .arg(self.include(fixture))
                    .arg(format!("/Fo:{built}"))
                    .arg(source)
                    .output()
                    .map_err(|e| format!("spawn cl.exe: {e}"))?;
                if output.status.success() {
                    std::fs::rename(dir.join(&built), temporary)
                        .map_err(|e| format!("rename {built}: {e}"))?;
                }
                return Ok(output);
            }
            Command::new(&cc)
                .args(&cc_args)
                .args(["-O0", "-std=c23", "-c"])
                .args(&config.args)
                .arg(self.include(fixture))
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
        let key_path = work.join(format!("{side}.translate-key"));
        let mut arguments = self.translate_args();
        arguments.extend(config.args.iter().cloned());
        arguments.extend(config.translate_args.iter().cloned());
        arguments.push(self.include(fixture));
        arguments.push(source.display().to_string());
        let key =
            support::project_translation_key(fixture, &format!("staticlib:{side}"), &arguments);
        if crate_dir.join("Cargo.toml").is_file()
            && crate_dir.join("src/lib.rs").is_file()
            && key
                .as_ref()
                .is_some_and(|key| std::fs::read_to_string(&key_path).is_ok_and(|old| old == *key))
        {
            return support::build_project_staticlib_for_target(&crate_dir, self.cross.as_ref());
        }
        let _ = std::fs::remove_file(&key_path);
        let previous = support::fresh_tree::set_aside(&crate_dir);
        std::fs::create_dir_all(&crate_dir).map_err(|e| e.to_string())?;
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
        if crate_dir.join("Cargo.toml").is_file()
            && crate_dir.join("src/lib.rs").is_file()
            && let Some(key) = key
        {
            let _ = std::fs::write(&key_path, key);
        }
        support::build_project_staticlib_for_target(&crate_dir, self.cross.as_ref())
    }

    fn link(&self, inputs: &[&Path], out: &Path) -> Result<(), String> {
        let what = format!("{} link of {}", self.name, out.display());
        if self.is_msvc() {
            let key =
                serde_json::to_string(&(1u32, self.triple, "cl.exe", &MSVC_RUST_LIBS, inputs))
                    .map_err(|e| format!("encode bidirectional link cache key: {e}"))?;
            support::compile_c_cached(inputs, out, &key, &what, |temporary| {
                let dir = temporary.parent().ok_or("executable has no directory")?;
                let built = format!("{}.exe", temporary.file_name().unwrap().to_string_lossy());
                let output = self
                    .cl(dir)
                    .arg(format!("/Fe:{built}"))
                    .args(inputs)
                    .arg("/link")
                    .args(MSVC_RUST_LIBS)
                    .output()
                    .map_err(|e| format!("spawn cl.exe: {e}"))?;
                if output.status.success() {
                    std::fs::rename(dir.join(&built), temporary)
                        .map_err(|e| format!("rename {built}: {e}"))?;
                }
                Ok(output)
            })
        } else {
            let (cc, cc_args) = self.linker_cc();
            let link_args: Vec<&str> = self
                .cross
                .iter()
                .flat_map(|cross| cross.cc_link_args.iter().map(String::as_str))
                .chain(["-lm", "-lpthread", "-ldl"])
                .chain((!self.triple.ends_with("-apple-darwin")).then_some("-latomic"))
                .collect();
            let key =
                serde_json::to_string(&(1u32, self.triple, &cc, &cc_args, &link_args, inputs))
                    .map_err(|e| format!("encode bidirectional link cache key: {e}"))?;
            support::compile_c_cached(inputs, out, &key, &what, |temporary| {
                Command::new(&cc)
                    .args(&cc_args)
                    .arg("-o")
                    .arg(temporary)
                    .args(inputs)
                    .args(&link_args)
                    .output()
                    .map_err(|e| format!("spawn {cc}: {e}"))
            })
        }
    }

    fn run(&self, binary: &Path, work: &Path) -> Result<support::Run, String> {
        let mut config = support::RunConfig {
            timeout_seconds: Some(120),
            ..Default::default()
        };
        if self.is_msvc() {
            config.env.insert("WINEDEBUG".into(), "-all".into());
        }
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
        let work = support::paths::target_dir()
            .join("difftest-generated")
            .join(bucket)
            .join(self.name)
            .join(name);
        std::fs::create_dir_all(&work).map_err(|e| e.to_string())?;
        let driver_object = work.join(self.file_name("driver", "object"));
        self.compile_object(fixture, config, &driver(), &driver_object)?;
        let mut native = Vec::new();
        for side in SIDES {
            let object = work.join(self.file_name(side, "object"));
            self.compile_object(fixture, config, &fixture.join(format!("{side}.c")), &object)?;
            native.push(object);
        }
        let oracle_binary = work.join(self.file_name("native", "executable"));
        self.link(&[&driver_object, &native[0], &native[1]], &oracle_binary)?;
        let oracle = self.run(&oracle_binary, &work)?;
        if oracle.exit() != Some(0) || oracle.stdout().is_empty() {
            return Err(format!(
                "native caller and callee are not a usable oracle (exit {:?}):\n{}",
                oracle.exit(),
                String::from_utf8_lossy(oracle.stdout())
            ));
        }
        let translated: Vec<Result<PathBuf, String>> =
            support::parallel_map(&SIDES, |side| self.translate(fixture, config, &work, side));
        let pick = |index: usize, side: Side| match side {
            Side::Native => Ok(native[index].clone()),
            Side::Slate => translated[index].clone(),
        };
        let failures: Vec<String> = LEGS
            .iter()
            .filter_map(|&(leg, caller, callee)| {
                let result = pick(0, caller).and_then(|caller| {
                    let callee = pick(1, callee)?;
                    let binary = work.join(self.file_name(leg, "executable"));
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
    let mut all_fixtures = Vec::new();
    for (root, unsupported) in [(supported_root, false), (unsupported_root, true)] {
        for (name, path, config) in fixtures(platform, &root, unsupported) {
            all_fixtures.push((name, path, config, unsupported));
        }
    }
    let failures: Vec<String> =
        support::parallel_map(&all_fixtures, |(name, path, config, unsupported)| {
            platform
                .check(path, name, config, *unsupported)
                .err()
                .map(|error| format!("[{}/{name}] {error}", platform.name))
        })
        .into_iter()
        .flatten()
        .collect();
    assert!(failures.is_empty(), "{}", failures.join("\n\n"));
}

fn missing_tools(tools: &[&str]) -> Option<String> {
    tools
        .iter()
        .find(|tool| Command::new(tool).arg("--version").output().is_err())
        .map(|tool| tool.to_string())
}

fn aarch64_platform(name: &'static str, compiler: Compiler) -> Option<Platform> {
    if !support::rust_target_installed(AARCH64_TRIPLE)
        || !Path::new("/usr/aarch64-linux-gnu").is_dir()
    {
        eprintln!("bidirectional: skipping {name}, missing rust target or /usr/aarch64-linux-gnu");
        return None;
    }
    if let Some(tool) = missing_tools(&["qemu-aarch64-static", "aarch64-linux-gnu-gcc"]) {
        eprintln!("bidirectional: skipping {name}, missing {tool}");
        return None;
    }
    Some(Platform::cross(
        name,
        support::CrossTarget::aarch64_linux(),
        compiler,
        false,
    ))
}

fn run_windows(name: &'static str, arch: &'static str, opt_in: bool) {
    match Platform::windows(name, arch, opt_in) {
        Some(platform) => run_platform(&platform),
        None => eprintln!("bidirectional: skipping {name}, msvc-wine toolchain unavailable"),
    }
}

#[test]
fn bidirectional_linux() {
    run_platform(&Platform::linux("linux", Compiler::Clang));
}

#[test]
fn bidirectional_linux_gcc() {
    if let Some(tool) = missing_tools(&["gcc"]) {
        eprintln!("bidirectional: skipping linux-gcc, missing {tool}");
        return;
    }
    run_platform(&Platform::linux("linux-gcc", Compiler::Gcc));
}

#[test]
fn bidirectional_linux_aarch64() {
    if let Some(platform) = aarch64_platform("linux-aarch64", Compiler::Clang) {
        run_platform(&platform);
    }
}

#[test]
fn bidirectional_linux_aarch64_gcc() {
    if let Some(platform) = aarch64_platform("linux-aarch64-gcc", Compiler::Gcc) {
        run_platform(&platform);
    }
}

fn run_i686(name: &'static str, compiler: Compiler) {
    if !support::rust_target_installed(I686_TRIPLE) {
        eprintln!("bidirectional: skipping {name}, missing rust target {I686_TRIPLE}");
        return;
    }
    let mut cross = support::CrossTarget::i686_linux();
    let cc = match compiler {
        Compiler::Gcc => "gcc",
        Compiler::Clang | Compiler::Msvc { .. } => "clang",
    };
    // the long double shims call native code, and -mregparm differs between compilers
    cross
        .cargo_env
        .push(("CC_i686_unknown_linux_gnu".into(), cc.into()));
    run_platform(&Platform::cross(name, cross, compiler, true));
}

#[test]
fn bidirectional_linux_i686() {
    run_i686("linux-i686", Compiler::Clang);
}

#[test]
fn bidirectional_linux_i686_gcc() {
    if let Some(tool) = missing_tools(&["gcc"]) {
        eprintln!("bidirectional: skipping linux-i686-gcc, missing {tool}");
        return;
    }
    run_i686("linux-i686-gcc", Compiler::Gcc);
}

fn run_armv7(name: &'static str, compiler: Compiler) {
    if !support::rust_target_installed(ARMV7_TRIPLE) {
        eprintln!("bidirectional: skipping linux-armv7, missing rust target {ARMV7_TRIPLE}");
        return;
    }
    if let Some(tool) = missing_tools(&["qemu-arm-static", "arm-linux-gnueabihf-gcc"]) {
        eprintln!("bidirectional: skipping linux-armv7, missing {tool}");
        return;
    }
    run_platform(&Platform::cross(
        name,
        support::CrossTarget::armv7_linux(),
        compiler,
        true,
    ));
}

#[test]
fn bidirectional_linux_armv7() {
    run_armv7("linux-armv7", Compiler::Clang);
}

#[test]
fn bidirectional_linux_armv7_gcc() {
    run_armv7("linux-armv7-gcc", Compiler::Gcc);
}

fn run_darwin(name: &'static str, triple: &'static str) {
    let cross = support::CrossTarget::for_triple(triple).unwrap();
    // concurrent first launches race to initialize the Darling prefix.
    let warm = Command::new("darling")
        .args(["shell", "/usr/bin/true"])
        .status();
    assert!(warm.is_ok_and(|status| status.success()), "start Darling");
    run_platform(&Platform::cross(name, cross, Compiler::Clang, true));
}

#[test]
fn bidirectional_darwin() {
    run_darwin("darwin", "x86_64-apple-darwin");
}

#[test]
fn bidirectional_darwin_aarch64() {
    run_darwin("darwin-aarch64", "aarch64-apple-darwin");
}

#[test]
fn bidirectional_windows() {
    run_windows("windows", "x86_64", false);
}

#[test]
fn bidirectional_windows_i686() {
    run_windows("windows-i686", "i686", true);
}
