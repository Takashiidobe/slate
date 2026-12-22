use serde::{Deserialize, Serialize};
use std::fmt;

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub enum Flavor {
    Clang,
    Gcc,
    Msvc,
}

impl Flavor {
    pub const ALL: [Self; 3] = [Self::Clang, Self::Gcc, Self::Msvc];

    pub fn name(self) -> &'static str {
        match self {
            Self::Clang => "clang",
            Self::Gcc => "gcc",
            Self::Msvc => "msvc",
        }
    }

    pub fn parse(name: &str) -> Option<Self> {
        Self::ALL.into_iter().find(|flavor| flavor.name() == name)
    }
}

pub struct Target {
    pub triple: &'static str,
    pub flavors: &'static [Flavor],
    pub clang: &'static str,
    pub gcc: &'static [&'static str],
    pub msvc_arch: &'static str,
    pub int128: bool,
    pub x86: bool,
}

const LINUX: &[Flavor] = &[Flavor::Clang, Flavor::Gcc];
const WINDOWS: &[Flavor] = &[Flavor::Msvc];

pub const TARGETS: &[Target] = &[
    Target {
        triple: "x86_64-unknown-linux-gnu",
        flavors: LINUX,
        clang: "x86_64-unknown-linux-gnu",
        gcc: &["gcc"],
        msvc_arch: "",
        int128: true,
        x86: true,
    },
    Target {
        triple: "i686-unknown-linux-gnu",
        flavors: LINUX,
        clang: "i686-unknown-linux-gnu",
        gcc: &["gcc", "-m32"],
        msvc_arch: "",
        int128: false,
        x86: true,
    },
    Target {
        triple: "aarch64-unknown-linux-gnu",
        flavors: LINUX,
        clang: "aarch64-unknown-linux-gnu",
        gcc: &["aarch64-linux-gnu-gcc"],
        msvc_arch: "",
        int128: true,
        x86: false,
    },
    Target {
        triple: "armv7-unknown-linux-gnueabihf",
        flavors: LINUX,
        clang: "armv7-unknown-linux-gnueabihf",
        gcc: &["arm-linux-gnueabihf-gcc"],
        msvc_arch: "",
        int128: false,
        x86: false,
    },
    Target {
        triple: "x86_64-pc-windows-msvc",
        flavors: WINDOWS,
        clang: "",
        gcc: &[],
        msvc_arch: "x64",
        int128: false,
        x86: true,
    },
    Target {
        triple: "i686-pc-windows-msvc",
        flavors: WINDOWS,
        clang: "",
        gcc: &[],
        msvc_arch: "x86",
        int128: false,
        x86: true,
    },
    Target {
        triple: "aarch64-pc-windows-msvc",
        flavors: WINDOWS,
        clang: "",
        gcc: &[],
        msvc_arch: "arm64",
        int128: false,
        x86: false,
    },
];

pub fn target(triple: &str) -> Option<&'static Target> {
    TARGETS.iter().find(|target| target.triple == triple)
}

pub const GNU_STANDARDS: &[&str] = &[
    "c89", "gnu89", "c99", "gnu99", "c11", "gnu11", "c17", "gnu17", "c23", "gnu23", "c2y", "gnu2y",
];
pub const MSVC_STANDARDS: &[&str] = &["", "/std:c11", "/std:c17", "/std:clatest"];

pub struct Flag {
    pub spelling: &'static str,
    pub flavors: &'static [Flavor],
    pub x86_only: bool,
}

const fn gnu(spelling: &'static str) -> Flag {
    Flag {
        spelling,
        flavors: LINUX,
        x86_only: false,
    }
}

const fn gnu_x86(spelling: &'static str) -> Flag {
    Flag {
        spelling,
        flavors: LINUX,
        x86_only: true,
    }
}

const fn msvc(spelling: &'static str) -> Flag {
    Flag {
        spelling,
        flavors: WINDOWS,
        x86_only: false,
    }
}

pub const WEIRD_FLAGS: &[Flag] = &[
    gnu("-funsigned-char"),
    gnu("-fsigned-char"),
    gnu("-fshort-enums"),
    gnu("-fshort-wchar"),
    gnu("-fwrapv"),
    gnu("-ftrapv"),
    gnu("-fms-extensions"),
    gnu("-ffreestanding"),
    gnu("-fno-builtin"),
    gnu("-ffast-math"),
    gnu("-O2"),
    gnu("-Os"),
    gnu_x86("-mlong-double-64"),
    gnu_x86("-mlong-double-128"),
    gnu_x86("-malign-double"),
    gnu("-fpack-struct=1"),
    gnu("-fpack-struct=2"),
    msvc("/J"),
    msvc("/Za"),
    msvc("/Zp1"),
    msvc("/Zp2"),
    msvc("/O2"),
];

#[derive(Clone, Debug, PartialEq, Eq, Hash, Serialize, Deserialize)]
pub struct CaseConfig {
    pub flavor: Flavor,
    pub target: String,
    pub std: String,
    pub flags: Vec<String>,
}

impl CaseConfig {
    pub fn target(&self) -> &'static Target {
        target(&self.target).unwrap_or(&TARGETS[0])
    }

    pub fn is_msvc(&self) -> bool {
        self.flavor == Flavor::Msvc
    }

    pub fn has(&self, flag: &str) -> bool {
        self.flags.iter().any(|f| f == flag)
    }

    pub fn std_year(&self) -> u32 {
        let digits: String = self.std.chars().filter(char::is_ascii_digit).collect();
        match digits.as_str() {
            "89" => 1989,
            "99" => 1999,
            "11" => 2011,
            "17" => 2017,
            "23" => 2023,
            "2" => 2029,
            _ if self.std.ends_with("clatest") => 2023,
            _ if self.is_msvc() => 1999,
            _ => 2017,
        }
    }

    fn std_args(&self) -> Vec<String> {
        match (self.is_msvc(), self.std.is_empty()) {
            (_, true) => Vec::new(),
            (true, false) => vec![self.std.clone()],
            (false, false) => vec![format!("-std={}", self.std)],
        }
    }

    pub fn slate_args(&self) -> Vec<String> {
        let mut args = vec![
            format!("--flavor={}", self.flavor.name()),
            format!("-target={}", self.target),
        ];
        args.extend(self.std_args());
        args.extend(self.flags.iter().cloned());
        args
    }

    pub fn native_command(
        &self,
        source: &str,
        object: &str,
    ) -> (Vec<String>, Vec<(String, String)>) {
        let target = self.target();
        let mut env = Vec::new();
        let mut command: Vec<String> = match self.flavor {
            Flavor::Clang => vec![
                "clang".into(),
                format!("--target={}", target.clang),
                "-ferror-limit=0".into(),
                "-fno-caret-diagnostics".into(),
                "-fno-color-diagnostics".into(),
                "-Wno-everything".into(),
                "-Winteger-overflow".into(),
                "-Wshift-count-overflow".into(),
                "-Wshift-count-negative".into(),
                "-Wshift-negative-value".into(),
                "-Wshift-overflow".into(),
                "-Wdivision-by-zero".into(),
            ],
            Flavor::Gcc => {
                let mut command: Vec<String> = target.gcc.iter().map(|s| (*s).to_owned()).collect();
                command.extend(
                    [
                        "-fdiagnostics-plain-output",
                        "-Woverflow",
                        "-Wshift-count-overflow",
                        "-Wshift-count-negative",
                        "-Wshift-negative-value",
                        "-Wshift-overflow=2",
                        "-Wdiv-by-zero",
                    ]
                    .map(String::from),
                );
                command
            }
            Flavor::Msvc => {
                env.push(("MSVC_ARCH".into(), target.msvc_arch.into()));
                vec![
                    crate::workspace()
                        .join("crates/slate-parser/tools/cl.exe")
                        .display()
                        .to_string(),
                    "/nologo".into(),
                    "/W2".into(),
                ]
            }
        };
        command.extend(self.std_args());
        command.extend(self.flags.iter().cloned());
        if self.is_msvc() {
            command.extend(["/c".into(), source.into(), format!("/Fo{object}")]);
        } else {
            command.extend(["-c".into(), source.into(), "-o".into(), object.into()]);
        }
        (command, env)
    }

    pub fn label(&self) -> String {
        let mut label = format!("{} {} {}", self.flavor.name(), self.target, self.std);
        for flag in &self.flags {
            label.push(' ');
            label.push_str(flag);
        }
        label
    }
}

impl fmt::Display for CaseConfig {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(&self.label())
    }
}

pub fn flags_for(flavor: Flavor, target: &Target) -> Vec<&'static str> {
    WEIRD_FLAGS
        .iter()
        .filter(|flag| flag.flavors.contains(&flavor) && (!flag.x86_only || target.x86))
        .map(|flag| flag.spelling)
        .collect()
}

pub fn standards(flavor: Flavor) -> &'static [&'static str] {
    if flavor == Flavor::Msvc {
        MSVC_STANDARDS
    } else {
        GNU_STANDARDS
    }
}
