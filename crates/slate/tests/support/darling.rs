use std::ffi::OsString;
use std::path::{Path, PathBuf};
use std::process::Command;

#[derive(Hash)]
pub struct Darling {
    pub link_args: &'static [&'static str],
    pub clang: String,
    pub sdk: PathBuf,
    pub arm64: Option<Arm64Emulator>,
}

#[derive(Hash)]
pub struct Arm64Emulator {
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

impl Darling {
    pub fn detect(triple: &str) -> Option<Self> {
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
        Some(Self {
            sdk,
            arm64,
            link_args,
            clang,
        })
    }

    pub fn command(&self, binary: &Path, seconds: u64) -> Result<Command, String> {
        let path = binary
            .canonicalize()
            .map_err(|e| format!("{}: {e}", binary.display()))?;
        let mut command = Command::new("darling");
        if let Some(arm) = &self.arm64 {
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
            .arg(seconds.max(1).to_string())
            .arg(Path::new("/Volumes/SystemRoot").join(path.strip_prefix("/").unwrap()));
        Ok(command)
    }
}
