#![expect(
    dead_code,
    reason = "shared helpers are used by different integration test binaries"
)]

pub mod cargo_toml;
mod darling;
pub mod filecheck;
pub mod fresh_tree;
pub mod manifest;
pub mod paths;

use std::collections::{BTreeMap, BTreeSet};
use std::io::Write;
use std::path::{Path, PathBuf};
use std::process::{Command, Stdio};
use std::sync::atomic::{AtomicUsize, Ordering};
use std::sync::mpsc;
use std::thread;

const KEEP_LIBGCC_S: &str = "-Wl,--push-state,--no-as-needed,-lgcc_s,--pop-state";

pub struct Run {
    stdout: Vec<u8>,
    stderr: Vec<u8>,
    exit: Option<i32>,
    signal: Option<i32>,
}

impl Run {
    pub fn stdout(&self) -> &[u8] {
        &self.stdout
    }

    pub fn exit(&self) -> Option<i32> {
        self.exit
    }
}

pub struct CrossTarget {
    pub rust_triple: &'static str,
    pub cc: String,
    pub cc_extra_args: Vec<String>,
    pub cc_link_args: Vec<String>,
    pub cargo_linker_env: String,
    pub linker: String,
    pub cargo_env: Vec<(String, String)>,
    pub qemu: Option<String>,
    pub qemu_args: Vec<String>,
    darling: Option<darling::Darling>,
    pub build_only: bool,
}

impl CrossTarget {
    pub fn i686_linux() -> Self {
        let (cc, cc_extra_args, linker, cargo_env) =
            if let Ok(clang) = std::env::var("SLATE_I686_CLANG") {
                (clang, Vec::new(), "i686-linux-gnu-gcc", Vec::new())
            } else {
                (
                    "clang".into(),
                    vec!["--target=i686-linux-gnu".into(), "-m32".into()],
                    "clang",
                    vec![(
                        "CARGO_TARGET_I686_UNKNOWN_LINUX_GNU_RUSTFLAGS".into(),
                        "-C link-arg=--target=i686-linux-gnu".into(),
                    )],
                )
            };
        let mut cc_link_args = vec![
            "-lgcc".into(),
            rust_compiler_builtins("i686-unknown-linux-gnu")
                .display()
                .to_string(),
            "-Wl,--defsym=rust_eh_personality=0".into(),
        ];
        if linker == "i686-linux-gnu-gcc" {
            cc_link_args.push(KEEP_LIBGCC_S.into());
        }
        Self {
            rust_triple: "i686-unknown-linux-gnu",
            cc,
            cc_extra_args,
            cc_link_args,
            cargo_linker_env: "CARGO_TARGET_I686_UNKNOWN_LINUX_GNU_LINKER".into(),
            linker: if linker == "clang" {
                linker.into()
            } else {
                linux_cross_linker(linker)
            },
            cargo_env,
            qemu: None,
            qemu_args: Vec::new(),
            darling: None,
            build_only: false,
        }
    }

    pub fn aarch64_linux() -> Self {
        Self::arm_linux(
            "aarch64-unknown-linux-gnu",
            "aarch64-linux-gnu-gcc",
            "qemu-aarch64-static",
            "SLATE_AARCH64_CLANG",
            "--target=aarch64-linux-gnu",
            Vec::new(),
        )
    }

    pub fn armv7_linux() -> Self {
        Self::arm_linux(
            "armv7-unknown-linux-gnueabihf",
            "arm-linux-gnueabihf-gcc",
            "qemu-arm-static",
            "SLATE_ARMV7_CLANG",
            "--target=arm-none-linux-gnueabihf",
            vec!["-march=armv7-a".into(), "-funwind-tables".into()],
        )
    }

    fn arm_linux(
        rust_triple: &'static str,
        gcc: &str,
        qemu: &str,
        clang_env: &str,
        clang_target: &str,
        mut cc_extra_args: Vec<String>,
    ) -> Self {
        let (cc, cc_link_args, qemu_args) = if let Ok(clang) = std::env::var(clang_env) {
            if rust_triple == "armv7-unknown-linux-gnueabihf" {
                cc_extra_args.push("-mfpu=neon".into());
            }
            (clang, vec![KEEP_LIBGCC_S.into()], Vec::new())
        } else {
            let sysroot = gcc_sysroot(gcc);
            let toolchain = gcc_toolchain(gcc);
            cc_extra_args.insert(0, clang_target.into());
            cc_extra_args.extend([
                format!("--sysroot={}", sysroot.display()),
                format!("--gcc-toolchain={}", toolchain.display()),
            ]);
            (
                "clang".into(),
                Vec::new(),
                vec!["-L".into(), sysroot.display().to_string()],
            )
        };
        let cargo_triple = rust_triple.replace('-', "_").to_ascii_uppercase();
        Self {
            rust_triple,
            cc,
            cc_extra_args,
            cc_link_args,
            cargo_linker_env: format!("CARGO_TARGET_{cargo_triple}_LINKER"),
            linker: linux_cross_linker(gcc),
            cargo_env: Vec::new(),
            qemu: Some(qemu.into()),
            qemu_args,
            darling: None,
            build_only: false,
        }
    }

    pub fn fixture_arch(triple: &str) -> &str {
        match triple.split('-').next().unwrap_or(triple) {
            "armv7" => "arm",
            arch => arch,
        }
    }

    pub fn gcc(&self) -> Result<(String, Vec<String>), String> {
        match self.rust_triple {
            "i686-unknown-linux-gnu" if self.cc != "clang" => {
                Ok((self.linker.clone(), vec!["-march=pentium4".into()]))
            }
            "i686-unknown-linux-gnu" => Ok(("gcc".into(), vec!["-m32".into()])),
            "aarch64-unknown-linux-gnu" => Ok((self.linker.clone(), Vec::new())),
            "armv7-unknown-linux-gnueabihf" if self.qemu_args.is_empty() => Ok((
                self.linker.clone(),
                vec![
                    "-march=armv7-a+simd".into(),
                    "-mfpu=auto".into(),
                    "-fno-pie".into(),
                    "-no-pie".into(),
                ],
            )),
            "armv7-unknown-linux-gnueabihf" => Ok((self.linker.clone(), Vec::new())),
            triple => Err(format!("no gcc oracle configured for {triple}")),
        }
    }

    fn darwin(rust_triple: &'static str) -> Self {
        let runner = darling::Darling::detect(rust_triple).unwrap_or_else(|| {
            panic!(
                "missing Darling, macOS SDK or emulator for {rust_triple}, see docs/src/setup.md"
            )
        });
        let env_triple = rust_triple.replace('-', "_");
        let cargo_target = env_triple.to_ascii_uppercase();
        let sdk = runner.sdk.display().to_string();
        let mut cc_extra_args: Vec<_> = runner.link_args.iter().map(|s| s.to_string()).collect();
        // match Slate's unversioned Darwin triple even when clang infers the SDK version.
        cc_extra_args.extend([
            "-mmacosx-version-min=10.4".into(),
            "-isysroot".into(),
            sdk.clone(),
        ]);
        let flags = runner
            .link_args
            .iter()
            .map(|arg| format!("-Clink-arg={arg}"))
            .collect::<Vec<_>>()
            .join(" ");
        Self {
            rust_triple,
            cc: runner.clang.clone(),
            cc_extra_args,
            cc_link_args: vec!["-Wl,-dead_strip".into()],
            cargo_linker_env: format!("CARGO_TARGET_{cargo_target}_LINKER"),
            linker: runner.clang.clone(),
            cargo_env: vec![
                ("SDKROOT".into(), sdk),
                (format!("CC_{env_triple}"), runner.clang.clone()),
                (format!("AR_{env_triple}"), "llvm-ar".into()),
                (format!("CARGO_TARGET_{cargo_target}_RUSTFLAGS"), flags),
            ],
            qemu: None,
            qemu_args: Vec::new(),
            darling: Some(runner),
            build_only: false,
        }
    }

    pub fn for_triple(triple: &str) -> Option<Self> {
        match triple {
            _ if triple == env!("SLATE_BUILD_TARGET") => None,
            "i686-unknown-linux-gnu" => Some(Self::i686_linux()),
            "aarch64-unknown-linux-gnu" => Some(Self::aarch64_linux()),
            "armv7-unknown-linux-gnueabihf" => Some(Self::armv7_linux()),
            "x86_64-apple-darwin" => Some(Self::darwin("x86_64-apple-darwin")),
            "aarch64-apple-darwin" => Some(Self::darwin("aarch64-apple-darwin")),
            _ => panic!("no cross toolchain configured for test target {triple}"),
        }
    }
}

impl CrossTarget {
    pub fn windows_msvc_with_root(root: &Path, arch: &str) -> Self {
        let msvc_arch = msvc_arch_name(arch);
        let rust_triple = match arch {
            "x86_64" => "x86_64-pc-windows-msvc",
            "i686" => "i686-pc-windows-msvc",
            "aarch64" => "aarch64-pc-windows-msvc",
            _ => panic!("no msvc target for {arch}"),
        };
        let newest = |dir: PathBuf| {
            let mut versions: Vec<PathBuf> = std::fs::read_dir(&dir)
                .unwrap_or_else(|e| panic!("read {}: {e}", dir.display()))
                .filter_map(|entry| entry.ok().map(|entry| entry.path()))
                .collect();
            versions.sort();
            versions
                .pop()
                .unwrap_or_else(|| panic!("no version directory in {}", dir.display()))
        };
        let tools = newest(root.join("vc/tools/msvc"));
        let kits_lib = newest(root.join("kits/10/lib"));
        let kits_include = newest(root.join("kits/10/include"));
        let join = |dirs: &[PathBuf]| {
            dirs.iter()
                .map(|dir| dir.display().to_string())
                .collect::<Vec<_>>()
                .join(";")
        };
        let lib = join(&[
            tools.join("lib").join(msvc_arch),
            kits_lib.join("um").join(msvc_arch),
            kits_lib.join("ucrt").join(msvc_arch),
        ]);
        let include = join(&[
            tools.join("include"),
            kits_include.join("ucrt"),
            kits_include.join("um"),
            kits_include.join("shared"),
        ]);
        let env_triple = rust_triple.replace('-', "_");
        Self {
            rust_triple,
            cc: "cl.exe".into(),
            cc_extra_args: Vec::new(),
            cc_link_args: Vec::new(),
            cargo_linker_env: format!("CARGO_TARGET_{}_LINKER", env_triple.to_uppercase()),
            linker: "lld-link".into(),
            cargo_env: vec![
                ("LIB".into(), lib),
                ("INCLUDE".into(), include),
                (format!("CC_{env_triple}"), "clang-cl".into()),
                (format!("AR_{env_triple}"), "llvm-lib".into()),
            ],
            qemu: Some("wine".into()),
            qemu_args: Vec::new(),
            darling: None,
            build_only: arch == "aarch64",
        }
    }

    pub fn has_msvc_target(arch: &str) -> bool {
        matches!(arch, "x86_64" | "i686" | "aarch64")
    }

    pub fn windows_msvc(arch: &str) -> Option<Self> {
        static AVAILABLE: std::sync::Mutex<BTreeMap<String, bool>> =
            std::sync::Mutex::new(BTreeMap::new());
        if !Self::has_msvc_target(arch) {
            return None;
        }
        let root = msvc_wine_root()?;
        let candidate = Self::windows_msvc_with_root(&root, arch);
        let mut available = AVAILABLE.lock().unwrap();
        let ok = *available.entry(arch.to_string()).or_insert_with(|| {
            let msvc_arch = msvc_arch_name(arch);
            let tool = |name: &str| Command::new(name).arg("--version").output().is_ok();
            let missing: Vec<_> = [
                (
                    "msvc-wine cl.exe",
                    root.join("bin").join(msvc_arch).join("cl.exe").is_file(),
                ),
                ("lld-link", tool("lld-link")),
                ("clang-cl", tool("clang-cl")),
                ("llvm-lib", tool("llvm-lib")),
                (
                    "rustup target",
                    rust_target_installed(candidate.rust_triple),
                ),
            ]
            .into_iter()
            .filter_map(|(name, present)| (!present).then_some(name))
            .collect();
            if !missing.is_empty() {
                eprintln!(
                    "note: msvc fixtures translate for the linux target instead of {}; missing {}",
                    candidate.rust_triple,
                    missing.join(", ")
                );
            }
            missing.is_empty()
        });
        ok.then_some(candidate)
    }
}

fn linux_cross_linker(gcc: &str) -> String {
    std::env::var("SLATE_NIX_CROSS_BIN").map_or_else(
        |_| gcc.into(),
        |bin| Path::new(&bin).join(gcc).display().to_string(),
    )
}

fn gcc_query(gcc: &str, flag: &str) -> PathBuf {
    let output = Command::new(gcc)
        .arg(flag)
        .output()
        .unwrap_or_else(|e| panic!("spawn {gcc} {flag}: {e}"));
    let raw = String::from_utf8(output.stdout).expect("utf-8 gcc query output");
    let trimmed = raw.trim();
    assert!(
        output.status.success() && !trimmed.is_empty(),
        "{gcc} {flag} failed or returned empty output"
    );
    Path::new(trimmed)
        .canonicalize()
        .unwrap_or_else(|e| panic!("canonicalize {gcc} {flag} path {trimmed}: {e}"))
}

fn gcc_sysroot(gcc: &str) -> PathBuf {
    gcc_query(gcc, "-print-sysroot")
}

fn gcc_toolchain(gcc: &str) -> PathBuf {
    let libgcc = gcc_query(gcc, "-print-libgcc-file-name");
    // <prefix>/lib/gcc/<triple>/<version>/libgcc.a -> <prefix>
    libgcc
        .ancestors()
        .nth(5)
        .unwrap_or_else(|| panic!("unexpected libgcc path from {gcc}: {}", libgcc.display()))
        .to_path_buf()
}

fn msvc_arch_name(arch: &str) -> &'static str {
    match arch {
        "x86_64" => "x64",
        "aarch64" => "arm64",
        _ => "x86",
    }
}

pub fn rust_target_installed(triple: &str) -> bool {
    Command::new("rustc")
        .args(["--print", "target-libdir", "--target", triple])
        .output()
        .ok()
        .and_then(|output| String::from_utf8(output.stdout).ok())
        .is_some_and(|dir| Path::new(dir.trim()).is_dir())
}

pub const DEFAULT_TEST_TARGET: &str = "x86_64-unknown-linux-gnu";

pub fn test_targets() -> Vec<String> {
    std::env::var("SLATE_TEST_TARGETS")
        .ok()
        .filter(|targets| !targets.trim().is_empty())
        .map_or_else(
            || vec![DEFAULT_TEST_TARGET.to_string()],
            |targets| {
                targets
                    .split(',')
                    .map(|target| target.trim().to_string())
                    .collect()
            },
        )
}

pub fn cc() -> String {
    std::env::var("SLATE_HOST_CLANG").unwrap_or_else(|_| "clang".into())
}

fn cargo() -> String {
    std::env::var("SLATE_CARGO").unwrap_or_else(|_| "cargo".into())
}

fn support_crate_path(name: &str, project: &Path) -> Result<PathBuf, String> {
    let source = Path::new(env!("CARGO_MANIFEST_DIR"))
        .join("vendor")
        .join(name);
    let template = source.join("Cargo.toml.template");
    let text = std::fs::read_to_string(&template)
        .map_err(|e| format!("read {}: {e}", template.display()))?;
    let mut manifest = text
        .parse::<toml::Table>()
        .map_err(|e| format!("parse {}: {e}", template.display()))?;
    let lib = manifest
        .entry("lib")
        .or_insert_with(|| toml::Value::Table(toml::Table::new()))
        .as_table_mut()
        .ok_or_else(|| format!("invalid lib table in {}", template.display()))?;
    let lib_path = source.join("src/lib.rs");
    let lib_path =
        toml::Value::try_from(lib_path).map_err(|e| format!("encode {name} path: {e}"))?;
    lib.insert("path".into(), lib_path);
    let dest = project.join("vendor").join(name);
    let manifest = toml::to_string(&manifest).map_err(|e| format!("serialize {name}: {e}"))?;
    write_if_changed(dest.join("Cargo.toml"), manifest.as_bytes())
        .map_err(|e| format!("write {name} manifest: {e}"))?;
    let build_script = source.join("build.rs");
    if build_script.exists() {
        let contents = std::fs::read(&build_script)
            .map_err(|e| format!("read {}: {e}", build_script.display()))?;
        write_if_changed(dest.join("build.rs"), &contents)
            .map_err(|e| format!("write {name} build script: {e}"))?;
    }
    let c_dir = source.join("c");
    if c_dir.is_dir() {
        for entry in
            std::fs::read_dir(&c_dir).map_err(|e| format!("read {}: {e}", c_dir.display()))?
        {
            let path = entry.map_err(|e| format!("read {name} c dir: {e}"))?.path();
            let contents =
                std::fs::read(&path).map_err(|e| format!("read {}: {e}", path.display()))?;
            write_if_changed(dest.join("c").join(path.file_name().unwrap()), &contents)
                .map_err(|e| format!("write {name} c source: {e}"))?;
        }
    }
    Ok(dest)
}

fn generated_crate_manifest(
    name: &str,
    project: &Path,
    debug_assertions: bool,
) -> Result<String, String> {
    support_crate_path("num-traits", project)?;
    support_crate_path("libc", project)?;
    support_crate_path("mach2", project)?;
    support_crate_path("bitfields-impl", project)?;
    let mut manifest = cargo_toml::Manifest::new(name, "0.0.0", cargo_toml::Edition::E2024);
    manifest.workspace = Some(cargo_toml::Workspace {});
    for support in ["slate-support", "aligned", "bitint", "slate-blocks"] {
        manifest.dependencies.insert(
            support.to_string(),
            cargo_toml::Dependency::path(support_crate_path(support, project)?),
        );
    }
    manifest.dependencies.insert(
        "num-complex".to_string(),
        cargo_toml::Dependency::path(support_crate_path("num-complex", project)?)
            .without_default_features(),
    );
    manifest.dependencies.insert(
        "bitfields".to_string(),
        cargo_toml::Dependency::path(support_crate_path("bitfields", project)?),
    );
    manifest
        .build_dependencies
        .insert("cc".to_string(), cargo_toml::Dependency::version("1"));
    if debug_assertions {
        manifest
            .cargo_features
            .push(cargo_toml::CargoFeature::ProfileRustflags);
        manifest.profile_mut("dev").rustflags = vec!["-Zub-checks=no".to_string()];
    }
    let dev = manifest.profile_mut("dev");
    dev.debug = Some(false);
    dev.overflow_checks = Some(false);
    dev.debug_assertions = Some(debug_assertions);
    dev.panic = Some(cargo_toml::Panic::Unwind);
    dev.codegen_units = Some(256);
    cargo_toml::render_manifest(&manifest)
}

pub fn test_cache_root() -> PathBuf {
    std::env::var_os("SLATE_TEST_CACHE_ROOT")
        .map(PathBuf::from)
        .unwrap_or_else(|| paths::target_dir().join("fixture-cache"))
}

fn test_target_dir_for_project(project: &std::path::Path) -> std::path::PathBuf {
    let key: String = project
        .strip_prefix(paths::target_dir())
        .unwrap_or(project)
        .to_string_lossy()
        .chars()
        .map(|c| if c.is_ascii_alphanumeric() { c } else { '-' })
        .collect();
    let td = test_cache_root().join(key);
    if let Err(e) = std::fs::create_dir_all(&td) {
        eprintln!("could not create test target dir {}: {}", td.display(), e);
    }
    td
}

pub fn test_jobs() -> usize {
    std::env::var("SLATE_TEST_JOBS")
        .ok()
        .and_then(|value| value.parse().ok())
        .filter(|jobs| *jobs > 0)
        .unwrap_or_else(|| {
            thread::available_parallelism()
                .map(usize::from)
                .unwrap_or(1)
        })
}

pub fn parallel_map<T, R, F>(items: &[T], f: F) -> Vec<R>
where
    T: Sync,
    R: Send,
    F: Fn(&T) -> R + Sync,
{
    parallel_map_with_jobs(items, test_jobs(), f)
}

pub fn parallel_map_with_jobs<T, R, F>(items: &[T], jobs: usize, f: F) -> Vec<R>
where
    T: Sync,
    R: Send,
    F: Fn(&T) -> R + Sync,
{
    if items.is_empty() {
        return Vec::new();
    }
    let jobs = jobs.max(1).min(items.len());
    let next = AtomicUsize::new(0);
    let (tx, rx) = mpsc::channel();
    thread::scope(|scope| {
        for _ in 0..jobs {
            let tx = tx.clone();
            let next = &next;
            let f = &f;
            scope.spawn(move || {
                loop {
                    let index = next.fetch_add(1, Ordering::Relaxed);
                    if index >= items.len() {
                        break;
                    }
                    if tx.send((index, f(&items[index]))).is_err() {
                        break;
                    }
                }
            });
        }
    });
    drop(tx);
    let mut results: Vec<Option<R>> = (0..items.len()).map(|_| None).collect();
    for (index, result) in rx {
        results[index] = Some(result);
    }
    results
        .into_iter()
        .map(|result| result.expect("parallel worker did not produce a result"))
        .collect()
}

pub fn compile_c_with_args_for_target(
    src: &Path,
    out: &Path,
    extra_args: &[String],
    cc_override: Option<&str>,
    cross: Option<&CrossTarget>,
) -> Result<(), String> {
    let (cc_bin, cc_extra_args) = match (cross, cc_override) {
        (Some(cross), Some("gcc")) => cross.gcc()?,
        (Some(cross), _) => (cross.cc.clone(), cross.cc_extra_args.clone()),
        (None, Some(cc_bin)) => (cc_bin.to_string(), Vec::new()),
        (None, None) if std::env::var_os("SLATE_HOST_CLANG").is_some() => (
            cc(),
            vec![
                "-fno-pie".into(),
                "-no-pie".into(),
                "-fomit-frame-pointer".into(),
            ],
        ),
        (None, None) => (cc(), Vec::new()),
    };
    let cc_link_args = cross
        .map(|cross| cross.cc_link_args.clone())
        .unwrap_or_default();
    let cache_key =
        serde_json::to_string(&(1, src, &cc_bin, &cc_extra_args, extra_args, &cc_link_args))
            .map_err(|e| format!("encode C cache key: {e}"))?;
    let mut inputs = vec![src];
    inputs.extend(
        extra_args
            .iter()
            .map(Path::new)
            .filter(|argument| argument.is_file()),
    );
    let blocks = extra_args
        .iter()
        .any(|argument| argument == "-fblocks")
        .then(blocks_runtime_sources)
        .unwrap_or_default();
    inputs.extend(blocks.iter().map(PathBuf::as_path));
    compile_c_cached(&inputs, out, &cache_key, "C compile failed", |temporary| {
        let mut command = Command::new(&cc_bin);
        if !blocks.is_empty() {
            command.arg(format!("-I{}", blocks_runtime_dir().display()));
        }
        command
            .args(["-O0", "-std=c23"])
            .args(&cc_extra_args)
            .args(extra_args)
            .arg("-o")
            .arg(temporary)
            .arg(src)
            .args(&blocks)
            .arg("-lm");
        if !cross.is_some_and(|target| target.rust_triple.ends_with("-apple-darwin")) {
            command.arg("-latomic");
        }
        command
            .args(&cc_link_args)
            .output()
            .map_err(|e| format!("spawn {cc_bin}: {e}"))
    })
}

fn rust_compiler_builtins(triple: &str) -> PathBuf {
    let sysroot = Command::new("rustc")
        .args(["--print", "sysroot"])
        .output()
        .expect("rustc --print sysroot");
    let lib = Path::new(String::from_utf8_lossy(&sysroot.stdout).trim())
        .join("lib/rustlib")
        .join(triple)
        .join("lib");
    std::fs::read_dir(&lib)
        .unwrap_or_else(|e| panic!("read {}: {e}", lib.display()))
        .filter_map(|entry| entry.ok().map(|entry| entry.path()))
        .find(|path| {
            path.file_name()
                .and_then(|name| name.to_str())
                .is_some_and(|name| name.starts_with("libcompiler_builtins-"))
        })
        .unwrap_or_else(|| panic!("no libcompiler_builtins rlib in {}", lib.display()))
}

fn blocks_runtime_dir() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).join("vendor/slate-blocks/c")
}

fn blocks_runtime_sources() -> Vec<PathBuf> {
    ["runtime.c", "data.c"]
        .into_iter()
        .map(|name| blocks_runtime_dir().join(name))
        .collect()
}

pub fn msvc_wine_root() -> Option<PathBuf> {
    static ROOT: std::sync::OnceLock<Option<PathBuf>> = std::sync::OnceLock::new();
    ROOT.get_or_init(|| {
        let root = std::env::var_os("MSVC_WINE_ROOT")
            .map(PathBuf::from)
            .or_else(|| {
                std::env::var_os("HOME")
                    .map(|home| PathBuf::from(home).join(".local/share/msvc-wine/opt/msvc"))
            });
        let wine = Command::new("wine").arg("--version").output().is_ok();
        let root = root.filter(|root| wine && root.join("bin").is_dir());
        if root.is_none() {
            eprintln!("note: wine or msvc-wine missing; msvc fixtures only self-check");
        }
        root
    })
    .clone()
}

pub fn msvc_oracle_arch(cross: Option<&CrossTarget>) -> Option<&'static str> {
    let arch = match cross.map(|cross| cross.rust_triple) {
        None if cfg!(target_arch = "x86_64") => "x64",
        Some("x86_64-pc-windows-msvc") => "x64",
        Some("i686-unknown-linux-gnu" | "i686-pc-windows-msvc") => "x86",
        Some("aarch64-pc-windows-msvc") => "arm64",
        _ => return None,
    };
    msvc_wine_root()
        .filter(|root| root.join("bin").join(arch).join("cl.exe").is_file())
        .map(|_| arch)
}

pub fn compile_c_msvc(
    src: &Path,
    out: &Path,
    extra_args: &[String],
    arch: &str,
) -> Result<(), String> {
    let cache_key = serde_json::to_string(&(1, src, "cl.exe", arch, extra_args))
        .map_err(|e| format!("encode C cache key: {e}"))?;
    let dir = out.parent().ok_or("msvc output has no directory")?;
    compile_c_cached(
        &[src],
        out,
        &cache_key,
        "cl.exe compile failed",
        |temporary| {
            let stem = temporary
                .file_name()
                .unwrap()
                .to_string_lossy()
                .into_owned();
            let output = Command::new(
                Path::new(env!("CARGO_MANIFEST_DIR")).join("../slate-parser/tools/cl.exe"),
            )
            .current_dir(dir)
            .env("MSVC_ARCH", arch)
            .env("WINEDEBUG", "-all")
            .arg("/nologo")
            .args(extra_args)
            .arg(format!("/Fe:{stem}.exe"))
            .arg(format!("/Fo:{stem}.obj"))
            .arg(src)
            .args(["/link", "legacy_stdio_definitions.lib"])
            .output()
            .map_err(|e| format!("spawn cl.exe: {e}"))?;
            let _ = std::fs::remove_file(dir.join(format!("{stem}.obj")));
            if output.status.success() {
                std::fs::rename(dir.join(format!("{stem}.exe")), temporary)
                    .map_err(|e| format!("rename {stem}.exe: {e}"))?;
            }
            Ok(output)
        },
    )
}

fn c_cache_sidecar(binary: &Path, suffix: &str) -> PathBuf {
    let mut name = binary.file_name().unwrap_or_default().to_os_string();
    name.push(suffix);
    binary.with_file_name(name)
}

pub fn compile_c_multi_with_std_include_and_args(
    srcs: &[PathBuf],
    out: &Path,
    std: &str,
    include_dir: Option<&Path>,
    extra_args: &[String],
) -> Result<(), String> {
    let cache_key = serde_json::to_string(&(3, srcs, cc(), std, include_dir, extra_args))
        .map_err(|e| format!("encode multi-file C cache key: {e}"))?;
    let inputs: Vec<&Path> = srcs.iter().map(PathBuf::as_path).collect();
    let blocks = extra_args
        .iter()
        .any(|argument| argument == "-fblocks")
        .then(blocks_runtime_sources)
        .unwrap_or_default();
    let mut inputs = inputs;
    inputs.extend(blocks.iter().map(PathBuf::as_path));
    compile_c_cached(&inputs, out, &cache_key, "C compile failed", |temporary| {
        let mut command = Command::new(cc());
        if !blocks.is_empty() {
            command.arg(format!("-I{}", blocks_runtime_dir().display()));
        }
        command
            .args(["-O0", &format!("-std={std}"), "-fcommon", "-o"])
            .arg(temporary)
            .args(srcs)
            .args(&blocks)
            .args(include_dir.map(|dir| format!("-I{}", dir.display())))
            .args(extra_args)
            .arg("-lm")
            .output()
            .map_err(|e| format!("spawn {}: {e}", cc()))
    })
}

pub fn compile_c_cached(
    inputs: &[&Path],
    out: &Path,
    cache_key: &str,
    failure: &str,
    compile: impl FnOnce(&Path) -> Result<std::process::Output, String>,
) -> Result<(), String> {
    let stamp = c_cache_sidecar(out, ".slate-c-cache");
    let newest_input = inputs
        .iter()
        .map(|input| {
            std::fs::metadata(input)
                .and_then(|metadata| metadata.modified())
                .map_err(|e| format!("stat {}: {e}", input.display()))
        })
        .collect::<Result<Vec<_>, _>>()?
        .into_iter()
        .max()
        .unwrap_or(std::time::SystemTime::UNIX_EPOCH);
    let cache_is_fresh = out.is_file()
        && std::fs::read_to_string(&stamp).is_ok_and(|stored| stored == cache_key)
        && std::fs::metadata(out)
            .and_then(|metadata| metadata.modified())
            .is_ok_and(|output_mtime| output_mtime >= newest_input);
    if cache_is_fresh {
        return Ok(());
    }

    let _ = std::fs::remove_file(&stamp);
    let temporary = c_cache_sidecar(out, &format!(".slate-c-tmp-{}", std::process::id()));
    let _ = std::fs::remove_file(&temporary);
    let output = compile(&temporary)?;
    if !output.status.success() {
        let _ = std::fs::remove_file(&temporary);
        return Err(format!(
            "{failure}:\n{}",
            String::from_utf8_lossy(&output.stderr)
        ));
    }
    if out.exists() {
        std::fs::remove_file(out).map_err(|e| format!("remove {}: {e}", out.display()))?;
    }
    std::fs::rename(&temporary, out)
        .map_err(|e| format!("rename {} to {}: {e}", temporary.display(), out.display()))?;
    write_if_changed(&stamp, cache_key.as_bytes())
        .map_err(|e| format!("write {}: {e}", stamp.display()))?;
    Ok(())
}

pub fn translate_slate_project(
    dir: &Path,
    crate_dir: &Path,
    std: &str,
    extra_args: &[String],
) -> Result<(), String> {
    let database = project_database(dir, crate_dir, std, extra_args)?;
    link_vendored(crate_dir)?;
    let result = run_translate_project(dir, crate_dir, &database, &[]);
    if let Err(error) = &result {
        assert!(
            !error.contains("invalid slate-parser IR"),
            "{}: {error}",
            dir.display()
        );
    }
    result
}

fn project_database(
    dir: &Path,
    crate_dir: &Path,
    std: &str,
    extra_args: &[String],
) -> Result<PathBuf, String> {
    let mut synth_args = vec![
        "-I".to_string(),
        dir.display().to_string(),
        "-fcommon".into(),
    ];
    synth_args.extend(extra_args.iter().cloned());
    compile_commands_database(dir, crate_dir, std, &synth_args)
}

fn compile_commands_database(
    dir: &Path,
    work: &Path,
    std: &str,
    extra_args: &[String],
) -> Result<PathBuf, String> {
    let checked_in = dir.join("compile_commands.json");
    if checked_in.is_file() {
        return Ok(checked_in);
    }
    let mut sources: Vec<PathBuf> = std::fs::read_dir(dir)
        .map_err(|e| format!("read {}: {e}", dir.display()))?
        .filter_map(|e| e.ok().map(|e| e.path()))
        .filter(|p| p.extension().and_then(|e| e.to_str()) == Some("c"))
        .collect();
    sources.sort();
    let entries: Vec<serde_json::Value> = sources
        .iter()
        .map(|source| {
            let mut arguments = vec!["clang".to_string(), format!("-std={std}")];
            arguments.extend(extra_args.iter().cloned());
            arguments.push("-c".to_string());
            arguments.push(source.display().to_string());
            serde_json::json!({
                "directory": dir,
                "file": source,
                "arguments": arguments,
            })
        })
        .collect();
    std::fs::create_dir_all(work).map_err(|e| format!("create {}: {e}", work.display()))?;
    let database = work.join("compile_commands.json");
    std::fs::write(
        &database,
        serde_json::to_vec(&entries).map_err(|e| format!("encode compile commands: {e}"))?,
    )
    .map_err(|e| format!("write {}: {e}", database.display()))?;
    Ok(database)
}

fn run_translate_project(
    dir: &Path,
    crate_dir: &Path,
    database: &Path,
    flags: &[&str],
) -> Result<(), String> {
    let o = Command::new(env!("CARGO_BIN_EXE_slate"))
        .env("SLATE_SYSROOTS", slate_parser::sysroot::root())
        .arg("translate-project")
        .args(flags)
        .arg("--compile-commands")
        .arg(database)
        .arg(dir)
        .arg(crate_dir)
        .output()
        .map_err(|e| format!("spawn slate translate-project: {e}"))?;
    if !o.status.success() {
        return Err(format!(
            "translate-project failed:\n{}",
            String::from_utf8_lossy(&o.stderr)
        ));
    }
    Ok(())
}

pub struct Case {
    pub name: String,
    pub c_src: PathBuf,
    pub rs_src: PathBuf,
    pub config: RunConfig,
}

pub struct RustCase {
    pub name: String,
    pub rs_src: PathBuf,
}

pub struct BatchBuild {
    artifacts: BTreeMap<String, PathBuf>,
    errors: BTreeMap<String, String>,
    stderr: String,
}

impl BatchBuild {
    fn error_for(&self, name: &str) -> String {
        if let Some(error) = self.errors.get(name) {
            return error.clone();
        }
        if !self.stderr.trim().is_empty() {
            return self.stderr.clone();
        }
        format!("Cargo did not report a successful bin artifact for {name}")
    }

    pub fn single_executable(&self) -> Result<PathBuf, String> {
        match self.artifacts.values().collect::<Vec<_>>()[..] {
            [executable] => Ok(executable.clone()),
            _ => Err(format!("expected one executable, got {:?}", self.artifacts)),
        }
    }

    pub fn executable(&self, name: &str) -> Result<PathBuf, String> {
        let name = bin_name(name);
        self.artifacts
            .get(&name)
            .cloned()
            .ok_or_else(|| self.error_for(&name))
    }
}

#[derive(Clone, Hash)]
pub struct RunConfig {
    pub args: Vec<String>,
    pub stdin: Vec<u8>,
    pub env: BTreeMap<String, String>,
    pub timeout_seconds: Option<u64>,
    pub c_args: Vec<String>,
    pub cc: Option<String>,
    pub msvc: bool,
    pub extra_files: Vec<PathBuf>,
    pub extra_files_dir: PathBuf,
    pub filecheck_target: Option<String>,
    pub assert_failures: Vec<AssertFailure>,
    pub debug_assert_failures: Vec<AssertFailure>,
    pub stderr_differs: bool,
}

#[derive(Clone, Hash)]
pub struct AssertFailure {
    pub arg: String,
    pub panic_message: String,
}

impl Default for RunConfig {
    fn default() -> Self {
        RunConfig {
            args: Vec::new(),
            stdin: Vec::new(),
            env: BTreeMap::new(),
            timeout_seconds: None,
            c_args: Vec::new(),
            cc: None,
            msvc: false,
            extra_files: Vec::new(),
            extra_files_dir: PathBuf::from("src/functional"),
            filecheck_target: None,
            assert_failures: Vec::new(),
            debug_assert_failures: Vec::new(),
            stderr_differs: false,
        }
    }
}

/// A cargo bin target name derived from a case name (alnum/underscore only).
fn bin_name(name: &str) -> String {
    name.chars()
        .map(|c| if c.is_ascii_alphanumeric() { c } else { '_' })
        .collect()
}

/// Compile every case's Rust as its own binary target inside a single shared
/// crate, so `libc` is built once and all programs compile in one parallel
/// `cargo build` instead of one cold crate (and one libc rebuild) per case.
/// Then compile each C source and compare stdout + exit code. Results are
/// returned in input order.
pub fn compare_batch(cases: &[Case], work_dir: &Path) -> Vec<(String, Result<(), String>)> {
    compare_batch_with_jobs(cases, work_dir, test_jobs())
}

pub fn compare_batch_with_jobs(
    cases: &[Case],
    work_dir: &Path,
    jobs: usize,
) -> Vec<(String, Result<(), String>)> {
    compare_batch_with_jobs_for_target(cases, work_dir, jobs, None)
}

fn darling_runtime_key(
    runner: &darling::Darling,
    case: &Case,
    c_bin: &Path,
    rs_bin: &Path,
) -> Option<String> {
    use std::hash::{Hash, Hasher};
    if !case.config.debug_assert_failures.is_empty() {
        return None;
    }
    let mut key = std::hash::DefaultHasher::new();
    runner.hash(&mut key);
    case.config.hash(&mut key);
    for path in [c_bin, rs_bin]
        .into_iter()
        .chain(case.config.extra_files.iter().map(PathBuf::as_path))
    {
        std::fs::read(path).ok()?.hash(&mut key);
    }
    let launcher = std::env::split_paths(&std::env::var_os("PATH")?)
        .map(|dir| dir.join("darling"))
        .find(|path| path.is_file())?;
    for path in [launcher, std::env::current_exe().ok()?] {
        path.canonicalize().ok()?.hash(&mut key);
        path.metadata().ok()?.modified().ok()?.hash(&mut key);
    }
    std::env::var_os("DPREFIX").hash(&mut key);
    Some(format!("{:016x}", key.finish()))
}

pub fn compare_batch_with_jobs_for_target(
    cases: &[Case],
    work_dir: &Path,
    jobs: usize,
    cross: Option<&CrossTarget>,
) -> Vec<(String, Result<(), String>)> {
    if cases.is_empty() {
        return Vec::new();
    }

    let project = work_dir.join("batch_cargo");
    let bin_dir = project.join("src/bin");
    let rust_cases: Vec<RustCase> = cases
        .iter()
        .map(|case| RustCase {
            name: case.name.clone(),
            rs_src: case.rs_src.clone(),
        })
        .collect();

    let batch_bins = build_batch(&rust_cases, &project, &bin_dir, jobs, cross);
    let debug_cases: Vec<RustCase> = cases
        .iter()
        .filter(|case| !case.config.debug_assert_failures.is_empty())
        .map(|case| RustCase {
            name: case.name.clone(),
            rs_src: case.rs_src.clone(),
        })
        .collect();
    let debug_bins = (!debug_cases.is_empty()).then(|| {
        let project = work_dir.join("batch_cargo_debug_assertions");
        let bin_dir = project.join("src/bin");
        let target_dir = test_target_dir_for_project(&project);
        build_batch_with(
            &debug_cases,
            &project,
            &bin_dir,
            jobs,
            cross,
            &target_dir,
            true,
        )
    });

    let darling = cross.and_then(|target| target.darling.as_ref());
    // concurrent cold launches can race to initialize the Darling prefix.
    let run_jobs = if darling.is_some() { 1 } else { jobs };
    parallel_map_with_jobs(cases, run_jobs, |case| {
        let runtime_ok = runtime_ok_marker(&case.rs_src);
        let check = || match &case.config.filecheck_target {
            Some(target) => filecheck_case(case, target),
            None => Ok(()),
        };
        let result = (|| {
            let bn = bin_name(&case.name);
            let rs_bin = match &batch_bins {
                Ok(build) => build
                    .executable(&bn)
                    .map_err(|error| format!("Rust batch build failed:\n{error}"))?,
                Err(error) => return Err(format!("Rust batch build failed:\n{error}")),
            };
            let msvc_arch = case.config.msvc.then(|| msvc_oracle_arch(cross)).flatten();
            let self_check = case.config.msvc && msvc_arch.is_none();
            let c_bin = work_dir.join(format!(
                "{bn}_c{}",
                if msvc_arch.is_some() { ".exe" } else { "" }
            ));
            let compile_c = |c_bin: &Path, c_args: &[String]| {
                if let Some(arch) = msvc_arch {
                    compile_c_msvc(&case.c_src, c_bin, c_args, arch)
                } else {
                    compile_c_with_args_for_target(
                        &case.c_src,
                        c_bin,
                        c_args,
                        case.config.cc.as_deref(),
                        cross,
                    )
                }
            };
            if !self_check {
                compile_c(&c_bin, &case.config.c_args)?;
            }
            let key = darling.and_then(|runner| darling_runtime_key(runner, case, &c_bin, &rs_bin));
            if let Some(key) = &key
                && std::fs::read_to_string(&runtime_ok).is_ok_and(|old| old == *key)
            {
                return check();
            }
            let run_dir = work_dir.join("runs").join(&bn);
            if run_dir.exists() {
                std::fs::remove_dir_all(&run_dir)
                    .map_err(|e| format!("remove {}: {e}", run_dir.display()))?;
            }
            std::fs::create_dir_all(&run_dir)
                .map_err(|e| format!("create {}: {e}", run_dir.display()))?;
            if cross.is_some_and(|cross| cross.build_only) {
                std::fs::write(&runtime_ok, b"")
                    .map_err(|e| format!("write {}: {e}", runtime_ok.display()))?;
                return check();
            }
            for extra in &case.config.extra_files {
                let name = extra
                    .file_name()
                    .ok_or_else(|| format!("extra file has no name: {}", extra.display()))?;
                let dest_dir = run_dir.join(&case.config.extra_files_dir);
                std::fs::create_dir_all(&dest_dir)
                    .map_err(|e| format!("create {}: {e}", dest_dir.display()))?;
                std::fs::copy(extra, dest_dir.join(name))
                    .map_err(|e| format!("stage {}: {e}", extra.display()))?;
            }
            let run_c = |c_bin: &Path, config: &RunConfig| {
                if msvc_arch.is_some() {
                    run_with_emulator(c_bin, config, &run_dir, Some(("wine", &[])))
                } else {
                    run_with_config_for_target(c_bin, config, &run_dir, cross)
                }
            };
            let run_rs =
                |config: &RunConfig| run_with_config_for_target(&rs_bin, config, &run_dir, cross);
            let with_argument = |failure: &AssertFailure| RunConfig {
                args: vec![failure.arg.clone()],
                ..case.config.clone()
            };
            let expected = if self_check {
                Run {
                    stdout: Vec::new(),
                    stderr: Vec::new(),
                    exit: Some(0),
                    signal: None,
                }
            } else {
                run_c(&c_bin, &case.config)?
            };
            compare_runs(
                &expected,
                &run_rs(&case.config)?,
                case.config.stderr_differs && !self_check,
            )?;
            for failure in case.config.assert_failures.iter().filter(|_| !self_check) {
                let config = with_argument(failure);
                compare_assert_failure(
                    &run_c(&c_bin, &config)?,
                    &run_rs(&config)?,
                    failure,
                    case.config.msvc,
                )
                .map_err(|error| format!("with argument {:?}: {error}", failure.arg))?;
            }
            if let Some(debug_bins) = &debug_bins
                && !case.config.debug_assert_failures.is_empty()
                && !self_check
            {
                for failure in &case.config.debug_assert_failures {
                    let config = with_argument(failure);
                    let c = run_c(&c_bin, &config)?;
                    if c.exit != Some(0) {
                        return Err(format!(
                            "C built with NDEBUG and argument {:?}: exit={:?} signal={:?}",
                            failure.arg, c.exit, c.signal
                        ));
                    }
                    compare_runs(&c, &run_rs(&config)?, case.config.stderr_differs).map_err(
                        |error| format!("NDEBUG with argument {:?}: {error}", failure.arg),
                    )?;
                }
                let c_args = without_ndebug(&case.config.c_args)?;
                let debug_c = c_bin.with_file_name(format!(
                    "{bn}_debug_c{}",
                    if msvc_arch.is_some() { ".exe" } else { "" }
                ));
                compile_c(&debug_c, &c_args)?;
                let debug_rs = debug_bins
                    .as_ref()
                    .map_err(|error| format!("debug assertions build failed:\n{error}"))?
                    .executable(&bn)
                    .map_err(|error| format!("debug assertions build failed:\n{error}"))?;
                let run_debug_rs = |config: &RunConfig| {
                    run_with_config_for_target(&debug_rs, config, &run_dir, cross)
                };
                compare_runs(
                    &run_c(&debug_c, &case.config)?,
                    &run_debug_rs(&case.config)?,
                    case.config.stderr_differs,
                )
                .map_err(|error| format!("with debug assertions: {error}"))?;
                for failure in &case.config.debug_assert_failures {
                    let config = with_argument(failure);
                    compare_assert_failure(
                        &run_c(&debug_c, &config)?,
                        &run_debug_rs(&config)?,
                        failure,
                        case.config.msvc,
                    )
                    .map_err(|error| {
                        format!(
                            "with debug assertions and argument {:?}: {error}",
                            failure.arg
                        )
                    })?;
                }
            }
            std::fs::write(&runtime_ok, key.unwrap_or_default())
                .map_err(|e| format!("write {}: {e}", runtime_ok.display()))?;
            check()
        })();
        if let Err(error) = &result
            && !is_filecheck_failure(error)
        {
            let _ = std::fs::remove_file(&runtime_ok);
        }
        (case.name.clone(), result)
    })
}

pub fn build_batch(
    cases: &[RustCase],
    project: &Path,
    bin_dir: &Path,
    jobs: usize,
    cross: Option<&CrossTarget>,
) -> Result<BatchBuild, String> {
    let target_dir = test_target_dir_for_project(project);
    build_batch_in(cases, project, bin_dir, jobs, cross, &target_dir)
}

pub fn build_batch_in(
    cases: &[RustCase],
    project: &Path,
    bin_dir: &Path,
    jobs: usize,
    cross: Option<&CrossTarget>,
    target_dir: &Path,
) -> Result<BatchBuild, String> {
    build_batch_with(cases, project, bin_dir, jobs, cross, target_dir, false)
}

fn build_batch_with(
    cases: &[RustCase],
    project: &Path,
    bin_dir: &Path,
    jobs: usize,
    cross: Option<&CrossTarget>,
    target_dir: &Path,
    debug_assertions: bool,
) -> Result<BatchBuild, String> {
    std::fs::create_dir_all(bin_dir).map_err(|e| format!("create {}: {e}", bin_dir.display()))?;
    write_if_changed(
        project.join("Cargo.toml"),
        generated_crate_manifest("slate_batch", project, debug_assertions)?.as_bytes(),
    )
    .map_err(|e| format!("write Cargo.toml: {e}"))?;

    for case in cases {
        let dest = bin_dir.join(format!("{}.rs", bin_name(&case.name)));
        let contents = std::fs::read(&case.rs_src)
            .map_err(|e| format!("read {} for batch crate: {e}", case.rs_src.display()))?;
        write_if_changed(&dest, &contents)
            .map_err(|e| format!("write {} to batch crate: {e}", dest.display()))?;
    }
    write_long_double_shim(project)?;

    std::fs::create_dir_all(target_dir)
        .map_err(|e| format!("create {}: {e}", target_dir.display()))?;
    let mut command = Command::new(cargo());
    command
        .args([
            "build",
            "--quiet",
            "--keep-going",
            "--message-format=json",
            "--manifest-path",
        ])
        .arg(project.join("Cargo.toml"))
        .arg("--jobs")
        .arg(jobs.max(1).to_string())
        .arg("--target-dir")
        .arg(target_dir);
    for case in cases {
        command.arg("--bin").arg(bin_name(&case.name));
    }
    if let Some(cross) = cross {
        command
            .arg("--target")
            .arg(cross.rust_triple)
            .env(&cross.cargo_linker_env, &cross.linker)
            .env(
                format!("CC_{}", cross.rust_triple.replace('-', "_")),
                &cross.linker,
            );
        for (key, value) in &cross.cargo_env {
            command.env(key, value);
        }
    }
    let mut inputs = Vec::new();
    collect_cargo_inputs(project, Some(bin_dir), &mut inputs);
    inputs.extend(
        cases
            .iter()
            .map(|case| bin_dir.join(format!("{}.rs", bin_name(&case.name)))),
    );
    let o = cached_cargo_output(&mut command, &mut inputs, target_dir)
        .map_err(|e| format!("spawn {}: {e}", cargo()))?;

    Ok(parse_batch_build(&o))
}

pub fn build_project_release(crate_dir: &Path) -> Result<PathBuf, String> {
    build_project_release_for_target(crate_dir, None)
}

pub fn build_project_release_with_link_args(
    crate_dir: &Path,
    link_args: &[String],
) -> Result<PathBuf, String> {
    build_project_release_inner(crate_dir, None, link_args)
}

pub fn build_project_release_for_target(
    crate_dir: &Path,
    cross: Option<&CrossTarget>,
) -> Result<PathBuf, String> {
    build_project_release_inner(crate_dir, cross, &[])
}

fn shared_vendor() -> Result<PathBuf, String> {
    static SHARED: std::sync::OnceLock<Result<PathBuf, String>> = std::sync::OnceLock::new();
    SHARED.get_or_init(create_shared_vendor).clone()
}

fn create_shared_vendor() -> Result<PathBuf, String> {
    use std::hash::{Hash, Hasher};
    let vendor = Path::new(env!("CARGO_MANIFEST_DIR")).join("vendor");
    let mut hasher = std::hash::DefaultHasher::new();
    hash_all_files(&vendor, &mut hasher);
    Path::new(env!("CARGO_MANIFEST_DIR")).hash(&mut hasher);
    let root = test_cache_root().join("vendored");
    let shared = root.join(format!("{:016x}", hasher.finish()));
    if shared.is_dir() {
        return Ok(shared);
    }
    let work = root.join(format!("tmp-{}", std::process::id()));
    let context = |e: std::io::Error| format!("prepare {}: {e}", shared.display());
    let _ = std::fs::remove_dir_all(&work);
    std::fs::create_dir_all(&work).map_err(context)?;
    let source = work.join("seed.c");
    std::fs::write(
        &source,
        "int main(void) { void (^block)(void) = ^{}; block(); return 0; }\n",
    )
    .map_err(context)?;
    let database = work.join("compile_commands.json");
    let entries = serde_json::json!([{
        "directory": work, "file": source,
        "arguments": ["clang", "-fblocks", "-c", source],
    }]);
    std::fs::write(&database, entries.to_string()).map_err(context)?;
    let translated = work.join("crate");
    let output = Command::new(env!("CARGO_BIN_EXE_slate"))
        .env("SLATE_SYSROOTS", slate_parser::sysroot::root())
        .env_remove("SLATE_TARGET")
        .env_remove("SLATE_CLANG_ARGS")
        .args(["translate-project", "--compile-commands"])
        .arg(&database)
        .arg(&work)
        .arg(&translated)
        .output()
        .map_err(context)?;
    if !output.status.success() {
        return Err(format!(
            "translate the vendored seed: {}",
            String::from_utf8_lossy(&output.stderr)
        ));
    }
    let staged = work.join("vendored");
    std::fs::create_dir_all(&staged).map_err(context)?;
    for entry in std::fs::read_dir(&vendor).map_err(context)?.flatten() {
        let written = translated.join(entry.file_name());
        if written.is_dir() {
            std::fs::rename(&written, staged.join(entry.file_name())).map_err(context)?;
        }
    }
    let mut files = Vec::new();
    fresh_tree::collect_files(&staged, &mut files);
    fresh_tree::set_fixed_mtimes(&files)?;
    let renamed = std::fs::rename(&staged, &shared);
    let _ = std::fs::remove_dir_all(&work);
    if shared.is_dir() {
        Ok(shared)
    } else {
        renamed.map(|()| shared.clone()).map_err(context)
    }
}

pub fn link_vendored(crate_dir: &Path) -> Result<(), String> {
    let shared = shared_vendor()?;
    let context = |e: std::io::Error| format!("link vendored in {}: {e}", crate_dir.display());
    for entry in std::fs::read_dir(&shared).map_err(context)?.flatten() {
        let link = crate_dir.join(entry.file_name());
        if std::fs::read_link(&link).is_ok_and(|old| old == entry.path()) {
            continue;
        }
        match std::fs::symlink_metadata(&link) {
            Ok(old) if old.is_dir() => std::fs::remove_dir_all(&link).map_err(context)?,
            Ok(_) => std::fs::remove_file(&link).map_err(context)?,
            Err(_) => {}
        }
        std::os::unix::fs::symlink(entry.path(), &link).map_err(context)?;
    }
    Ok(())
}

pub fn fresh_crate_dir(crate_dir: &Path) -> Result<PathBuf, String> {
    let previous = fresh_tree::set_aside(crate_dir);
    std::fs::create_dir_all(crate_dir)
        .map_err(|e| format!("create {}: {e}", crate_dir.display()))?;
    link_vendored(crate_dir)?;
    Ok(previous)
}

fn share_vendored_builds(
    command: &mut Command,
    crate_dir: &Path,
    target: Option<&str>,
    profile: &str,
) -> Result<(), String> {
    use std::hash::{Hash, Hasher};
    let vendor = Path::new(env!("CARGO_MANIFEST_DIR")).join("vendor");
    let text = std::fs::read_to_string(crate_dir.join("Cargo.toml"))
        .map_err(|e| format!("read {} manifest: {e}", crate_dir.display()))?;
    let root = cargo_toml::Manifest::parse(&text)
        .map_err(|e| format!("parse {} manifest: {e}", crate_dir.display()))?;
    let mut owned = vec![root.package.name.clone()];
    for entry in std::fs::read_dir(crate_dir)
        .map_err(|e| format!("read {}: {e}", crate_dir.display()))?
        .flatten()
    {
        let manifest = entry.path().join("Cargo.toml");
        if !vendor.join(entry.file_name()).is_dir() && manifest.is_file() {
            let text = std::fs::read_to_string(&manifest)
                .map_err(|e| format!("read {}: {e}", manifest.display()))?;
            let manifest = cargo_toml::Manifest::parse(&text)
                .map_err(|e| format!("parse {}: {e}", manifest.display()))?;
            owned.push(manifest.package.name);
        }
    }
    let source = shared_vendor()?;
    link_vendored(crate_dir)?;
    let build_dir = test_cache_root().join("shared").join(format!(
        "{}-{}",
        target.map_or("host", |target| target.trim_end_matches(".json")),
        source.file_name().unwrap().to_string_lossy()
    ));
    command.env("CARGO_BUILD_BUILD_DIR", build_dir);

    // cargo gives same-named packages of different projects one artifact in a shared build dir
    let mut hasher = std::hash::DefaultHasher::new();
    crate_dir.hash(&mut hasher);
    let identity = format!("--cfg=slate_project_{:016x}", hasher.finish());
    let settings = root.profile.get(profile);
    command.arg("-Zprofile-rustflags");
    for name in owned {
        let mut flags = settings
            .map(|settings| match settings.package.get(&name) {
                Some(package) if !package.rustflags.is_empty() => package.rustflags.clone(),
                _ => settings.rustflags.clone(),
            })
            .unwrap_or_default();
        flags.push(identity.clone());
        let flags = serde_json::to_string(&flags).map_err(|e| format!("encode rustflags: {e}"))?;
        command.arg("--config").arg(format!(
            "profile.{profile}.package.\"{name}\".rustflags={flags}"
        ));
    }
    Ok(())
}

fn build_project_release_inner(
    crate_dir: &Path,
    cross: Option<&CrossTarget>,
    link_args: &[String],
) -> Result<PathBuf, String> {
    let mut command = Command::new(cargo());
    command.env_remove("CARGO_INCREMENTAL");
    if !link_args.is_empty() {
        let flags: Vec<String> = link_args
            .iter()
            .map(|arg| format!("-Clink-arg={arg}"))
            .collect();
        command.env("RUSTFLAGS", flags.join(" "));
    }
    command
        .args([
            "build",
            "--release",
            "--quiet",
            "--message-format=json",
            "--manifest-path",
        ])
        .arg(crate_dir.join("Cargo.toml"))
        .arg("--target-dir")
        .arg(test_target_dir_for_project(crate_dir));
    share_vendored_builds(
        &mut command,
        crate_dir,
        cross.map(|cross| cross.rust_triple),
        "release",
    )?;
    if let Some(cross) = cross {
        command
            .arg("--target")
            .arg(cross.rust_triple)
            .env(&cross.cargo_linker_env, &cross.linker);
        for (key, value) in &cross.cargo_env {
            command.env(key, value);
        }
    }
    let output = cached_cargo_output(
        &mut command,
        &mut crate_inputs(crate_dir),
        &test_target_dir_for_project(crate_dir),
    )
    .map_err(|e| format!("spawn {}: {e}", cargo()))?;
    let build = parse_batch_build(&output);
    match build.artifacts.values().next() {
        Some(executable) if output.status.success() => Ok(executable.clone()),
        _ => Err(format!("Rust release build failed:\n{}", build.stderr)),
    }
}

pub fn build_project_with(
    command: &mut Command,
    crate_dir: &Path,
    target_dir: &Path,
    target: Option<&str>,
    profile: &str,
) -> Result<BatchBuild, String> {
    command
        .arg("--message-format=json")
        .env("CARGO_TARGET_DIR", target_dir);
    share_vendored_builds(command, crate_dir, target, profile)?;
    let output = cached_cargo_output(command, &mut crate_inputs(crate_dir), target_dir)
        .map_err(|e| format!("{command:?}: {e}"))?;
    let build = parse_batch_build(&output);
    if output.status.success() {
        return Ok(build);
    }
    let errors: Vec<&str> = build.errors.values().map(String::as_str).collect();
    Err(format!(
        "{command:?}:\n{}{}",
        build.stderr,
        errors.join("\n")
    ))
}

pub fn build_project_release_with_features(
    crate_dir: &Path,
    target_dir: &Path,
    features: &[String],
) -> Result<Option<PathBuf>, String> {
    let mut command = Command::new(cargo());
    command
        .args([
            "build",
            "--release",
            "--quiet",
            "--message-format=json",
            "--features",
            &features.join(","),
        ])
        .current_dir(crate_dir)
        .env("CARGO_TARGET_DIR", target_dir);
    share_vendored_builds(&mut command, crate_dir, None, "release")?;
    let output = cached_cargo_output(&mut command, &mut crate_inputs(crate_dir), target_dir)
        .map_err(|e| format!("run cargo: {e}"))?;
    let build = parse_batch_build(&output);
    if output.status.success() {
        Ok(build.artifacts.values().next().cloned())
    } else {
        Err(build.stderr)
    }
}

pub fn build_project_staticlib(crate_dir: &Path) -> Result<PathBuf, String> {
    build_project_staticlib_for_target(crate_dir, None)
}

pub fn build_project_staticlib_for_target(
    crate_dir: &Path,
    cross: Option<&CrossTarget>,
) -> Result<PathBuf, String> {
    let target_dir = test_target_dir_for_project(crate_dir);
    let mut command = Command::new(cargo());
    command
        .args([
            "build",
            "--release",
            "--quiet",
            "--message-format=json",
            "--manifest-path",
        ])
        .arg(crate_dir.join("Cargo.toml"))
        .arg("--target-dir")
        .arg(&target_dir);
    share_vendored_builds(
        &mut command,
        crate_dir,
        cross.map(|cross| cross.rust_triple),
        "release",
    )?;
    if let Some(cross) = cross {
        command
            .arg("--target")
            .arg(cross.rust_triple)
            .env(&cross.cargo_linker_env, &cross.linker);
        for (key, value) in &cross.cargo_env {
            command.env(key, value);
        }
    }
    let output = cached_cargo_output(&mut command, &mut crate_inputs(crate_dir), &target_dir)
        .map_err(|e| format!("spawn {}: {e}", cargo()))?;
    let build = parse_batch_build(&output);
    let archive = String::from_utf8_lossy(&output.stdout)
        .lines()
        .filter_map(|line| serde_json::from_str::<serde_json::Value>(line).ok())
        .filter(|message| message["reason"].as_str() == Some("compiler-artifact"))
        .flat_map(|message| message["filenames"].as_array().cloned().unwrap_or_default())
        .filter_map(|name| name.as_str().map(PathBuf::from))
        .find(|name| {
            name.extension()
                .is_some_and(|ext| ext == "a" || ext == "lib")
        });
    match archive {
        Some(archive) if output.status.success() => Ok(archive),
        _ => Err(format!("Rust staticlib build failed:\n{}", build.stderr)),
    }
}

pub fn link_c_with_archive(
    srcs: &[PathBuf],
    archive: &Path,
    out: &Path,
    include_dir: Option<&Path>,
    extra_args: &[String],
) -> Result<(), String> {
    let cache_key = serde_json::to_string(&(1u32, cc(), srcs, archive, include_dir, extra_args))
        .map_err(|e| format!("encode archive link cache key: {e}"))?;
    let mut inputs: Vec<&Path> = srcs.iter().map(PathBuf::as_path).collect();
    inputs.push(archive);
    let failure = format!("C link against {} failed", archive.display());
    compile_c_cached(&inputs, out, &cache_key, &failure, |temporary| {
        Command::new(cc())
            .args(["-O0", "-std=c23", "-o"])
            .arg(temporary)
            .args(srcs)
            .args(include_dir.map(|dir| format!("-I{}", dir.display())))
            .args(extra_args)
            .arg(archive)
            .args(["-lm", "-lpthread", "-ldl"])
            .output()
            .map_err(|e| format!("spawn {}: {e}", cc()))
    })
}

const CARGO_INPUT_EXTENSIONS: &[&str] = &["rs", "toml", "json", "c", "h", "S", "s", "ld"];

fn collect_cargo_inputs(dir: &Path, skip: Option<&Path>, out: &mut Vec<PathBuf>) {
    let Ok(entries) = std::fs::read_dir(dir) else {
        return;
    };
    for entry in entries.flatten() {
        let path = entry.path();
        let Ok(kind) = entry.file_type() else {
            continue;
        };
        if kind.is_dir() {
            let name = entry.file_name();
            if Some(path.as_path()) != skip
                && !matches!(name.to_str(), Some("target" | "filecheck" | "runs"))
            {
                collect_cargo_inputs(&path, skip, out);
            }
        } else if path
            .extension()
            .and_then(|ext| ext.to_str())
            .is_some_and(|ext| CARGO_INPUT_EXTENSIONS.contains(&ext))
        {
            out.push(path);
        }
    }
}

fn hash_files(hasher: &mut impl std::hash::Hasher, files: &mut [PathBuf]) {
    use std::hash::Hash;
    files.sort();
    for file in files.iter() {
        file.hash(hasher);
        std::fs::read(file).unwrap_or_default().hash(hasher);
    }
}

fn cargo_environment_key() -> u64 {
    static KEY: std::sync::OnceLock<u64> = std::sync::OnceLock::new();
    *KEY.get_or_init(|| {
        use std::hash::{Hash, Hasher};
        let mut hasher = std::hash::DefaultHasher::new();
        for tool in [cargo(), "rustc".into()] {
            Command::new(tool)
                .arg("-vV")
                .output()
                .map(|output| output.stdout)
                .unwrap_or_default()
                .hash(&mut hasher);
        }
        let mut vendor = Vec::new();
        collect_cargo_inputs(
            &Path::new(env!("CARGO_MANIFEST_DIR")).join("vendor"),
            None,
            &mut vendor,
        );
        hash_files(&mut hasher, &mut vendor);
        let mut configs: Vec<PathBuf> = Path::new(env!("CARGO_MANIFEST_DIR"))
            .ancestors()
            .map(|dir| dir.join(".cargo/config.toml"))
            .chain(
                std::env::var_os("CARGO_HOME")
                    .map(PathBuf::from)
                    .or_else(|| {
                        std::env::var_os("HOME").map(|home| PathBuf::from(home).join(".cargo"))
                    })
                    .map(|home| home.join("config.toml")),
            )
            .filter(|path| path.is_file())
            .collect();
        hash_files(&mut hasher, &mut configs);
        let mut environment: Vec<(String, String)> = std::env::vars()
            .filter(|(key, _)| key.starts_with("CARGO_") || key.starts_with("RUST"))
            .filter(|(key, _)| !key.starts_with("CARGO_BIN_EXE_") && key != "RUST_BACKTRACE")
            .collect();
        environment.sort();
        environment.hash(&mut hasher);
        hasher.finish()
    })
}

fn artifact_stamp(path: &Path) -> Option<(u64, u128)> {
    let metadata = std::fs::metadata(path).ok()?;
    let modified = metadata
        .modified()
        .ok()?
        .duration_since(std::time::UNIX_EPOCH)
        .ok()?
        .as_nanos();
    Some((metadata.len(), modified))
}

fn cargo_artifacts(stdout: &[u8]) -> Vec<PathBuf> {
    String::from_utf8_lossy(stdout)
        .lines()
        .filter_map(|line| serde_json::from_str::<serde_json::Value>(line).ok())
        .filter(|message| message["reason"].as_str() == Some("compiler-artifact"))
        .flat_map(|message| {
            let mut paths: Vec<serde_json::Value> =
                message["filenames"].as_array().cloned().unwrap_or_default();
            paths.push(message["executable"].clone());
            paths
        })
        .filter_map(|path| path.as_str().map(PathBuf::from))
        .collect()
}

fn has_compile_error(stdout: &[u8]) -> bool {
    String::from_utf8_lossy(stdout)
        .lines()
        .filter_map(|line| serde_json::from_str::<serde_json::Value>(line).ok())
        .any(|message| {
            message["reason"].as_str() == Some("compiler-message")
                && message["message"]["level"].as_str() == Some("error")
        })
}

fn cached_cargo_output(
    command: &mut Command,
    inputs: &mut [PathBuf],
    target_dir: &Path,
) -> std::io::Result<std::process::Output> {
    use std::hash::{Hash, Hasher};
    use std::os::unix::process::ExitStatusExt;
    let mut hasher = std::hash::DefaultHasher::new();
    cargo_environment_key().hash(&mut hasher);
    let mut args = command.get_args().peekable();
    while let Some(arg) = args.next() {
        if arg == "--jobs" {
            args.next();
            continue;
        }
        arg.hash(&mut hasher);
    }
    let mut overrides: Vec<_> = command.get_envs().collect();
    overrides.sort();
    overrides.hash(&mut hasher);
    hash_files(&mut hasher, inputs);
    let entry = target_dir
        .join(".slate-cargo-cache")
        .join(format!("{:016x}.json", hasher.finish()));

    if let Some(cached) = std::fs::read(&entry)
        .ok()
        .and_then(|bytes| serde_json::from_slice::<serde_json::Value>(&bytes).ok())
    {
        let artifacts_unchanged = cached["artifacts"].as_array().is_some_and(|artifacts| {
            artifacts.iter().all(|artifact| {
                let path = Path::new(artifact[0].as_str().unwrap_or_default());
                artifact_stamp(path).is_some_and(|(len, modified)| {
                    artifact[1].as_u64() == Some(len)
                        && artifact[2].as_str() == Some(modified.to_string().as_str())
                })
            })
        });
        if artifacts_unchanged {
            return Ok(std::process::Output {
                status: std::process::ExitStatus::from_raw(
                    (cached["status"].as_i64().unwrap_or(1) as i32) << 8,
                ),
                stdout: cached["stdout"]
                    .as_str()
                    .unwrap_or_default()
                    .as_bytes()
                    .to_vec(),
                stderr: cached["stderr"]
                    .as_str()
                    .unwrap_or_default()
                    .as_bytes()
                    .to_vec(),
            });
        }
    }

    let output = command.output()?;
    let code = output.status.code();
    if code == Some(0) || (code.is_some() && has_compile_error(&output.stdout)) {
        let artifacts: Option<Vec<serde_json::Value>> = cargo_artifacts(&output.stdout)
            .iter()
            .map(|path| {
                artifact_stamp(path)
                    .map(|(len, modified)| serde_json::json!([path, len, modified.to_string()]))
            })
            .collect();
        if let Some(artifacts) = artifacts {
            let record = serde_json::json!({
                "status": code,
                "stdout": String::from_utf8_lossy(&output.stdout),
                "stderr": String::from_utf8_lossy(&output.stderr),
                "artifacts": artifacts,
            });
            if let Some(cache_dir) = entry.parent()
                && std::fs::create_dir_all(cache_dir).is_ok()
            {
                let temporary = entry.with_extension(format!("tmp-{}", std::process::id()));
                if std::fs::write(&temporary, record.to_string()).is_ok() {
                    let _ = std::fs::rename(&temporary, &entry);
                    prune_cargo_cache_dir(cache_dir);
                }
            }
        }
    }
    Ok(output)
}

fn prune_cargo_cache_dir(cache_dir: &Path) {
    const MAX_ENTRIES: usize = 32;
    const MAX_BYTES: u64 = 16 * 1024 * 1024;
    let Ok(entries) = std::fs::read_dir(cache_dir) else {
        return;
    };
    let mut files: Vec<(std::time::SystemTime, u64, PathBuf)> = entries
        .flatten()
        .filter_map(|entry| {
            let path = entry.path();
            if path.extension().is_none_or(|ext| ext != "json") {
                return None;
            }
            let meta = std::fs::metadata(&path).ok()?;
            Some((meta.modified().ok()?, meta.len(), path))
        })
        .collect();
    files.sort_by_key(|(mtime, _, _)| std::cmp::Reverse(*mtime));
    let mut kept_bytes = 0u64;
    for (index, (_, len, path)) in files.into_iter().enumerate() {
        if index == 0 || (index < MAX_ENTRIES && kept_bytes.saturating_add(len) <= MAX_BYTES) {
            kept_bytes = kept_bytes.saturating_add(len);
        } else {
            let _ = std::fs::remove_file(path);
        }
    }
}

fn crate_inputs(project: &Path) -> Vec<PathBuf> {
    let mut inputs = Vec::new();
    collect_cargo_inputs(project, None, &mut inputs);
    inputs
}

fn parse_batch_build(output: &std::process::Output) -> BatchBuild {
    let mut build = BatchBuild {
        artifacts: BTreeMap::new(),
        errors: BTreeMap::new(),
        stderr: String::from_utf8_lossy(&output.stderr).into_owned(),
    };
    for line in String::from_utf8_lossy(&output.stdout).lines() {
        let Ok(message) = serde_json::from_str::<serde_json::Value>(line) else {
            continue;
        };
        let target = message["target"]["name"].as_str();
        match message["reason"].as_str() {
            Some("compiler-artifact")
                if message["target"]["kind"]
                    .as_array()
                    .is_some_and(|kinds| kinds.iter().any(|kind| kind.as_str() == Some("bin"))) =>
            {
                if let (Some(name), Some(executable)) = (target, message["executable"].as_str()) {
                    build
                        .artifacts
                        .insert(name.to_string(), PathBuf::from(executable));
                }
            }
            Some("compiler-message") if message["message"]["level"].as_str() == Some("error") => {
                if let Some(rendered) = message["message"]["rendered"].as_str() {
                    build.stderr.push_str(rendered);
                    if let Some(name) = target {
                        build
                            .errors
                            .entry(name.to_string())
                            .and_modify(|errors| errors.push_str(rendered))
                            .or_insert_with(|| rendered.to_string());
                    }
                }
            }
            _ => {}
        }
    }
    build
}

pub struct MultiBinCase {
    pub name: String,
    pub main_rs: PathBuf,
    pub common_rs: PathBuf,
    pub types_rs: Option<PathBuf>,
}

pub fn build_multi_bin_batch(cases: &[MultiBinCase], project: &Path) -> Result<BatchBuild, String> {
    let bin_dir = project.join("src/bin");
    std::fs::create_dir_all(&bin_dir).map_err(|e| format!("create {}: {e}", bin_dir.display()))?;
    write_if_changed(
        project.join("Cargo.toml"),
        generated_crate_manifest("slate_multi_batch", project, false)?.as_bytes(),
    )
    .map_err(|e| format!("write Cargo.toml: {e}"))?;

    let mut expected = BTreeMap::new();
    for case in cases {
        let case_dir = bin_dir.join(bin_name(&case.name));
        std::fs::create_dir_all(&case_dir)
            .map_err(|e| format!("create {}: {e}", case_dir.display()))?;
        let mut files = vec![(&case.main_rs, "main.rs"), (&case.common_rs, "common.rs")];
        if let Some(types_rs) = &case.types_rs {
            files.push((types_rs, "__slate_types.rs"));
        }
        for (src, file) in files {
            let dest = case_dir.join(file);
            expected.insert(dest.clone(), ());
            let contents = std::fs::read(src)
                .map_err(|e| format!("read {} for batch crate: {e}", src.display()))?;
            write_if_changed(&dest, &contents)
                .map_err(|e| format!("write {} to batch crate: {e}", dest.display()))?;
        }
    }

    let expected_dirs: std::collections::BTreeSet<PathBuf> = expected
        .keys()
        .filter_map(|dest| dest.parent().map(Path::to_path_buf))
        .collect();
    for entry in
        std::fs::read_dir(&bin_dir).map_err(|e| format!("read {}: {e}", bin_dir.display()))?
    {
        let path = entry
            .map_err(|e| format!("read {} entry: {e}", bin_dir.display()))?
            .path();
        if path.is_dir() && !expected_dirs.contains(&path) {
            std::fs::remove_dir_all(&path)
                .map_err(|e| format!("remove stale {}: {e}", path.display()))?;
        }
    }
    write_long_double_shim(project)?;

    let target_dir = test_target_dir_for_project(project);
    std::fs::create_dir_all(&target_dir)
        .map_err(|e| format!("create {}: {e}", target_dir.display()))?;
    let mut command = Command::new(cargo());
    command
        .args([
            "build",
            "--quiet",
            "--keep-going",
            "--message-format=json",
            "--manifest-path",
        ])
        .arg(project.join("Cargo.toml"))
        .arg("--jobs")
        .arg(test_jobs().to_string())
        .arg("--target-dir")
        .arg(&target_dir);
    let o = cached_cargo_output(&mut command, &mut crate_inputs(project), &target_dir)
        .map_err(|e| format!("spawn {}: {e}", cargo()))?;
    Ok(parse_batch_build(&o))
}

const RUST_UNCAUGHT_PANIC_EXIT: i32 = 101;
const SIGABRT: i32 = 6;

fn compare_stdout(c: &Run, r: &Run) -> Result<(), String> {
    if c.stdout == r.stdout {
        return Ok(());
    }
    Err(format!(
        "stdout differs:\n--- C ---\n{}\n--- Rust ---\n{}",
        String::from_utf8_lossy(&c.stdout),
        String::from_utf8_lossy(&r.stdout),
    ))
}

fn compare_assert_failure(
    c: &Run,
    r: &Run,
    failure: &AssertFailure,
    windows: bool,
) -> Result<(), String> {
    let aborted = |run: &Run| {
        run.signal == Some(SIGABRT) || (windows && run.exit.is_some_and(|code| code != 0))
    };
    let c_stderr = String::from_utf8_lossy(&c.stderr);
    if !aborted(c) || !c_stderr.contains("Assertion") {
        return Err(format!(
            "C did not fail an assert: exit={:?} signal={:?}\n{c_stderr}",
            c.exit, c.signal
        ));
    }
    let r_stderr = String::from_utf8_lossy(&r.stderr);
    let panicked = r_stderr.contains("panicked at") && r_stderr.contains(&failure.panic_message);
    if !(aborted(r) || r.exit == Some(RUST_UNCAUGHT_PANIC_EXIT)) || !panicked {
        return Err(format!(
            "Rust did not panic with {:?}: exit={:?} signal={:?}\n{r_stderr}",
            failure.panic_message, r.exit, r.signal
        ));
    }
    compare_stdout(c, r)
}

fn without_ndebug(c_args: &[String]) -> Result<Vec<String>, String> {
    let kept: Vec<String> = c_args
        .iter()
        .filter(|arg| !matches!(arg.as_str(), "-DNDEBUG" | "/DNDEBUG"))
        .cloned()
        .collect();
    if kept.len() == c_args.len() {
        return Err("SLATE-DEBUG-ASSERT-FAILS needs -DNDEBUG in dg-options".to_string());
    }
    Ok(kept)
}

pub fn fixture_assert_failures(path: &Path) -> Vec<AssertFailure> {
    assert_failures(path, "SLATE-ASSERT-FAILS")
}

pub fn fixture_debug_assert_failures(path: &Path) -> Vec<AssertFailure> {
    assert_failures(path, "SLATE-DEBUG-ASSERT-FAILS")
}

fn assert_failures(path: &Path, directive: &str) -> Vec<AssertFailure> {
    let prefix = format!("// {directive}: ");
    std::fs::read_to_string(path)
        .unwrap_or_default()
        .lines()
        .filter_map(|line| line.strip_prefix(&prefix))
        .map(|failure| {
            let (arg, panic_message) = failure
                .split_once(": ")
                .unwrap_or_else(|| panic!("{directive} takes `<argument>: <panic message>`"));
            AssertFailure {
                arg: arg.to_string(),
                panic_message: panic_message.to_string(),
            }
        })
        .collect()
}

const STDERR_DIFFERS: &str = "// SLATE-STDERR-DIFFERS: ";

pub fn fixture_stderr_differs(path: &Path) -> bool {
    std::fs::read_to_string(path)
        .unwrap_or_default()
        .lines()
        .any(|line| line.starts_with(STDERR_DIFFERS))
}

pub fn compare_runs(c: &Run, r: &Run, stderr_differs: bool) -> Result<(), String> {
    let exit_matches =
        c.exit == r.exit || (c.exit.is_none() && r.exit == Some(RUST_UNCAUGHT_PANIC_EXIT));
    if !exit_matches {
        return Err(format!(
            "exit code differs: C={:?} Rust={:?}",
            c.exit, r.exit
        ));
    }
    compare_stdout(c, r)?;
    if stderr_differs {
        return if c.stderr == r.stderr {
            Err(format!("stderr now matches C; remove `{STDERR_DIFFERS}`"))
        } else {
            Ok(())
        };
    }
    if c.stderr != r.stderr {
        return Err(format!(
            "stderr differs:\n--- C ---\n{}\n--- Rust ---\n{}",
            String::from_utf8_lossy(&c.stderr),
            String::from_utf8_lossy(&r.stderr),
        ));
    }
    Ok(())
}

fn write_long_double_shim(project: &Path) -> Result<(), String> {
    write_if_changed(
        project.join("build.rs"),
        r#"fn main() {
    println!("cargo:rerun-if-changed=src/slate_long_double.c");
    cc::Build::new()
        .file("src/slate_long_double.c")
        .compile("slate_long_double");
    if std::env::var("CARGO_CFG_TARGET_OS").as_deref() == Ok("linux") {
        println!("cargo:rustc-link-arg-bins=-Wl,-z,nostart-stop-gc");
    }
}
"#
        .as_bytes(),
    )
    .map_err(|e| format!("write build.rs: {e}"))?;

    let names = collect_long_double_shim_names(&project.join("src"))?;
    let source = slate::frontend::c_shim::render_shim_c_source_for_names(&names);
    write_if_changed(project.join("src/slate_long_double.c"), source.as_bytes())
        .map(|_| ())
        .map_err(|e| format!("write slate_long_double.c: {e}"))
}

fn collect_long_double_shim_names(
    dir: &Path,
) -> Result<std::collections::BTreeSet<String>, String> {
    let mut names = std::collections::BTreeSet::new();
    if !dir.exists() {
        return Ok(names);
    }
    for entry in std::fs::read_dir(dir).map_err(|e| format!("read {}: {e}", dir.display()))? {
        let path = entry
            .map_err(|e| format!("read {} entry: {e}", dir.display()))?
            .path();
        if path.is_dir() {
            names.extend(collect_long_double_shim_names(&path)?);
        } else if path.extension().and_then(|e| e.to_str()) == Some("rs") {
            let text = std::fs::read_to_string(&path)
                .map_err(|e| format!("read {}: {e}", path.display()))?;
            extract_long_double_shim_names(&text, &mut names);
        }
    }
    Ok(names)
}

fn extract_long_double_shim_names(text: &str, names: &mut std::collections::BTreeSet<String>) {
    const PREFIX: &str = "__slate_";
    let mut rest = text;
    while let Some(start) = rest.find(PREFIX) {
        let token_start = &rest[start..];
        let end = token_start
            .find(|c: char| !(c.is_ascii_alphanumeric() || c == '_'))
            .unwrap_or(token_start.len());
        let token = &token_start[..end];
        names.insert(token.to_string());
        rest = &token_start[end.max(1)..];
    }
}

pub fn write_if_changed(path: impl AsRef<Path>, contents: &[u8]) -> std::io::Result<bool> {
    let path = path.as_ref();
    if std::fs::read(path).is_ok_and(|current| current == contents) {
        return Ok(false);
    }
    if let Some(parent) = path.parent() {
        std::fs::create_dir_all(parent)?;
    }
    std::fs::write(path, contents)?;
    Ok(true)
}

fn emulator(cross: Option<&CrossTarget>) -> Option<(&str, &[String])> {
    let cross = cross?;
    Some((cross.qemu.as_deref()?, &cross.qemu_args))
}

pub fn run_with_config(bin: &Path, config: &RunConfig, cwd: &Path) -> Result<Run, String> {
    run_with_config_for_target(bin, config, cwd, None)
}

pub fn run_with_config_for_target(
    bin: &Path,
    config: &RunConfig,
    cwd: &Path,
    cross: Option<&CrossTarget>,
) -> Result<Run, String> {
    if let Some(runner) = cross.and_then(|target| target.darling.as_ref()) {
        let cmd = runner.command(bin, config.timeout_seconds.unwrap_or(15))?;
        let run = run_command(cmd, bin, config, cwd)?;
        if run.exit != Some(0) {
            return Err(format!(
                "Darling {} exited {:?}: {}",
                bin.display(),
                run.exit,
                String::from_utf8_lossy(&run.stderr)
            ));
        }
        return Ok(run);
    }
    run_with_emulator(bin, config, cwd, emulator(cross))
}

fn keep_wineserver_warm() {
    static STARTED: std::sync::Once = std::sync::Once::new();
    STARTED.call_once(|| {
        let quiet = |program: &str, args: &[&str]| {
            let _ = Command::new(program)
                .args(args)
                .env("WINEDEBUG", "-all")
                .stdin(Stdio::null())
                .stdout(Stdio::null())
                .stderr(Stdio::null())
                .status();
        };
        quiet("wineserver", &["-p30"]);
        quiet("wine", &["cmd", "/c", "exit"]);
    });
}

fn run_with_emulator(
    bin: &Path,
    config: &RunConfig,
    cwd: &Path,
    emulator: Option<(&str, &[String])>,
) -> Result<Run, String> {
    if emulator.is_some_and(|(program, _)| program == "wine") {
        keep_wineserver_warm();
    }
    let cmd = if let Some(seconds) = config.timeout_seconds {
        let mut cmd = Command::new("timeout");
        cmd.args(["--kill-after=1", &format!("{seconds}s")]);
        if let Some((qemu, qemu_args)) = emulator {
            cmd.arg(qemu).args(qemu_args);
        }
        cmd.arg(bin);
        cmd
    } else if let Some((qemu, qemu_args)) = emulator {
        let mut cmd = Command::new(qemu);
        cmd.args(qemu_args).arg(bin);
        cmd
    } else {
        Command::new(bin)
    };
    run_command(cmd, bin, config, cwd)
}

fn without_program_path(stderr: &[u8], bin: &Path) -> Vec<u8> {
    let path = bin.as_os_str().as_encoded_bytes();
    let mut rest = stderr;
    let mut normalized = Vec::with_capacity(stderr.len());
    while let Some(at) = rest.windows(path.len()).position(|window| window == path) {
        normalized.extend_from_slice(&rest[..at]);
        normalized.extend_from_slice(b"<program>");
        rest = &rest[at + path.len()..];
    }
    normalized.extend_from_slice(rest);
    normalized
}

fn run_command(
    mut cmd: Command,
    bin: &Path,
    config: &RunConfig,
    cwd: &Path,
) -> Result<Run, String> {
    cmd.current_dir(cwd)
        .args(&config.args)
        .env("LC_ALL", "C")
        .env("TZ", "UTC")
        .env("OMP_NUM_THREADS", "4")
        .envs(&config.env)
        .stdout(Stdio::piped())
        .stderr(Stdio::piped());
    if config.stdin.is_empty() {
        cmd.stdin(Stdio::null());
    } else {
        cmd.stdin(Stdio::piped());
    }
    let mut child = cmd
        .spawn()
        .map_err(|e| format!("run {}: {e}", bin.display()))?;
    if !config.stdin.is_empty() {
        let stdin = child
            .stdin
            .as_mut()
            .ok_or_else(|| format!("open stdin for {}", bin.display()))?;
        stdin
            .write_all(&config.stdin)
            .map_err(|e| format!("write stdin for {}: {e}", bin.display()))?;
    }
    let o = child
        .wait_with_output()
        .map_err(|e| format!("wait {}: {e}", bin.display()))?;
    if let Some(seconds) = config.timeout_seconds
        && matches!(o.status.code(), Some(124 | 137))
    {
        return Err(format!(
            "run {} timed out after {} seconds",
            bin.display(),
            seconds
        ));
    }
    Ok(Run {
        stdout: o.stdout,
        stderr: without_program_path(&o.stderr, bin),
        exit: o.status.code(),
        signal: std::os::unix::process::ExitStatusExt::signal(&o.status),
    })
}

pub fn gnu_dg_option_flags(path: &Path) -> Vec<String> {
    gnu_dg_option_flags_for_target(path, DEFAULT_TEST_TARGET)
}

pub fn gnu_dg_option_flags_for_target(path: &Path, triple: &str) -> Vec<String> {
    std::iter::once("-std=gnu23".to_string())
        .chain(dg_option_flags_for_target(path, triple))
        .collect()
}

pub fn dg_option_flags(path: &Path) -> Vec<String> {
    dg_option_flags_for_target(path, DEFAULT_TEST_TARGET)
}

pub fn dg_option_flags_for_target(path: &Path, triple: &str) -> Vec<String> {
    let Ok(text) = std::fs::read_to_string(path) else {
        return Vec::new();
    };
    let mut flags = Vec::new();
    for line in text.lines() {
        if !line.contains("dg-options") && !line.contains("dg-additional-options") {
            continue;
        }
        let Some(quote_start) = line.find('"') else {
            continue;
        };
        let rest = &line[quote_start + 1..];
        let Some(quote_len) = rest.find('"') else {
            continue;
        };
        let quoted = &rest[..quote_len];
        let after = &rest[quote_len + 1..];
        if after.contains("target") && !dg_target_clause_applies_for_target(after, triple) {
            continue;
        }
        flags.extend(
            quoted
                .split_whitespace()
                .filter(|flag| is_semantic_dg_flag(flag))
                .map(str::to_string),
        );
    }
    flags
}

fn dg_target_clause_applies_for_target(clause: &str, triple: &str) -> bool {
    let arch = triple.split('-').next().unwrap_or(triple);
    match arch {
        "x86_64" => {
            !clause.contains("ia32")
                && (clause.contains("x86_64") || clause.contains("i?86") || clause.contains("i386"))
        }
        "i686" => clause.contains("ia32") || clause.contains("i?86") || clause.contains("i386"),
        "aarch64" => clause.contains("aarch64"),
        "armv7" => clause.contains("arm"),
        _ => false,
    }
}

fn is_semantic_dg_flag(flag: &str) -> bool {
    matches!(
        flag,
        "-fwrapv"
            | "-fno-strict-overflow"
            | "-fno-strict-aliasing"
            | "-fno-trapping-math"
            | "-ffast-math"
            | "-fshort-enums"
            | "-fgnu89-inline"
            | "-fexceptions"
            | "-frounding-math"
            | "-trigraphs"
            | "-ansi"
            | "-fno-common"
            | "-mno-mmx"
            | "-mgeneral-regs-only"
            | "-fsignaling-nans"
            | "-pthread"
            | "-fms-extensions"
            | "-fasm-blocks"
            | "--flavor=msvc"
    ) || flag.starts_with("-std=")
        || flag.starts_with("-D")
        || flag.starts_with("-ffixed-")
        || flag.starts_with("-finput-charset=")
}

fn glob_match(pattern: &str, text: &str) -> bool {
    fn helper(pattern: &[u8], text: &[u8]) -> bool {
        match pattern.first() {
            None => text.is_empty(),
            Some(b'*') => (0..=text.len()).any(|i| helper(&pattern[1..], &text[i..])),
            Some(b'?') => !text.is_empty() && helper(&pattern[1..], &text[1..]),
            Some(c) => text.first() == Some(c) && helper(&pattern[1..], &text[1..]),
        }
    }
    helper(pattern.as_bytes(), text.as_bytes())
}

fn target_clause_matches(text: &str, triple: &str) -> bool {
    let Some(target_idx) = text.find("target") else {
        return true;
    };
    let rest = text[target_idx + "target".len()..].trim_start();
    let (negated, patterns) = if let Some(rest) = rest.strip_prefix('{') {
        let inner = rest.split('}').next().unwrap_or(rest);
        (true, inner.trim().trim_start_matches('!').trim())
    } else {
        (false, rest.split('}').next().unwrap_or(rest))
    };
    let any_match = patterns
        .split_whitespace()
        .any(|pattern| glob_match(pattern, triple));
    if negated { !any_match } else { any_match }
}

fn fixture_dg_directive_flags(path: &Path, directive: &str, target: &str) -> Vec<String> {
    let Ok(text) = std::fs::read_to_string(path) else {
        return Vec::new();
    };
    let mut flags = Vec::new();
    for line in text.lines() {
        if !line.contains(directive) {
            continue;
        }
        let Some(quote_start) = line.find('"') else {
            continue;
        };
        let rest = &line[quote_start + 1..];
        let Some(quote_len) = rest.find('"') else {
            continue;
        };
        let quoted = &rest[..quote_len];
        let after = &rest[quote_len + 1..];
        if after.contains("target") && !target_clause_matches(after, target) {
            continue;
        }
        flags.extend(quoted.split_whitespace().map(str::to_string));
    }
    flags
}

pub fn fixture_dg_options(path: &Path) -> Vec<String> {
    fixture_dg_directive_flags(path, "dg-options", DEFAULT_TEST_TARGET)
}

pub fn fixture_dg_additional_options(path: &Path) -> Vec<String> {
    fixture_dg_directive_flags(path, "dg-additional-options", DEFAULT_TEST_TARGET)
}

fn hash_files_beside(dir: &Path, hasher: &mut std::hash::DefaultHasher) {
    use std::hash::Hash;
    let Ok(entries) = std::fs::read_dir(dir) else {
        return;
    };
    let mut paths: Vec<PathBuf> = entries.flatten().map(|entry| entry.path()).collect();
    paths.sort();
    for path in paths {
        if path.is_dir() {
            hash_files_beside(&path, hasher);
        } else if path.extension().is_none_or(|ext| ext != "c") {
            path.hash(hasher);
            std::fs::read(&path).unwrap_or_default().hash(hasher);
        }
    }
}

fn local_inputs_hash(dir: &Path) -> u64 {
    use std::hash::Hasher;
    static HASHES: std::sync::Mutex<BTreeMap<PathBuf, u64>> =
        std::sync::Mutex::new(BTreeMap::new());
    if let Some(hash) = HASHES.lock().unwrap().get(dir) {
        return *hash;
    }
    let mut hasher = std::hash::DefaultHasher::new();
    hash_files_beside(dir, &mut hasher);
    let hash = hasher.finish();
    HASHES.lock().unwrap().insert(dir.to_path_buf(), hash);
    hash
}

pub fn fixture_environment(c_src: &Path) -> Vec<(String, String)> {
    std::fs::read_to_string(c_src)
        .unwrap_or_default()
        .lines()
        .filter_map(|line| line.trim().strip_prefix("// SLATE-ENV:"))
        .filter_map(|assignment| {
            let (key, value) = assignment.trim().split_once('=')?;
            Some((key.to_string(), value.to_string()))
        })
        .collect()
}

fn hash_all_files(dir: &Path, hasher: &mut std::hash::DefaultHasher) {
    use std::hash::Hash;
    let Ok(entries) = std::fs::read_dir(dir) else {
        return;
    };
    let mut paths: Vec<PathBuf> = entries.flatten().map(|entry| entry.path()).collect();
    paths.sort();
    for path in paths {
        if path.is_dir() {
            hash_all_files(&path, hasher);
        } else if path.is_file() {
            path.hash(hasher);
            std::fs::read(&path).unwrap_or_default().hash(hasher);
        }
    }
}

pub fn project_translation_key(dir: &Path, tag: &str, extra_args: &[String]) -> Option<String> {
    use std::hash::{Hash, Hasher};
    let binary = std::fs::metadata(env!("CARGO_BIN_EXE_slate")).ok()?;
    let mut hasher = std::hash::DefaultHasher::new();
    1u32.hash(&mut hasher);
    binary.len().hash(&mut hasher);
    binary.modified().ok()?.hash(&mut hasher);
    slate_parser::sysroot::root().hash(&mut hasher);
    tag.hash(&mut hasher);
    extra_args.hash(&mut hasher);
    dir.hash(&mut hasher);
    hash_all_files(dir, &mut hasher);
    Some(format!("{:016x}", hasher.finish()))
}

pub fn sources_translation_key(
    base_dir: &Path,
    sources: &[PathBuf],
    tag: &str,
    extra_args: &[String],
) -> Option<String> {
    use std::hash::{Hash, Hasher};
    let binary = std::fs::metadata(env!("CARGO_BIN_EXE_slate")).ok()?;
    let mut hasher = std::hash::DefaultHasher::new();
    1u32.hash(&mut hasher);
    binary.len().hash(&mut hasher);
    binary.modified().ok()?.hash(&mut hasher);
    slate_parser::sysroot::root().hash(&mut hasher);
    tag.hash(&mut hasher);
    extra_args.hash(&mut hasher);
    for source in sources {
        source.hash(&mut hasher);
        std::fs::read(source).ok()?.hash(&mut hasher);
    }
    local_inputs_hash(base_dir).hash(&mut hasher);
    Some(format!("{:016x}", hasher.finish()))
}

pub fn translation_key(c_src: &Path, extra_args: &[String]) -> Option<String> {
    use std::hash::{Hash, Hasher};
    let binary = std::fs::metadata(env!("CARGO_BIN_EXE_slate")).ok()?;
    let mut hasher = std::hash::DefaultHasher::new();
    binary.len().hash(&mut hasher);
    binary.modified().ok()?.hash(&mut hasher);
    slate_parser::sysroot::root().hash(&mut hasher);
    extra_args.hash(&mut hasher);
    c_src.hash(&mut hasher);
    std::fs::read(c_src).ok()?.hash(&mut hasher);
    local_inputs_hash(c_src.parent()?).hash(&mut hasher);
    Some(format!("{:016x}", hasher.finish()))
}

pub fn translate_slate(c_src: &Path, rs_out: &Path, extra_args: &[String]) -> Result<(), String> {
    let key_path = PathBuf::from(format!("{}.translate-key", rs_out.display()));
    let key = translation_key(c_src, extra_args);
    if rs_out.is_file()
        && key
            .as_ref()
            .is_some_and(|key| std::fs::read_to_string(&key_path).is_ok_and(|old| old == *key))
    {
        return Ok(());
    }
    let _ = std::fs::remove_file(&key_path);
    let o = Command::new(env!("CARGO_BIN_EXE_slate"))
        .env("SLATE_SYSROOTS", slate_parser::sysroot::root())
        .envs(fixture_environment(c_src))
        .args(["translate", "-std=c23"])
        .args(extra_args)
        .arg(c_src)
        .output()
        .map_err(|e| format!("spawn slate translate: {e}"))?;
    if !o.status.success() {
        let stderr = String::from_utf8_lossy(&o.stderr);
        assert!(
            !stderr.contains("invalid slate-parser IR"),
            "{}: {stderr}",
            c_src.display()
        );
        return Err(format!("slate translate failed ({}):\n{stderr}", o.status));
    }
    write_if_changed(rs_out, &o.stdout).map_err(|e| format!("write {}: {e}", rs_out.display()))?;
    if let Some(key) = key {
        std::fs::write(&key_path, key).map_err(|e| format!("write {}: {e}", key_path.display()))?;
    }
    Ok(())
}

pub fn translation_target(extra_args: &[String]) -> String {
    extra_args
        .iter()
        .find_map(|arg| arg.strip_prefix("-target="))
        .unwrap_or(env!("SLATE_BUILD_TARGET"))
        .to_string()
}

fn runtime_ok_marker(rs_src: &Path) -> PathBuf {
    let name = rs_src
        .file_name()
        .and_then(|name| name.to_str())
        .unwrap_or_default();
    let stem = name.strip_suffix(".generated.rs").unwrap_or(name);
    rs_src.with_file_name(format!("{stem}.runtime-ok"))
}

fn filecheck_case(case: &Case, target: &str) -> Result<(), String> {
    let fixture =
        std::fs::read(&case.c_src).map_err(|e| format!("read {}: {e}", case.c_src.display()))?;
    let generated =
        std::fs::read(&case.rs_src).map_err(|e| format!("read {}: {e}", case.rs_src.display()))?;
    filecheck::check_generated_rust(
        &case.c_src,
        &String::from_utf8_lossy(&fixture),
        &String::from_utf8_lossy(&generated),
        target,
        &case.rs_src.with_file_name("filecheck").join(&case.name),
    )
}

pub fn is_filecheck_failure(error: &str) -> bool {
    error.starts_with("FileCheck failed")
}

fn is_runtime_mismatch(error: &str) -> bool {
    error.starts_with("exit code differs")
        || error.starts_with("stdout differs")
        || error.starts_with("stderr differs")
}

pub fn first_barrier(error: &str) -> (&'static str, &str) {
    let error = error.strip_prefix("translate failed: ").unwrap_or(error);
    let detail = error
        .lines()
        .map(str::trim)
        .find(|line| line.starts_with("error"))
        .unwrap_or_else(|| error.lines().next().unwrap_or_default());
    if detail.contains("unsupported slate-parser IR") {
        let help = error
            .lines()
            .map(str::trim)
            .find_map(|line| line.strip_prefix("help: "))
            .unwrap_or(detail);
        return ("unsupported lowering", help);
    }
    let class = if error.starts_with("Rust batch build failed") {
        "rustc"
    } else if is_runtime_mismatch(error) {
        "runtime mismatch"
    } else if error.starts_with("slate translate failed") || detail.starts_with("error") {
        "parse/sema"
    } else {
        "harness"
    };
    (class, detail)
}

pub fn print_triage(prefix: &str, results: &[(String, Result<(), String>)]) {
    for (name, result) in results {
        match result {
            Ok(()) => println!("PASS {prefix}{name}"),
            Err(error) => {
                let (class, detail) = first_barrier(error);
                println!("FAIL {prefix}{name} [{class}] {detail}");
            }
        }
    }
}

pub fn failure_report(failures: &[(String, String)], filecheck_fixtures: &[PathBuf]) -> String {
    let mut details = Vec::new();
    let mut runtime_failures = Vec::new();
    let mut filecheck_failures = Vec::new();
    let mut other_failures = Vec::new();
    for (name, error) in failures {
        details.push(format!("[{name}] {error}"));
        let names = if is_filecheck_failure(error) {
            &mut filecheck_failures
        } else if is_runtime_mismatch(error)
            || ["run ", "wait ", "open stdin for ", "write stdin for "]
                .iter()
                .any(|prefix| error.starts_with(prefix))
        {
            &mut runtime_failures
        } else {
            &mut other_failures
        };
        names.push(name.as_str());
    }
    let mut report = format!(
        "{}\n\n{} failing fixtures",
        details.join("\n\n"),
        failures.len()
    );
    for (label, names) in [
        ("Runtime failures", runtime_failures),
        ("Other failures", other_failures),
        ("FileCheck failures", filecheck_failures),
    ] {
        if !names.is_empty() {
            report.push_str(&format!("\n{label} ({}): {}", names.len(), names.join(" ")));
        }
    }
    if !filecheck_fixtures.is_empty() {
        let paths: BTreeSet<_> = filecheck_fixtures.iter().collect();
        let args = shlex::try_join(
            paths
                .into_iter()
                .map(|path| path.to_str().expect("fixture path must be UTF-8")),
        )
        .expect("quote fixture paths");
        report.push_str(&format!(
            "\n\nTo regenerate checks for the FileCheck failures, run from the workspace root:\n  python3 crates/slate/tools/update_filecheck.py {args}"
        ));
    }
    report
}

pub fn mutation_fixture_flags(path: &Path, target: &str) -> Vec<String> {
    let mut flags = fixture_dg_directive_flags(path, "dg-options", target);
    flags.extend(fixture_dg_directive_flags(
        path,
        "dg-additional-options",
        target,
    ));
    flags
}
