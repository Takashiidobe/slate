#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum CodeModel {
    Tiny,
    Small,
    Kernel,
    Medium,
    Large,
}

impl CodeModel {
    pub fn parse(spelling: &str) -> Option<Self> {
        Some(match spelling {
            "tiny" => Self::Tiny,
            "small" => Self::Small,
            "kernel" => Self::Kernel,
            "medium" => Self::Medium,
            "large" => Self::Large,
            _ => return None,
        })
    }

    pub fn spelling(self) -> &'static str {
        match self {
            Self::Tiny => "tiny",
            Self::Small => "small",
            Self::Kernel => "kernel",
            Self::Medium => "medium",
            Self::Large => "large",
        }
    }
}

#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
pub enum ZeroInitPaddingBits {
    #[default]
    Standard,
    Unions,
    All,
}

impl ZeroInitPaddingBits {
    pub fn spelling(self) -> &'static str {
        match self {
            Self::Standard => "standard",
            Self::Unions => "unions",
            Self::All => "all",
        }
    }
}

impl std::str::FromStr for ZeroInitPaddingBits {
    type Err = String;

    fn from_str(value: &str) -> Result<Self, Self::Err> {
        match value {
            "standard" => Ok(Self::Standard),
            "unions" => Ok(Self::Unions),
            "all" => Ok(Self::All),
            _ => Err("expected standard, unions, or all".into()),
        }
    }
}

#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
pub enum AtomicLayout {
    #[default]
    Unchanged,
    Promote,
    LockPrefix,
}

impl AtomicLayout {
    pub fn spelling(self) -> &'static str {
        match self {
            Self::Unchanged => "unchanged",
            Self::Promote => "promote",
            Self::LockPrefix => "lock_prefix",
        }
    }
}

impl std::str::FromStr for AtomicLayout {
    type Err = String;

    fn from_str(value: &str) -> Result<Self, Self::Err> {
        match value {
            "unchanged" => Ok(Self::Unchanged),
            "promote" => Ok(Self::Promote),
            "lock_prefix" => Ok(Self::LockPrefix),
            _ => Err("expected unchanged, promote, or lock_prefix".into()),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct Pic {
    pub level: u8,
    pub executable: bool,
}

impl Pic {
    pub const OFF: Self = Self {
        level: 0,
        executable: false,
    };
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum StackProtector {
    Off,
    On,
    Strong,
    All,
    Explicit,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Instrumentation {
    Address,
    KernelAddress,
    Thread,
}

impl Instrumentation {
    pub fn name(self) -> &'static str {
        match self {
            Self::Address => "address",
            Self::KernelAddress => "kernel-address",
            Self::Thread => "thread",
        }
    }
}
