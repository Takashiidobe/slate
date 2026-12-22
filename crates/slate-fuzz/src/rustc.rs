use crate::pack::{Built, Failure, Outcome};
use slate_cargo_toml as cargo_toml;
use std::collections::BTreeSet;
use std::ffi::OsString;
use std::path::{Path, PathBuf};
use std::process::{Command, Output, Stdio};
use std::sync::atomic::{AtomicUsize, Ordering};
use std::time::{Duration, Instant};

const VENDORED: &[&str] = &[
    "aligned",
    "bitfields",
    "bitfields-impl",
    "bitint",
    "libc",
    "mach2",
    "num-complex",
    "num-traits",
    "slate-blocks",
    "slate-support",
];

const DIRECT: &[&str] = &[
    "aligned",
    "bitfields",
    "bitint",
    "num-complex",
    "slate-blocks",
    "slate-support",
];

struct Toolchain {
    build_mode: Emit,
    linker: Option<String>,
    link_args: &'static [&'static str],
    cc: String,
    cc_args: &'static [&'static str],
    ar: &'static str,
    env: Vec<(&'static str, OsString)>,
    runner: Runner,
}

enum Runner {
    Native,
    Qemu(&'static str, PathBuf),
    Darling(Darling),
    Wine,
    BuildOnly,
}

struct Darling {
    sdk: PathBuf,
    arm64: Option<Arm64Emulator>,
}

struct Arm64Emulator {
    command: OsString,
    loader: PathBuf,
}

fn arm64_emulator() -> Option<Arm64Emulator> {
    let command = std::env::var_os("DARLING_EMULATOR_ARM64")
        .or_else(|| std::env::var_os("SLATE_DARLING_QEMU"))
        .or_else(|| {
            (Path::new("/usr/bin/qemu-aarch64").is_file()
                && Path::new("/usr/aarch64-linux-gnu/lib/ld-linux-aarch64.so.1").is_file())
            .then(|| OsString::from("/usr/bin/qemu-aarch64 -L /usr/aarch64-linux-gnu"))
        })?;
    let status = Command::new("darling")
        .args(["status", "--json"])
        .output()
        .ok()?;
    let info: serde_json::Value = serde_json::from_slice(&status.stdout).ok()?;
    let adjacent = info["darling"]["install_prefix"]
        .as_str()
        .and_then(|prefix| Path::new(prefix).parent());
    let loader = std::env::var_os("DARLING_EMULATOR_ARM64_LOADER")
        .map(PathBuf::from)
        .or_else(|| {
            adjacent
                .into_iter()
                .map(PathBuf::from)
                .chain(std::env::home_dir().map(|home| home.join(".local/opt")))
                .chain([PathBuf::from("/opt")])
                .map(|dir| dir.join("darling-arm64/libexec/darling/bin/mldr"))
                .find(|path| path.is_file())
        })?;
    info["image"]["slices"]
        .as_array()?
        .iter()
        .any(|arch| arch == "arm64")
        .then_some(Arm64Emulator { command, loader })
}

fn darling_sdk(triple: &str) -> Option<PathBuf> {
    let path = std::env::var_os("PATH")?;
    if !std::env::split_paths(&path).any(|dir| dir.join("darling").is_file()) {
        return None;
    }
    let sdk = std::env::var_os("SDKROOT").map(PathBuf::from).or_else(|| {
        let data = std::env::var_os("XDG_DATA_HOME")
            .map(PathBuf::from)
            .or_else(|| std::env::home_dir().map(|home| home.join(".local/share")))?;
        Some(data.join("slate/sysroots").join(triple).join("SDK"))
    })?;
    sdk.join("usr/lib/libSystem.tbd").is_file().then_some(sdk)
}

fn darling_toolchain(triple: &str) -> Option<Toolchain> {
    let (link_args, arm64) = match triple {
        "x86_64-apple-darwin" => (&["--target=x86_64-apple-darwin", "-fuse-ld=lld"], None),
        "aarch64-apple-darwin" => (
            &["--target=arm64-apple-darwin", "-fuse-ld=lld"],
            Some(arm64_emulator()?),
        ),
        _ => return None,
    };
    let sdk = darling_sdk(triple)?;
    let clang = std::env::var("SLATE_RAW_CLANG").unwrap_or_else(|_| "clang".into());
    Some(Toolchain {
        build_mode: Emit::Build,
        linker: Some(clang.clone()),
        link_args,
        cc: clang,
        cc_args: &link_args[..1],
        ar: "llvm-ar",
        env: Vec::new(),
        runner: Runner::Darling(Darling { sdk, arm64 }),
    })
}

fn msvc_toolchain(arch: &str) -> Result<Toolchain, String> {
    let root = std::env::var_os("MSVC_WINE_ROOT")
        .map(PathBuf::from)
        .or_else(|| std::env::home_dir().map(|home| home.join(".local/share/msvc-wine/opt/msvc")))
        .ok_or("set MSVC_WINE_ROOT to the MSVC installation")?;
    let newest = |dir: PathBuf| {
        std::fs::read_dir(&dir)
            .map_err(|e| format!("read {}: {e}", dir.display()))?
            .filter_map(|entry| entry.ok().map(|e| e.path()))
            .filter(|path| path.is_dir())
            .max()
            .ok_or_else(|| format!("no version directory in {}", dir.display()))
    };
    let tools = newest(root.join("vc/tools/msvc"))?;
    let libs = newest(root.join("kits/10/lib"))?;
    let headers = newest(root.join("kits/10/include"))?;
    let join = |paths: &[PathBuf]| {
        paths
            .iter()
            .map(|p| p.as_os_str())
            .collect::<Vec<_>>()
            .join(std::ffi::OsStr::new(";"))
    };
    let lib = join(&[
        tools.join("lib").join(arch),
        libs.join("um").join(arch),
        libs.join("ucrt").join(arch),
    ]);
    let include = join(&[
        tools.join("include"),
        headers.join("ucrt"),
        headers.join("um"),
        headers.join("shared"),
    ]);
    Ok(Toolchain {
        build_mode: Emit::Build,
        linker: Some("lld-link".into()),
        link_args: &[],
        cc: "clang-cl".into(),
        cc_args: &[],
        ar: "llvm-lib",
        env: vec![("LIB", lib), ("INCLUDE", include)],
        runner: if arch == "arm64" {
            Runner::BuildOnly
        } else {
            Runner::Wine
        },
    })
}

fn toolchain(triple: &str, object_only: bool) -> Result<Toolchain, String> {
    if !object_only && let Some(darling) = darling_toolchain(triple) {
        return Ok(darling);
    }
    match triple {
        "x86_64-pc-windows-msvc" => msvc_toolchain("x64"),
        "i686-pc-windows-msvc" => msvc_toolchain("x86"),
        "aarch64-pc-windows-msvc" => msvc_toolchain("arm64"),
        "x86_64-unknown-linux-gnu" => Ok(Toolchain {
            build_mode: Emit::Build,
            linker: None,
            link_args: &[],
            cc: "clang".into(),
            cc_args: &[],
            ar: "ar",
            env: Vec::new(),
            runner: Runner::Native,
        }),
        "i686-unknown-linux-gnu" => Ok(Toolchain {
            build_mode: Emit::Build,
            linker: Some("clang".into()),
            link_args: &["--target=i686-linux-gnu"],
            cc: "clang".into(),
            cc_args: &["--target=i686-linux-gnu", "-m32"],
            ar: "ar",
            env: Vec::new(),
            runner: Runner::Native,
        }),
        "aarch64-unknown-linux-gnu" => Ok(Toolchain {
            build_mode: Emit::Build,
            linker: Some("aarch64-linux-gnu-gcc".into()),
            link_args: &[],
            cc: "aarch64-linux-gnu-gcc".into(),
            cc_args: &[],
            ar: "aarch64-linux-gnu-ar",
            env: Vec::new(),
            runner: Runner::Qemu("qemu-aarch64-static", "/usr/aarch64-linux-gnu".into()),
        }),
        "armv7-unknown-linux-gnueabihf" => {
            let cc = "arm-linux-gnueabihf-gcc";
            let output = Command::new(cc)
                .arg("-print-sysroot")
                .output()
                .map_err(|e| format!("spawn {cc}: {e}"))?;
            let stdout = String::from_utf8_lossy(&output.stdout);
            let sysroot = stdout.trim();
            if !output.status.success() || sysroot.is_empty() {
                return Err(format!(
                    "{cc} -print-sysroot failed: {}",
                    String::from_utf8_lossy(&output.stderr)
                ));
            }
            let prefix = match sysroot {
                "/" => "/usr/arm-linux-gnueabihf",
                path => path,
            };
            Ok(Toolchain {
                build_mode: Emit::Build,
                linker: Some(cc.into()),
                link_args: &[],
                cc: cc.into(),
                cc_args: &[],
                ar: "llvm-ar",
                env: Vec::new(),
                runner: Runner::Qemu("qemu-arm-static", prefix.into()),
            })
        }
        "aarch64-apple-darwin" | "x86_64-apple-darwin" => Ok(Toolchain {
            build_mode: Emit::Object,
            linker: None,
            link_args: &[],
            cc: "clang".into(),
            cc_args: &[],
            ar: "llvm-ar",
            env: Vec::new(),
            runner: Runner::Native,
        }),
        _ => Err(format!("rustc: no toolchain for {triple}")),
    }
}

#[derive(Clone, Copy, PartialEq, Eq)]
pub enum Emit {
    Check,
    Object,
    Build,
}

pub struct Runtime {
    triple: String,
    toolchain: Toolchain,
    rustc: PathBuf,
    rustc_args: Vec<OsString>,
    empty_shim: String,
}

pub struct Compiled {
    pub output: Output,
    pub binary: Option<PathBuf>,
    source: PathBuf,
}

pub struct RustcError {
    pub line: Option<usize>,
    pub rendered: String,
}

impl Compiled {
    pub fn ok(&self) -> bool {
        self.output.status.success()
    }

    pub fn errors(&self) -> Vec<RustcError> {
        let source = self.source.to_string_lossy();
        let mut errors: Vec<RustcError> = String::from_utf8_lossy(&self.output.stderr)
            .lines()
            .filter_map(|line| serde_json::from_str::<serde_json::Value>(line).ok())
            .filter(|diagnostic| {
                diagnostic["level"]
                    .as_str()
                    .is_some_and(|level| level.starts_with("error"))
                    && !diagnostic["message"]
                        .as_str()
                        .is_some_and(|message| message.starts_with("aborting due to"))
            })
            .map(|diagnostic| RustcError {
                line: source_line(&diagnostic, &source),
                rendered: diagnostic["rendered"]
                    .as_str()
                    .or(diagnostic["message"].as_str())
                    .unwrap_or("")
                    .to_string(),
            })
            .collect();
        if errors.is_empty() {
            errors.push(RustcError {
                line: None,
                rendered: String::from_utf8_lossy(&self.output.stderr).into_owned(),
            });
        }
        errors
    }
}

fn source_line(diagnostic: &serde_json::Value, source: &str) -> Option<usize> {
    let spans = diagnostic["spans"].as_array()?;
    let primary = spans.iter().filter(|span| span["is_primary"] == true);
    let secondary = spans.iter().filter(|span| span["is_primary"] != true);
    primary.chain(secondary).find_map(|span| {
        let mut span = span;
        loop {
            if span["file_name"] == source {
                return span["line_start"].as_u64().map(|line| line as usize);
            }
            span = span.get("expansion")?.get("span")?;
        }
    })
}

fn write_if_changed(path: &Path, contents: &[u8]) -> Result<(), String> {
    if std::fs::read(path).is_ok_and(|current| current == contents) {
        return Ok(());
    }
    if let Some(parent) = path.parent() {
        std::fs::create_dir_all(parent).map_err(|e| format!("create {}: {e}", parent.display()))?;
    }
    std::fs::write(path, contents).map_err(|e| format!("write {}: {e}", path.display()))
}

fn vendor_crate(name: &str, dest: &Path) -> Result<PathBuf, String> {
    let source = crate::workspace().join("crates/slate/vendor").join(name);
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
    lib.insert(
        "path".into(),
        toml::Value::String(source.join("src/lib.rs").display().to_string()),
    );
    let dest = dest.join(name);
    let manifest = toml::to_string(&manifest).map_err(|e| format!("serialize {name}: {e}"))?;
    write_if_changed(&dest.join("Cargo.toml"), manifest.as_bytes())?;
    {
        let extra = "build.rs";
        if let Ok(contents) = std::fs::read(source.join(extra)) {
            write_if_changed(&dest.join(extra), &contents)?;
        }
    }
    if let Ok(entries) = std::fs::read_dir(source.join("c")) {
        for entry in entries {
            let path = entry.map_err(|e| format!("read {name}/c: {e}"))?.path();
            let contents =
                std::fs::read(&path).map_err(|e| format!("read {}: {e}", path.display()))?;
            write_if_changed(&dest.join("c").join(path.file_name().unwrap()), &contents)?;
        }
    }
    Ok(dest)
}

fn runtime_manifest(vendor: &Path, debug_assertions: bool) -> Result<String, String> {
    let mut manifest =
        cargo_toml::Manifest::new("fuzz_runtime", "0.0.0", cargo_toml::Edition::E2024);
    manifest.workspace = Some(cargo_toml::Workspace {});
    for name in DIRECT {
        let mut dependency = cargo_toml::Dependency::path(vendor.join(name));
        if *name == "num-complex" {
            dependency = dependency.without_default_features();
        }
        manifest.dependencies.insert(name.to_string(), dependency);
    }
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
    manifest
        .to_toml()
        .map_err(|e| format!("serialize runtime manifest: {e}"))
}

impl Runtime {
    pub fn prepare(
        triple: &str,
        debug_assertions: bool,
        object_only: bool,
    ) -> Result<Self, String> {
        let mut toolchain = toolchain(triple, object_only)?;
        if object_only {
            toolchain.build_mode = Emit::Object;
        }
        let root = crate::workspace()
            .join("target/test-cache/fuzz-runtime")
            .join(if debug_assertions {
                format!("{triple}-debug-assertions")
            } else {
                triple.to_string()
            });
        let vendor = root.join("vendor");
        for name in VENDORED {
            vendor_crate(name, &vendor)?;
        }
        let project = root.join("runtime");
        write_if_changed(
            &project.join("Cargo.toml"),
            runtime_manifest(&vendor, debug_assertions)?.as_bytes(),
        )?;
        write_if_changed(&project.join("src/lib.rs"), b"")?;
        let mut cargo = Command::new(std::env::var("SLATE_CARGO").unwrap_or("cargo".into()));
        cargo
            .args([
                "build",
                "--quiet",
                "--message-format=json",
                "--manifest-path",
            ])
            .arg(project.join("Cargo.toml"))
            .arg("--target-dir")
            .arg(root.join("target"))
            .arg("--target")
            .arg(triple)
            .envs(toolchain.env.iter().cloned())
            .env_remove("CARGO_INCREMENTAL");
        if let Some(linker) = &toolchain.linker {
            let env = triple.replace('-', "_");
            if triple.ends_with("-windows-msvc") {
                cargo.env(format!("AR_{env}"), toolchain.ar);
            }
            cargo
                .env(
                    format!("CARGO_TARGET_{}_LINKER", env.to_uppercase()),
                    linker,
                )
                .env(format!("CC_{env}"), &toolchain.cc);
        }
        let output = cargo.output().map_err(|e| format!("spawn cargo: {e}"))?;
        if !output.status.success() {
            return Err(format!(
                "build runtime for {triple}:\n{}",
                String::from_utf8_lossy(&output.stderr)
            ));
        }
        let rustc_args = rustc_args(&output.stdout, &toolchain, triple, debug_assertions)?;
        let runtime = Self {
            rustc: toolchain_rustc()?,
            triple: triple.to_string(),
            toolchain,
            rustc_args,
            empty_shim: c2rust::frontend::c_shim::render_shim_c_source_for_names(&BTreeSet::new()),
        };
        if runtime.can_run()
            && matches!(runtime.toolchain.runner, Runner::Darling(_) | Runner::Wine)
        {
            runtime
                .probe_runner()
                .map_err(|e| format!("{triple} runner setup failed: {e}"))?;
        }
        Ok(runtime)
    }

    fn probe_runner(&self) -> Result<(), String> {
        let dir = tempfile::tempdir().map_err(|e| e.to_string())?;
        let source = r#"fn main() { println!("{}", std::env::args().nth(1).unwrap()); }"#;
        let probe = self.compile(Emit::Build, source, &[], dir.path(), "probe")?;
        if !probe.ok() {
            return Err(String::from_utf8_lossy(&probe.output.stderr).into_owned());
        }
        let output = self
            .run(
                probe.binary.as_ref().unwrap(),
                &["slate".into()],
                Duration::from_secs(15),
            )?
            .ok_or("probe timed out")?;
        if !output.status.success() || output.stdout != b"slate\n" {
            return Err(format!(
                "probe exited {}: {}",
                output.status,
                String::from_utf8_lossy(&output.stderr)
            ));
        }
        Ok(())
    }

    pub fn can_run(&self) -> bool {
        self.build_mode() == Emit::Build && !matches!(self.toolchain.runner, Runner::BuildOnly)
    }

    pub fn build_mode(&self) -> Emit {
        self.toolchain.build_mode
    }

    pub fn compile(
        &self,
        emit: Emit,
        source: &str,
        rustflags: &[String],
        dir: &Path,
        name: &str,
    ) -> Result<Compiled, String> {
        let source_path = dir.join(format!("{name}.rs"));
        std::fs::write(&source_path, source)
            .map_err(|e| format!("write {}: {e}", source_path.display()))?;
        let crate_name = name.replace(|c: char| !c.is_ascii_alphanumeric(), "_");
        let mut rustc = Command::new(&self.rustc);
        if let Runner::Darling(darling) = &self.toolchain.runner {
            rustc.env("SDKROOT", &darling.sdk);
        }
        rustc
            .envs(self.toolchain.env.iter().cloned())
            .args(&self.rustc_args)
            .args(rustflags)
            .arg("--error-format=json")
            .arg("--crate-name")
            .arg(&crate_name);
        let binary = match emit {
            Emit::Check => {
                rustc
                    .arg("--emit=metadata")
                    .arg("-o")
                    .arg(dir.join(format!("{name}.rmeta")));
                None
            }
            Emit::Object => {
                rustc
                    .arg("--emit=obj")
                    .arg("-o")
                    .arg(dir.join(format!("{name}.o")));
                None
            }
            Emit::Build => {
                if let Some(library) = self.shim(source, dir, name, &crate_name)? {
                    let mut search = OsString::from("-Lnative=");
                    search.push(dir);
                    rustc.arg(search).arg(format!("-lstatic={library}"));
                    if self.triple.contains("-linux-") {
                        rustc.arg("-Clink-arg=-Wl,-z,nostart-stop-gc");
                    }
                }
                let binary = if self.triple.ends_with("-windows-msvc") {
                    dir.join(format!("{name}.exe"))
                } else {
                    dir.join(name)
                };
                rustc.arg("-o").arg(&binary);
                Some(binary)
            }
        };
        let output = rustc
            .arg(&source_path)
            .output()
            .map_err(|e| format!("spawn rustc: {e}"))?;
        Ok(Compiled {
            output,
            binary,
            source: source_path,
        })
    }

    fn shim(
        &self,
        source: &str,
        dir: &Path,
        name: &str,
        crate_name: &str,
    ) -> Result<Option<String>, String> {
        let shim = c2rust::frontend::c_shim::render_shim_c_source_for_names(&shim_names(source));
        if shim == self.empty_shim {
            return Ok(None);
        }
        let c = dir.join(format!("{name}.shim.c"));
        let object = dir.join(format!("{name}.shim.o"));
        std::fs::write(&c, shim).map_err(|e| format!("write {}: {e}", c.display()))?;
        let mut cc = Command::new(&self.toolchain.cc);
        if let Runner::Darling(darling) = &self.toolchain.runner {
            cc.arg("-isysroot").arg(&darling.sdk);
        }
        let msvc = self.triple.ends_with("-windows-msvc");
        if msvc {
            cc.envs(self.toolchain.env.iter().cloned())
                .arg(format!("--target={}", self.triple))
                .args(["/c", "/Od", "/MD"])
                .arg(&c)
                .arg(format!("/Fo{}", object.display()));
        } else {
            cc.args(self.toolchain.cc_args)
                .args([
                    "-c",
                    "-O0",
                    "-fPIC",
                    "-ffunction-sections",
                    "-fdata-sections",
                ])
                .arg(&c)
                .arg("-o")
                .arg(&object);
        }
        let output = cc
            .output()
            .map_err(|e| format!("spawn {}: {e}", self.toolchain.cc))?;
        if !output.status.success() {
            return Err(format!(
                "compile {}:\n{}",
                c.display(),
                String::from_utf8_lossy(&output.stderr)
            ));
        }
        let library = format!("{crate_name}_shim");
        let archive = dir.join(if msvc {
            format!("{library}.lib")
        } else {
            format!("lib{library}.a")
        });
        let _ = std::fs::remove_file(&archive);
        let mut ar = Command::new(self.toolchain.ar);
        if msvc {
            ar.arg(format!("/out:{}", archive.display()));
        } else {
            ar.arg("crs").arg(&archive);
        }
        let output = ar
            .arg(&object)
            .output()
            .map_err(|e| format!("spawn {}: {e}", self.toolchain.ar))?;
        if !output.status.success() {
            return Err(format!(
                "archive {}:\n{}",
                object.display(),
                String::from_utf8_lossy(&output.stderr)
            ));
        }
        Ok(Some(library))
    }

    pub fn run_cases(
        &self,
        binary: &Path,
        args: &[String],
        timeout: Duration,
    ) -> Result<Option<Output>, String> {
        if matches!(
            &self.toolchain.runner,
            Runner::Darling(Darling { arm64: Some(_), .. }) | Runner::Wine
        ) {
            // large batches exceed Windows argv limits or break arm64 dyld under QEMU.
            use std::io::{Seek, Write};
            let mut input = tempfile::tempfile().map_err(|e| e.to_string())?;
            input
                .write_all(args.join(" ").as_bytes())
                .and_then(|_| input.rewind())
                .map_err(|e| format!("write case inputs: {e}"))?;
            return self.run_with_input(binary, &["stdin".into()], timeout, input.into());
        }
        self.run(binary, args, timeout)
    }

    pub fn run(
        &self,
        binary: &Path,
        args: &[String],
        timeout: Duration,
    ) -> Result<Option<Output>, String> {
        self.run_with_input(binary, args, timeout, Stdio::null())
    }

    fn run_with_input(
        &self,
        binary: &Path,
        args: &[String],
        timeout: Duration,
        stdin: Stdio,
    ) -> Result<Option<Output>, String> {
        let mut command = match &self.toolchain.runner {
            Runner::Qemu(runner, prefix) => {
                let mut command = Command::new(runner);
                command.arg("-L").arg(prefix).arg(binary);
                command
            }
            Runner::Native => Command::new(binary),
            Runner::Wine => {
                let mut command = Command::new("wine");
                command
                    .env("WINEDEBUG", "-all")
                    .arg(binary.canonicalize().map_err(|e| e.to_string())?);
                command
            }
            Runner::BuildOnly => return Err(format!("cannot run {}", self.triple)),
            Runner::Darling(darling) => {
                let path = binary
                    .canonicalize()
                    .map_err(|e| format!("{}: {e}", binary.display()))?;
                let mut command = Command::new("darling");
                if let Some(arm) = &darling.arm64 {
                    command
                        .env("DARLING_EMULATOR_ARM64", &arm.command)
                        .env("DARLING_EMULATOR_ARM64_LOADER", &arm.loader);
                }
                // killing the host launcher can leave the guest running.
                command
                    .env("LC_ALL", "C")
                    .args([
                        "shell",
                        "/usr/bin/perl",
                        "-e",
                        "alarm shift; exec {$ARGV[0]} @ARGV or die $!",
                    ])
                    .arg(timeout.as_secs().max(1).to_string())
                    .arg(Path::new("/Volumes/SystemRoot").join(path.strip_prefix("/").unwrap()));
                command
            }
        };
        command.args(args);
        if let Some(dir) = binary.parent() {
            command.current_dir(dir);
        }
        let mut child = command
            .stdin(stdin)
            .stdout(Stdio::piped())
            .stderr(Stdio::piped())
            .spawn()
            .map_err(|e| format!("spawn {}: {e}", binary.display()))?;
        // a cold Wine prefix can take longer than the solo case timeout.
        let timeout = if matches!(self.toolchain.runner, Runner::Wine) {
            timeout.max(Duration::from_secs(15))
        } else {
            timeout
        };
        let deadline = Instant::now() + timeout;
        let kill_at = if matches!(self.toolchain.runner, Runner::Darling(_)) {
            // allow the guest alarm to fire before stopping the launcher.
            deadline + Duration::from_secs(2)
        } else {
            deadline
        };
        loop {
            if let Some(status) = child
                .try_wait()
                .map_err(|e| format!("wait {}: {e}", binary.display()))?
            {
                if !status.success() && Instant::now() >= deadline {
                    return Ok(None);
                }
                return child
                    .wait_with_output()
                    .map(Some)
                    .map_err(|e| format!("read {}: {e}", binary.display()));
            }
            if Instant::now() >= kill_at {
                child
                    .kill()
                    .map_err(|e| format!("kill {}: {e}", binary.display()))?;
                let _ = child.wait();
                return Ok(None);
            }
            std::thread::sleep(Duration::from_millis(1));
        }
    }
}

#[test]
#[ignore = "requires Darling, the macOS SDK and the x86_64 Darwin Rust target"]
fn darling_execution() {
    check_darling_execution("x86_64-apple-darwin");
}

#[test]
#[ignore = "requires ARM64 Darling, QEMU, the macOS SDK and the AArch64 Darwin Rust target"]
fn darling_arm64_execution() {
    check_darling_execution("aarch64-apple-darwin");
}

#[cfg(test)]
fn check_darling_execution(triple: &str) {
    let runtime = Runtime::prepare(triple, false, false).unwrap();
    assert!(matches!(runtime.toolchain.runner, Runner::Darling(_)));
    let dir = tempfile::tempdir().unwrap();
    let source = r#"fn main() {
        if let Some(arg) = std::env::args().nth(1) {
            println!("{arg}");
            std::process::exit(7);
        }
        std::thread::sleep(std::time::Duration::from_secs(10));
    }"#;
    let compiled = runtime
        .compile(Emit::Build, source, &[], dir.path(), "test_cli")
        .unwrap();
    let binary = compiled.binary.unwrap();
    let output = runtime
        .run(&binary, &["two words".into()], Duration::from_secs(5))
        .unwrap()
        .unwrap();
    assert_eq!(output.status.code(), Some(7));
    assert_eq!(output.stdout, b"two words\n");
    assert!(
        runtime
            .run(&binary, &[], Duration::from_secs(1))
            .unwrap()
            .is_none()
    );
}

// the rustup proxy adds ~15 ms to every rustc call
fn toolchain_rustc() -> Result<PathBuf, String> {
    let output = Command::new("rustc")
        .args(["--print", "sysroot"])
        .output()
        .map_err(|e| format!("spawn rustc: {e}"))?;
    let sysroot = String::from_utf8_lossy(&output.stdout);
    let rustc = Path::new(sysroot.trim()).join("bin/rustc");
    if !output.status.success() || !rustc.exists() {
        return Err(format!(
            "rustc --print sysroot gave no rustc: {}",
            sysroot.trim()
        ));
    }
    Ok(rustc)
}

fn shim_names(source: &str) -> BTreeSet<String> {
    let mut names = BTreeSet::new();
    let mut rest = source;
    while let Some(start) = rest.find("__slate_") {
        let token = &rest[start..];
        let end = token
            .find(|c: char| !(c.is_ascii_alphanumeric() || c == '_'))
            .unwrap_or(token.len());
        names.insert(token[..end].to_string());
        rest = &token[end.max(1)..];
    }
    names
}

fn rustc_args(
    cargo_json: &[u8],
    toolchain: &Toolchain,
    triple: &str,
    debug_assertions: bool,
) -> Result<Vec<OsString>, String> {
    let mut search = BTreeSet::new();
    let mut externs = Vec::new();
    for line in cargo_json
        .split(|&b| b == b'\n')
        .filter(|line| !line.is_empty())
    {
        let message: serde_json::Value =
            serde_json::from_slice(line).map_err(|e| format!("parse cargo message: {e}"))?;
        if message["reason"] != "compiler-artifact" {
            continue;
        }
        let package = message["package_id"].as_str().unwrap_or_default();
        let crate_name = message["target"]["name"].as_str().unwrap_or_default();
        let direct = DIRECT.iter().any(|name| {
            name.replace('-', "_") == crate_name && package.contains(&format!("/vendor/{name}"))
        });
        for file in message["filenames"].as_array().into_iter().flatten() {
            let Some(file) = file.as_str().map(PathBuf::from) else {
                continue;
            };
            if !matches!(
                file.extension().and_then(|ext| ext.to_str()),
                Some("rlib" | "rmeta" | "so")
            ) {
                continue;
            }
            if let Some(parent) = file.parent() {
                search.insert(parent.to_path_buf());
            }
            if direct {
                externs.push((crate_name.to_string(), file));
            }
        }
    }
    for name in DIRECT {
        let name = name.replace('-', "_");
        if !externs.iter().any(|(crate_name, _)| *crate_name == name) {
            return Err(format!("runtime build produced no artifact for {name}"));
        }
    }
    let mut args: Vec<OsString> = [
        "--edition=2024",
        "--crate-type=bin",
        "-Copt-level=0",
        "-Cdebuginfo=0",
        "-Coverflow-checks=off",
        "-Cpanic=unwind",
        "-Ccodegen-units=1",
    ]
    .into_iter()
    .map(OsString::from)
    .collect();
    args.push(
        format!(
            "-Cdebug-assertions={}",
            if debug_assertions { "on" } else { "off" }
        )
        .into(),
    );
    if debug_assertions {
        args.push("-Zub-checks=no".into());
    }
    args.push(format!("--target={triple}").into());
    if let Some(linker) = &toolchain.linker {
        args.push(format!("-Clinker={linker}").into());
    }
    for arg in toolchain.link_args {
        args.push(format!("-Clink-arg={arg}").into());
    }
    for dir in search {
        let mut arg = OsString::from("-Ldependency=");
        arg.push(dir);
        args.push(arg);
    }
    for (name, file) in externs {
        let mut arg = OsString::from(format!("--extern={name}="));
        arg.push(file);
        args.push(arg);
    }
    Ok(args)
}

enum Unit {
    Single {
        name: String,
        source: String,
    },
    Packed {
        name: String,
        batch: crate::pack::Batch,
    },
}

impl Unit {
    fn cases(&self) -> usize {
        match self {
            Unit::Single { .. } => 1,
            Unit::Packed { batch, .. } => batch.cases.len(),
        }
    }

    fn compile(&self, runtime: &Runtime, emit: Emit, dir: &Path) -> Result<Outcome, String> {
        let (name, source) = match self {
            Unit::Packed { name, batch } => {
                return crate::pack::build(runtime, emit, batch, dir, name);
            }
            Unit::Single { name, source } => (name, source),
        };
        let compiled = runtime.compile(emit, source, &[], dir, name)?;
        let mut outcome = Outcome {
            compiles: 1,
            ..Outcome::default()
        };
        if compiled.ok() {
            outcome.built.push(Built {
                names: vec![name.clone()],
                binary: compiled.binary,
                dispatched: false,
            });
        } else {
            outcome.failures.push(Failure {
                name: name.clone(),
                error: compiled.errors().swap_remove(0).rendered,
            });
        }
        Ok(outcome)
    }
}

fn dg_options(path: &Path) -> Vec<String> {
    let source = std::fs::read_to_string(path).unwrap_or_default();
    source
        .lines()
        .filter_map(|line| {
            let rest = line
                .split_once("{ dg-options \"")
                .or_else(|| line.split_once("{ dg-additional-options \""))?
                .1;
            Some(rest.split_once('"')?.0)
        })
        .flat_map(|flags| shlex::split(flags).unwrap_or_default())
        .collect()
}

fn stem(path: &Path) -> String {
    path.file_stem()
        .map(|stem| stem.to_string_lossy().into_owned())
        .unwrap_or_default()
}

fn single_units(files: &[PathBuf], bench: &Bench) -> Vec<Unit> {
    let targets = [bench.triple.clone()];
    parallel(files, bench.jobs, |path| {
        let source =
            c2rust::api::translate_targets_with_args(path, &dg_options(path), &targets).ok()?;
        Some(Unit::Single {
            name: stem(path),
            source,
        })
    })
    .into_iter()
    .flatten()
    .collect()
}

fn packed_units(files: &[PathBuf], bench: &Bench, size: usize) -> Vec<Unit> {
    let target = format!("--target={}", bench.triple);
    let cases: Vec<crate::pack::Case> = parallel(files, bench.jobs, |path| {
        let name = stem(path);
        let mut args = dg_options(path);
        args.push(target.clone());
        let (module, sources) = c2rust::api::slate_ir_with_args(path, &args).ok()?;
        let program = c2rust::api::lower_module_entry(&module, &sources, &name).ok()?;
        Some(crate::pack::Case {
            name,
            program,
            call: None,
        })
    })
    .into_iter()
    .flatten()
    .collect();
    let mut singles = 0;
    let units: Vec<Unit> = crate::pack::pack(cases, size)
        .into_iter()
        .enumerate()
        .map(|(index, batch)| {
            if batch.alone.is_some() {
                singles += 1;
            }
            Unit::Packed {
                name: format!("batch{index}"),
                batch,
            }
        })
        .collect();
    println!(
        "packed {} crates, {singles} of them cases that cannot share a binary",
        units.len()
    );
    units
}

struct Bench {
    paths: Vec<PathBuf>,
    pack: Option<usize>,
    triple: String,
    emit: Emit,
    jobs: usize,
    run: bool,
    debug_assertions: bool,
    out: Option<PathBuf>,
}

fn parse_bench(mut raw: impl Iterator<Item = String>) -> Result<Bench, String> {
    let mut bench = Bench {
        paths: Vec::new(),
        pack: None,
        triple: "x86_64-unknown-linux-gnu".into(),
        emit: Emit::Build,
        jobs: std::thread::available_parallelism().map_or(1, usize::from),
        run: false,
        debug_assertions: false,
        out: None,
    };
    while let Some(arg) = raw.next() {
        let mut value = |flag: &str| raw.next().ok_or_else(|| format!("{flag} needs a value"));
        match arg.as_str() {
            "--target" => bench.triple = value("--target")?,
            "--jobs" => {
                bench.jobs = value("--jobs")?
                    .parse::<usize>()
                    .map_err(|e| format!("--jobs: {e}"))?
                    .max(1)
            }
            "--pack" => {
                bench.pack = Some(
                    value("--pack")?
                        .parse::<usize>()
                        .map_err(|e| format!("--pack: {e}"))?
                        .max(1),
                )
            }
            "--out" => bench.out = Some(PathBuf::from(value("--out")?)),
            "--check" => bench.emit = Emit::Check,
            "--run" => bench.run = true,
            "--debug-assertions" => bench.debug_assertions = true,
            flag if flag.starts_with("--") => {
                return Err(format!("unknown rustc-bench option {flag}"));
            }
            path => bench.paths.push(PathBuf::from(path)),
        }
    }
    if bench.run && bench.emit == Emit::Check {
        return Err("--run needs a build, not --check".into());
    }
    Ok(bench)
}

fn c_files(paths: &[PathBuf]) -> Result<Vec<PathBuf>, String> {
    let mut files = Vec::new();
    for path in paths {
        if path.is_dir() {
            let mut entries: Vec<PathBuf> = std::fs::read_dir(path)
                .map_err(|e| format!("read {}: {e}", path.display()))?
                .filter_map(|entry| entry.ok().map(|entry| entry.path()))
                .filter(|path| path.extension().is_some_and(|ext| ext == "c"))
                .collect();
            entries.sort();
            files.extend(entries);
        } else {
            files.push(path.clone());
        }
    }
    Ok(files)
}

pub(crate) fn parallel<T: Sync, R: Send>(
    items: &[T],
    jobs: usize,
    f: impl Fn(&T) -> R + Sync,
) -> Vec<R> {
    let next = AtomicUsize::new(0);
    let mut results: Vec<(usize, R)> = std::thread::scope(|scope| {
        let workers: Vec<_> = (0..jobs.min(items.len()).max(1))
            .map(|_| {
                std::thread::Builder::new()
                    .stack_size(crate::STACK_SIZE)
                    .spawn_scoped(scope, || {
                        let mut done = Vec::new();
                        loop {
                            let index = next.fetch_add(1, Ordering::Relaxed);
                            let Some(item) = items.get(index) else {
                                return done;
                            };
                            done.push((index, f(item)));
                        }
                    })
                    .expect("spawn worker")
            })
            .collect();
        workers
            .into_iter()
            .flat_map(|worker| worker.join().expect("worker panicked"))
            .collect()
    });
    results.sort_by_key(|(index, _)| *index);
    results.into_iter().map(|(_, result)| result).collect()
}

pub fn bench(raw: impl Iterator<Item = String>) -> Result<(), String> {
    let mut bench = parse_bench(raw)?;
    let files = c_files(&bench.paths)?;
    if files.is_empty() {
        return Err("rustc-bench: no C files".into());
    }
    let started = Instant::now();
    let runtime = Runtime::prepare(
        &bench.triple,
        bench.debug_assertions,
        bench.emit == Emit::Check,
    )?;
    if bench.emit == Emit::Build {
        bench.emit = runtime.build_mode();
        if bench.run && !runtime.can_run() {
            return Err(format!("--run is unavailable for {}", bench.triple));
        }
    }
    println!(
        "runtime {} ready in {:.2}s",
        runtime.triple,
        started.elapsed().as_secs_f64()
    );

    let started = Instant::now();
    let units = match bench.pack {
        Some(size) => packed_units(&files, &bench, size),
        None => single_units(&files, &bench),
    };
    let cases: usize = units.iter().map(Unit::cases).sum();
    println!(
        "translated {cases}/{} into {} crates in {:.2}s",
        files.len(),
        units.len(),
        started.elapsed().as_secs_f64()
    );

    let scratch;
    let dir = match &bench.out {
        Some(out) => {
            std::fs::create_dir_all(out).map_err(|e| format!("create {}: {e}", out.display()))?;
            out.clone()
        }
        None => {
            scratch = tempfile::tempdir().map_err(|e| format!("tempdir: {e}"))?;
            scratch.path().to_path_buf()
        }
    };
    let started = Instant::now();
    let outcomes = parallel(&units, bench.jobs, |unit| {
        unit.compile(&runtime, bench.emit, &dir)
    })
    .into_iter()
    .collect::<Result<Vec<_>, _>>()?;
    let elapsed = started.elapsed().as_secs_f64();
    let mut failed = 0;
    for failure in outcomes.iter().flat_map(|outcome| &outcome.failures) {
        failed += 1;
        let error = failure.error.lines().next().unwrap_or("");
        println!("FAIL {}: {error}", failure.name);
    }
    println!(
        "{} {cases} cases in {} crates ({} rustc runs) in {elapsed:.2}s ({:.1}/s, jobs={}), {failed} failed",
        match bench.emit {
            Emit::Check => "checked",
            Emit::Object => "emitted objects for",
            Emit::Build => "built",
        },
        units.len(),
        outcomes
            .iter()
            .map(|outcome| outcome.compiles)
            .sum::<usize>(),
        cases as f64 / elapsed,
        bench.jobs,
    );

    if bench.run {
        let runs: Vec<(&str, &Path, Option<String>)> = outcomes
            .iter()
            .flat_map(|outcome| &outcome.built)
            .filter_map(|built| Some((built, built.binary.as_deref()?)))
            .flat_map(|(built, binary)| {
                built.names.iter().enumerate().map(move |(case, name)| {
                    (
                        name.as_str(),
                        binary,
                        built.dispatched.then(|| case.to_string()),
                    )
                })
            })
            .collect();
        let started = Instant::now();
        let outputs = parallel(&runs, bench.jobs, |(_, binary, arg)| {
            runtime.run(binary, arg.as_slice(), Duration::from_secs(5))
        });
        let elapsed = started.elapsed().as_secs_f64();
        let mut timeouts = 0;
        for ((name, _, _), output) in runs.iter().zip(outputs) {
            match output? {
                Some(output) => {
                    let code = output
                        .status
                        .code()
                        .map_or_else(|| "signal".to_string(), |code| code.to_string());
                    write_if_changed(&dir.join(format!("{name}.stdout")), &output.stdout)?;
                    write_if_changed(&dir.join(format!("{name}.exit")), code.as_bytes())?;
                }
                None => {
                    timeouts += 1;
                    write_if_changed(&dir.join(format!("{name}.exit")), b"timeout")?;
                }
            }
        }
        println!(
            "ran {} cases in {elapsed:.2}s ({:.1}/s), {timeouts} timed out",
            runs.len(),
            runs.len() as f64 / elapsed
        );
    }
    Ok(())
}
