use std::str::FromStr;

#[derive(Debug, Default, Clone, Copy, PartialEq, Eq, Hash)]
pub enum CompilerFlavor {
    Gcc,
    #[default]
    Clang,
    Msvc,
}

impl FromStr for CompilerFlavor {
    type Err = String;

    fn from_str(name: &str) -> Result<Self, Self::Err> {
        match name {
            "gcc" => Ok(Self::Gcc),
            "clang" => Ok(Self::Clang),
            "msvc" => Ok(Self::Msvc),
            _ => Err(format!("unknown compiler flavor: {name}")),
        }
    }
}

impl CompilerFlavor {
    pub const fn is_gcc(self) -> bool {
        matches!(self, Self::Gcc)
    }

    pub const fn is_clang(self) -> bool {
        matches!(self, Self::Clang)
    }

    pub const fn is_msvc(self) -> bool {
        matches!(self, Self::Msvc)
    }
}

impl std::fmt::Display for CompilerFlavor {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        formatter.write_str(match self {
            Self::Gcc => "gcc",
            Self::Clang => "clang",
            Self::Msvc => "msvc",
        })
    }
}
