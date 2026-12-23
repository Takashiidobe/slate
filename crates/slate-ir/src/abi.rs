use super::{FloatType, NumericType};
use std::fmt;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AbiConvention {
    SysV64,
    Win64,
    X86Cdecl,
    X86Win32,
    Aapcs64,
    WinArm64,
    Aapcs32,
    Aapcs32HardFloat,
}

impl fmt::Display for AbiConvention {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            Self::SysV64 => "sysv64",
            Self::Win64 => "win64",
            Self::X86Cdecl => "x86_cdecl",
            Self::X86Win32 => "x86_win32",
            Self::Aapcs64 => "aapcs64",
            Self::WinArm64 => "win_arm64",
            Self::Aapcs32 => "aapcs32",
            Self::Aapcs32HardFloat => "aapcs32_hard_float",
        })
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
#[slate::sensitive]
pub enum SseRegparmBase {
    Cdecl,
    Stdcall,
    Fastcall,
    Thiscall,
    Regparm { count: u8, stdcall: bool },
}

impl From<SseRegparmBase> for CallConv {
    fn from(base: SseRegparmBase) -> Self {
        match base {
            SseRegparmBase::Cdecl => Self::C,
            SseRegparmBase::Stdcall => Self::X86Stdcall,
            SseRegparmBase::Fastcall => Self::X86Fastcall,
            SseRegparmBase::Thiscall => Self::X86Thiscall,
            SseRegparmBase::Regparm { count, stdcall } => Self::X86Regparm { count, stdcall },
        }
    }
}

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq, Hash)]
#[slate::sensitive]
pub enum CallConv {
    #[default]
    C,
    X86Stdcall,
    X86Regparm {
        count: u8,
        stdcall: bool,
    },
    X86Fastcall,
    X86Vectorcall,
    X86Regcall,
    X86Thiscall,
    X86SseRegparm(SseRegparmBase),
    Win64,
    SysV64,
    Aarch64VectorPcs,
    Aarch64SvePcs,
    PreserveMost,
    PreserveAll,
    PreserveNone,
    Aapcs,
    AapcsVfp,
}

impl CallConv {
    pub fn with_sse_regparm(self) -> Self {
        Self::X86SseRegparm(match self {
            Self::C => SseRegparmBase::Cdecl,
            Self::X86Stdcall => SseRegparmBase::Stdcall,
            Self::X86Fastcall => SseRegparmBase::Fastcall,
            Self::X86Thiscall => SseRegparmBase::Thiscall,
            Self::X86Regparm { count, stdcall } => SseRegparmBase::Regparm { count, stdcall },
            Self::X86SseRegparm(base) => base,
            Self::X86Vectorcall
            | Self::X86Regcall
            | Self::Win64
            | Self::SysV64
            | Self::Aarch64VectorPcs
            | Self::Aarch64SvePcs
            | Self::PreserveMost
            | Self::PreserveAll
            | Self::PreserveNone
            | Self::Aapcs
            | Self::AapcsVfp => return self,
        })
    }

    pub fn combined_with(self, added: Self) -> Self {
        let (base, sse) = self.split_sse_regparm();
        let (added, added_sse) = added.split_sse_regparm();
        let combined = match (base, added) {
            (base, Self::C) if added_sse => base,
            (Self::X86Regparm { count, .. }, Self::C | Self::X86Stdcall) => Self::X86Regparm {
                count,
                stdcall: added == Self::X86Stdcall,
            },
            (Self::X86Stdcall, Self::X86Regparm { count, .. }) => Self::X86Regparm {
                count,
                stdcall: true,
            },
            _ => added,
        };
        if sse || added_sse {
            combined.with_sse_regparm()
        } else {
            combined
        }
    }

    pub fn split_sse_regparm(self) -> (Self, bool) {
        match self {
            Self::X86SseRegparm(base) => (base.into(), true),
            Self::C
            | Self::X86Stdcall
            | Self::X86Regparm { .. }
            | Self::X86Fastcall
            | Self::X86Vectorcall
            | Self::X86Regcall
            | Self::X86Thiscall
            | Self::Win64
            | Self::SysV64
            | Self::Aarch64VectorPcs
            | Self::Aarch64SvePcs
            | Self::PreserveMost
            | Self::PreserveAll
            | Self::PreserveNone
            | Self::Aapcs
            | Self::AapcsVfp => (self, false),
        }
    }

    pub fn keyword(self) -> &'static str {
        match self {
            Self::C => "cdecl",
            Self::X86Stdcall => "stdcall",
            Self::X86Regparm { .. } => "regparm",
            Self::X86Fastcall => "fastcall",
            Self::X86Vectorcall => "vectorcall",
            Self::X86Regcall => "regcall",
            Self::X86Thiscall => "thiscall",
            Self::X86SseRegparm(_) => "sseregparm",
            Self::Win64 => "ms_abi",
            Self::SysV64 => "sysv_abi",
            Self::Aarch64VectorPcs => "aarch64_vector_pcs",
            Self::Aarch64SvePcs => "aarch64_sve_pcs",
            Self::PreserveMost => "preserve_most",
            Self::PreserveAll => "preserve_all",
            Self::PreserveNone => "preserve_none",
            Self::Aapcs => "aapcs",
            Self::AapcsVfp => "aapcs_vfp",
        }
    }

    pub fn admits_variadic(self) -> bool {
        match self {
            Self::C
            | Self::Win64
            | Self::SysV64
            | Self::Aarch64VectorPcs
            | Self::Aarch64SvePcs
            | Self::PreserveMost
            | Self::PreserveAll
            | Self::PreserveNone
            | Self::Aapcs
            | Self::AapcsVfp => true,
            Self::X86Stdcall
            | Self::X86Regparm { .. }
            | Self::X86Fastcall
            | Self::X86Vectorcall
            | Self::X86Regcall
            | Self::X86Thiscall => false,
            Self::X86SseRegparm(base) => Self::from(base).admits_variadic(),
        }
    }
}

impl fmt::Display for CallConv {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        if let Self::X86Regparm { count, stdcall } = self {
            if *stdcall {
                f.write_str("stdcall ")?;
            }
            return write!(f, "regparm({count})");
        }
        if let Self::X86SseRegparm(base) = self {
            f.write_str("sseregparm")?;
            return match Self::from(*base) {
                Self::C => Ok(()),
                base => write!(f, " {base}"),
            };
        }
        f.write_str(self.keyword())
    }
}

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub enum VaConvention {
    #[default]
    Target,
    Win64,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum VaClass {
    Integer,
    Sse,
    SseWide,
}

#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub enum VaPassing {
    #[default]
    Scalar,
    Memory,
    Registers(Vec<VaClass>),
    Homogeneous {
        count: u8,
        width: u8,
    },
    Indirect,
}

impl fmt::Display for VaPassing {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Scalar => Ok(()),
            Self::Memory => f.write_str(", memory"),
            Self::Registers(classes) => {
                f.write_str(", regs=[")?;
                for (index, class) in classes.iter().enumerate() {
                    if index != 0 {
                        f.write_str(", ")?;
                    }
                    f.write_str(match class {
                        VaClass::Integer => "int",
                        VaClass::Sse => "sse",
                        VaClass::SseWide => "sse_wide",
                    })?;
                }
                f.write_str("]")
            }
            Self::Homogeneous { count, width } => write!(f, ", hfa={count}x{width}"),
            Self::Indirect => f.write_str(", indirect"),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AbiChunk {
    Integer(u32),
    Float(FloatType),
    FloatPair(FloatType),
    FloatQuad(FloatType),
    Vector { element: NumericType, lanes: u32 },
}

impl fmt::Display for AbiChunk {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Integer(width) => write!(f, "i{width}"),
            Self::Float(format) => write!(f, "{format}"),
            Self::FloatPair(format) => write!(f, "pair<{format}>"),
            Self::FloatQuad(format) => write!(f, "quad<{format}>"),
            Self::Vector { element, lanes } => write!(f, "vector<{element}, {lanes}>"),
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum AbiPass {
    Void,
    Scalar,
    Direct,
    NativeC,
    Scalable,
    Coerce(Vec<AbiChunk>),
    ArmVfpStack { unused: u8 },
    ByValue { align: u32 },
    ByReference { align: u32 },
    SRet { align: u32 },
}

impl fmt::Display for AbiPass {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Self::Void => f.write_str("void"),
            Self::Scalar => f.write_str("scalar"),
            Self::Direct => f.write_str("direct"),
            Self::NativeC => f.write_str("native_c"),
            Self::Scalable => f.write_str("scalable"),
            Self::Coerce(chunks) => {
                f.write_str("coerce<")?;
                for (index, chunk) in chunks.iter().enumerate() {
                    if index != 0 {
                        f.write_str(", ")?;
                    }
                    write!(f, "{chunk}")?;
                }
                f.write_str(">")
            }
            Self::ArmVfpStack { unused } => write!(f, "arm_vfp_stack<unused={unused}>"),
            Self::ByValue { align } => write!(f, "byval<align={align}>"),
            Self::ByReference { align } => write!(f, "byref<align={align}>"),
            Self::SRet { align } => write!(f, "sret<align={align}>"),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SkippedRegisters {
    pub argument: u32,
    pub count: u8,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct AbiSignature {
    pub convention: AbiConvention,
    pub calling: CallConv,
    pub regparm: u8,
    pub sse_regparm: bool,
    pub result_register: bool,
    pub skipped_registers: Vec<SkippedRegisters>,
    pub stack_padding: Vec<SkippedRegisters>,
    pub register_order: Vec<Option<u32>>,
    pub arguments: Vec<AbiPass>,
    pub result: AbiPass,
}

impl AbiSignature {
    pub fn passes_scalable(&self) -> bool {
        self.result == AbiPass::Scalable || self.arguments.contains(&AbiPass::Scalable)
    }

    pub fn has_nontrivial_pass(&self) -> bool {
        self.calling != CallConv::C
            || self.regparm != 0
            || self.sse_regparm
            || self.result != AbiPass::Scalar && self.result != AbiPass::Void
            || self.arguments.iter().any(|arg| *arg != AbiPass::Scalar)
    }
}

impl fmt::Display for AbiSignature {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(f, "{}", self.convention)?;
        if self.calling != CallConv::C {
            write!(f, " {}", self.calling)?;
        }
        if self.regparm != 0 && !matches!(self.calling, CallConv::X86Regparm { .. }) {
            write!(f, " regparm={}", self.regparm)?;
        }
        if self.sse_regparm {
            f.write_str(" sseregparm")?;
        }
        if self.result_register {
            f.write_str(" result_register")?;
        }
        for SkippedRegisters { argument, count } in &self.skipped_registers {
            write!(f, " skipped_registers={count} before={argument}")?;
        }
        for SkippedRegisters { argument, count } in &self.stack_padding {
            write!(f, " stack_padding={count} before={argument}")?;
        }
        if !self.register_order.is_empty() {
            f.write_str(" register_order=[")?;
            for (index, argument) in self.register_order.iter().enumerate() {
                if index != 0 {
                    f.write_str(", ")?;
                }
                match argument {
                    Some(argument) => write!(f, "{argument}")?,
                    None => f.write_str("unused")?,
                }
            }
            f.write_str("]")?;
        }
        f.write_str("(")?;
        for (index, argument) in self.arguments.iter().enumerate() {
            if index != 0 {
                f.write_str(", ")?;
            }
            write!(f, "{argument}")?;
        }
        write!(f, ") -> {}", self.result)
    }
}
