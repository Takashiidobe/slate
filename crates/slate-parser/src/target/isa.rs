use crate::compiler_args::CompilerFlavor;
use crate::ir::TargetFeature;
use crate::target::aarch64_isa::{
    AArch64Isa, ArmFeature, ArmMarch, ArmVersion, BranchProtection, SveVectorBits,
};
use crate::target::arm_isa::{ArmFloatAbi, ArmFp16Format, ArmFpu, ArmIsa};
use crate::target::x86_isa::{X86Arch, X86Feature, X86Isa, X86IsaRequest};
use crate::target_info::{TargetEnvironment, TargetFamily};
use std::str::FromStr;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum March {
    X86(X86Arch),
    Arm(ArmMarch),
}

impl FromStr for March {
    type Err = String;

    fn from_str(value: &str) -> Result<Self, Self::Err> {
        if value.starts_with("arm") {
            value.parse().map(Self::Arm)
        } else {
            value.parse().map(Self::X86)
        }
    }
}

#[derive(Debug, Default, Clone, PartialEq, Eq)]
pub struct IsaRequest {
    pub march: Option<March>,
    pub x86: X86IsaRequest,
    pub float_abi: Option<ArmFloatAbi>,
    pub soft_float: Option<bool>,
    pub fpu: Option<ArmFpu>,
    pub fp16_format: Option<ArmFp16Format>,
    pub thumb: Option<bool>,
    pub sve_vector_bits: Option<SveVectorBits>,
    pub general_regs_only: Vec<usize>,
    pub branch_protection: Option<BranchProtection>,
    pub strict_align: Option<bool>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TargetIsa {
    X86(X86Isa),
    AArch64(AArch64Isa),
    Arm(ArmIsa),
}

impl TargetIsa {
    pub fn baseline(family: TargetFamily, environment: TargetEnvironment) -> Self {
        match family {
            TargetFamily::X86_64 | TargetFamily::X86 => Self::X86(X86Isa::baseline(family)),
            TargetFamily::AArch64 => Self::AArch64(AArch64Isa::baseline()),
            TargetFamily::Arm32 => Self::Arm(ArmIsa::baseline(environment)),
        }
    }

    pub fn resolve(
        family: TargetFamily,
        environment: TargetEnvironment,
        request: &IsaRequest,
        flavor: CompilerFlavor,
    ) -> Result<Self, String> {
        match family {
            TargetFamily::X86_64 | TargetFamily::X86 => {
                if request.float_abi.is_some()
                    || request.fpu.is_some()
                    || request.fp16_format.is_some()
                    || request.strict_align.is_some()
                {
                    return Err("float ABI, FPU and alignment options are Arm options".into());
                }
                if request.thumb.is_some()
                    || request.sve_vector_bits.is_some()
                    || request.branch_protection.is_some()
                {
                    return Err("Thumb, SVE and branch protection options are Arm options".into());
                }
                let arch = match request.march {
                    None => None,
                    Some(March::X86(arch)) => Some(arch),
                    Some(March::Arm(_)) => return Err("expected an x86 architecture".into()),
                };
                let mut x86 = request
                    .x86
                    .clone()
                    .with_general_regs_only(&request.general_regs_only);
                if let Some(soft_float) = request.soft_float {
                    x86.set(X86Feature::X87, !soft_float);
                }
                x86.check(family, arch, flavor)?;
                let isa = X86Isa::resolve(family, arch, &x86, flavor);
                isa.check_fpmath(flavor)?;
                Ok(Self::X86(isa))
            }
            TargetFamily::AArch64 => {
                if request.x86 != X86IsaRequest::default() {
                    return Err("x86 feature options are unsupported".into());
                }
                if request.float_abi.is_some()
                    || request.fpu.is_some()
                    || request.fp16_format.is_some()
                    || request.thumb.is_some()
                {
                    return Err("float ABI, FPU, and Thumb options are 32-bit Arm options".into());
                }
                if request.soft_float.is_some() && flavor.is_gcc() {
                    return Err("-msoft-float is unsupported for AArch64".into());
                }
                let march = match request.march {
                    None => None,
                    Some(March::Arm(march)) if march.version >= ArmVersion::V8 => Some(march),
                    Some(_) => return Err("expected an armv8-a or later architecture".into()),
                };
                let branch_protection = request.branch_protection.unwrap_or_default();
                if flavor.is_gcc()
                    && branch_protection
                        .return_address_signing
                        .is_some_and(|signing| signing.pc)
                {
                    return Err("pac-ret+pc is a clang branch protection".into());
                }
                Ok(Self::AArch64(AArch64Isa {
                    strict_align: request.strict_align.unwrap_or(false),
                    ..AArch64Isa::resolve(
                        march,
                        request.sve_vector_bits,
                        !request.general_regs_only.is_empty(),
                        branch_protection,
                        flavor,
                    )
                }))
            }
            TargetFamily::Arm32 => {
                if request.x86 != X86IsaRequest::default() {
                    return Err("x86 feature options are unsupported".into());
                }
                if request.sve_vector_bits.is_some() || request.branch_protection.is_some() {
                    return Err("SVE and branch protection options are AArch64 options".into());
                }
                if !request.general_regs_only.is_empty() && !flavor.is_gcc() {
                    return Err("-mgeneral-regs-only is unsupported for 32-bit Arm".into());
                }
                if environment == TargetEnvironment::Msvc
                    && request
                        .float_abi
                        .is_some_and(|float_abi| float_abi != ArmFloatAbi::Hard)
                {
                    return Err("Windows on Arm requires the hard float ABI".into());
                }
                let (march, fp_simd) = match request.march {
                    None => (None, (None, None)),
                    Some(March::Arm(march)) => match march.arm32_fp_simd() {
                        Some((Some(false), Some(true))) => {
                            return Err("+nofp with +simd is unsupported for 32-bit Arm".into());
                        }
                        Some(fp_simd) => (Some(march), fp_simd),
                        None => {
                            return Err(
                                "expected armv7-a, armv7ve, or armv8-a/armv8.2-a/armv8.4-a/armv8.6-a with Arm32 extensions"
                                    .into(),
                            );
                        }
                    },
                    Some(_) => {
                        return Err("expected armv7-a, armv7ve, or armv8-a".into());
                    }
                };
                let isa = ArmIsa {
                    strict_align: request.strict_align.unwrap_or(false),
                    ..ArmIsa::resolve(
                        environment,
                        march,
                        fp_simd,
                        request.fpu,
                        request.fp16_format,
                        request.float_abi.or(request.soft_float.map(|soft| {
                            if soft {
                                ArmFloatAbi::Soft
                            } else {
                                ArmFloatAbi::Hard
                            }
                        })),
                        request.thumb,
                        !request.general_regs_only.is_empty(),
                        flavor,
                    )
                };
                if isa.features.contains(ArmFeature::Fp16)
                    && request.fp16_format == Some(ArmFp16Format::Alternative)
                {
                    return Err("selected fp16 options are incompatible".into());
                }
                Ok(Self::Arm(isa))
            }
        }
    }

    pub fn vector_register_bytes(self) -> u64 {
        match self {
            Self::X86(isa) => isa.vector_register_bytes(),
            Self::AArch64(_) | Self::Arm(_) => 16,
        }
    }

    pub fn function_vector_register_bytes(
        self,
        family: TargetFamily,
        flavor: CompilerFlavor,
        features: &[TargetFeature],
    ) -> u64 {
        match self {
            Self::X86(isa) => isa.function_vector_register_bytes(family, flavor, features),
            Self::AArch64(_) | Self::Arm(_) => self.vector_register_bytes(),
        }
    }

    pub fn function_satisfies(
        self,
        family: TargetFamily,
        features: &[TargetFeature],
        requirement: &str,
    ) -> bool {
        match self {
            Self::X86(isa) => isa.function_satisfies(family, features, requirement),
            Self::AArch64(_) | Self::Arm(_) => true,
        }
    }

    pub fn arm_hard_float(self) -> bool {
        matches!(self, Self::Arm(isa) if isa.hard_float())
    }

    pub fn predefines(
        self,
        family: TargetFamily,
        flavor: CompilerFlavor,
        iso_flt_eval_method: bool,
    ) -> Vec<String> {
        match self {
            Self::X86(isa) => isa.predefines(family, flavor),
            Self::AArch64(isa) => isa.predefines(flavor, iso_flt_eval_method),
            Self::Arm(isa) => isa.predefines(flavor),
        }
    }
}
