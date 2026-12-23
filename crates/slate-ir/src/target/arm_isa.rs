use crate::flavor::CompilerFlavor;
use crate::target::aarch64_isa::{ArmFeature, ArmFeatures, ArmMarch, ArmVersion, Rules};
use crate::target_info::TargetEnvironment;
use std::str::FromStr;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ArmFloatAbi {
    Soft,
    SoftFp,
    Hard,
}

impl FromStr for ArmFloatAbi {
    type Err = String;

    fn from_str(value: &str) -> Result<Self, Self::Err> {
        match value {
            "soft" => Ok(Self::Soft),
            "softfp" => Ok(Self::SoftFp),
            "hard" => Ok(Self::Hard),
            _ => Err(format!("unknown float ABI: {value}")),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ArmFpu {
    None,
    Vfpv2,
    Vfpv3,
    Vfpv3Fp16,
    Vfpv3D16,
    Vfpv4,
    Vfpv4D16,
    Neon,
    NeonFp16,
    NeonVfpv4,
    FpArmv8,
    NeonFpArmv8,
    CryptoNeonFpArmv8,
}

impl FromStr for ArmFpu {
    type Err = String;

    fn from_str(value: &str) -> Result<Self, Self::Err> {
        match value {
            "none" => Ok(Self::None),
            "vfp" | "vfpv2" => Ok(Self::Vfpv2),
            "vfpv3" => Ok(Self::Vfpv3),
            "vfpv3-fp16" => Ok(Self::Vfpv3Fp16),
            "vfpv3-d16" => Ok(Self::Vfpv3D16),
            "vfpv4" => Ok(Self::Vfpv4),
            "vfpv4-d16" => Ok(Self::Vfpv4D16),
            "neon" => Ok(Self::Neon),
            "neon-fp16" => Ok(Self::NeonFp16),
            "neon-vfpv4" => Ok(Self::NeonVfpv4),
            "fp-armv8" => Ok(Self::FpArmv8),
            "neon-fp-armv8" => Ok(Self::NeonFpArmv8),
            "crypto-neon-fp-armv8" => Ok(Self::CryptoNeonFpArmv8),
            _ => Err(format!("unsupported FPU: {value}")),
        }
    }
}

impl ArmFpu {
    fn vfp_version(self) -> u8 {
        match self {
            Self::None => 0,
            Self::Vfpv2 => 2,
            Self::Vfpv3 | Self::Vfpv3Fp16 | Self::Vfpv3D16 | Self::Neon | Self::NeonFp16 => 3,
            Self::Vfpv4 | Self::Vfpv4D16 | Self::NeonVfpv4 => 4,
            Self::FpArmv8 | Self::NeonFpArmv8 | Self::CryptoNeonFpArmv8 => 5,
        }
    }

    fn neon(self) -> bool {
        matches!(
            self,
            Self::Neon
                | Self::NeonFp16
                | Self::NeonVfpv4
                | Self::NeonFpArmv8
                | Self::CryptoNeonFpArmv8
        )
    }

    fn without_neon(self) -> Self {
        match self {
            Self::Neon => Self::Vfpv3,
            Self::NeonFp16 => Self::Vfpv3Fp16,
            Self::NeonVfpv4 => Self::Vfpv4,
            Self::NeonFpArmv8 | Self::CryptoNeonFpArmv8 => Self::FpArmv8,
            other => other,
        }
    }

    fn half_precision(self) -> bool {
        matches!(self, Self::NeonFp16 | Self::Vfpv3Fp16) || self.vfp_version() >= 4
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ArmFp16Format {
    None,
    Ieee,
    Alternative,
}

impl FromStr for ArmFp16Format {
    type Err = String;

    fn from_str(value: &str) -> Result<Self, Self::Err> {
        match value {
            "none" => Ok(Self::None),
            "ieee" => Ok(Self::Ieee),
            "alternative" => Ok(Self::Alternative),
            _ => Err(format!("unsupported fp16 format: {value}")),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ArmIsa {
    pub version: ArmVersion,
    pub features: ArmFeatures,
    pub fpu: ArmFpu,
    pub fp16_format: ArmFp16Format,
    pub float_abi: ArmFloatAbi,
    pub thumb: bool,
    pub general_regs_only: bool,
    pub strict_align: bool,
}

impl ArmIsa {
    pub fn baseline(environment: TargetEnvironment) -> Self {
        Self::resolve(
            environment,
            None,
            (None, None),
            None,
            None,
            None,
            None,
            false,
            CompilerFlavor::Clang,
        )
    }

    #[expect(
        clippy::too_many_arguments,
        reason = "mirrors TargetIsa::resolve arm options"
    )]
    pub fn resolve(
        environment: TargetEnvironment,
        march: Option<ArmMarch>,
        (fp, simd): (Option<bool>, Option<bool>),
        fpu: Option<ArmFpu>,
        fp16_format: Option<ArmFp16Format>,
        float_abi: Option<ArmFloatAbi>,
        thumb: Option<bool>,
        general_regs_only: bool,
        flavor: CompilerFlavor,
    ) -> Self {
        use ArmFeature::*;
        let rules = Rules::from(flavor);
        let version = march.map_or(ArmVersion::V7, |march| march.version);
        let windows = environment == TargetEnvironment::Msvc;
        let mut features = if windows {
            if version >= ArmVersion::V8 {
                ArmFeatures::of(&[Fp, Simd, Crc])
            } else {
                ArmFeatures::of(&[Fp, Simd])
            }
        } else {
            version.arm32_default_features(rules)
        };
        if let Some(march) = march {
            features = march.selection(rules).apply(features);
        }
        let explicit_fpu = fpu.is_some();
        let has_crypto =
            features.contains(Crypto) || features.contains(Aes) || features.contains(Sha2);
        let default_fpu = match (version >= ArmVersion::V8, windows) {
            (true, false) if has_crypto => ArmFpu::CryptoNeonFpArmv8,
            (true, false) => ArmFpu::NeonFpArmv8,
            (false, false) | (true, true) => ArmFpu::Neon,
            (false, true) => ArmFpu::NeonFp16,
        };
        let fpu = fpu.unwrap_or(default_fpu);
        let fpu = match (fp, simd) {
            (Some(false), _) if !explicit_fpu => ArmFpu::None,
            (_, Some(false)) => fpu.without_neon(),
            _ => fpu,
        };
        if explicit_fpu {
            if fpu == ArmFpu::CryptoNeonFpArmv8 {
                features = features.union(ArmFeatures::of(&[Aes, Sha2, Crypto, CryptoPair]));
            } else if fpu == ArmFpu::None {
                features = features.without(ArmFeatures::of(&[
                    Fp, Simd, Fp16, Dotprod, Bf16, I8mm, Aes, Sha2, Crypto, CryptoPair,
                ]));
            } else if !fpu.neon() {
                features = features.without(ArmFeatures::of(&[
                    Simd, Dotprod, Bf16, I8mm, Aes, Sha2, Crypto, CryptoPair,
                ]));
            } else {
                features = features.without(ArmFeatures::of(&[Aes, Sha2, Crypto, CryptoPair]));
            }
        }
        Self {
            version,
            features,
            fpu,
            fp16_format: fp16_format.unwrap_or(if features.contains(Fp16) {
                ArmFp16Format::Ieee
            } else {
                ArmFp16Format::None
            }),
            float_abi: float_abi.unwrap_or(
                if windows || environment == TargetEnvironment::GnuEabiHf {
                    ArmFloatAbi::Hard
                } else {
                    ArmFloatAbi::SoftFp
                },
            ),
            thumb: windows || thumb.unwrap_or(false),
            general_regs_only,
            strict_align: false,
        }
    }

    pub fn enabled_beyond(self, baseline: Self) -> Vec<&'static str> {
        use ArmFeature::*;
        let mut enabled = Vec::new();
        let mut add = |spelling: &'static str, present: bool, in_baseline: bool| {
            if present && !in_baseline && !enabled.contains(&spelling) {
                enabled.push(spelling);
            }
        };
        for (feature, spelling) in [
            (Simd, "neon"),
            (Fp16, "fullfp16"),
            (Crc, "crc"),
            (Dotprod, "dotprod"),
            (Bf16, "bf16"),
            (I8mm, "i8mm"),
            (Aes, "aes"),
            (Sha2, "sha2"),
        ] {
            add(
                spelling,
                self.features.contains(feature),
                baseline.features.contains(feature),
            );
        }
        if self.features.contains(Crypto) && !baseline.features.contains(Crypto) {
            for spelling in ["aes", "sha2"] {
                add(spelling, true, false);
            }
        }
        enabled
    }

    pub fn has_neon(self) -> bool {
        self.features.contains(ArmFeature::Simd)
    }

    pub fn hard_float(self) -> bool {
        self.float_abi == ArmFloatAbi::Hard
    }

    pub fn predefines(self, flavor: CompilerFlavor) -> Vec<String> {
        let gcc = flavor.is_gcc();
        let number = |hex: u32| {
            if gcc {
                hex.to_string()
            } else {
                format!("{hex:#x}")
            }
        };
        let v8 = self.version >= ArmVersion::V8;
        let idiv = self.version >= ArmVersion::V7VE;
        let fpu = if self.float_abi == ArmFloatAbi::Soft {
            ArmFpu::None
        } else {
            self.fpu
        };
        let vfp = fpu.vfp_version();
        let neon = fpu.neon() && !self.general_regs_only;
        let mut defines = vec![format!("__ARM_ARCH={}", if v8 { 8 } else { 7 })];
        if !(gcc && v8) {
            defines.push(format!(
                "__ARM_FEATURE_COPROC={}",
                number(if v8 { 0x5 } else { 0xf })
            ));
        }
        let mut define = |name: &str, present: bool| {
            if present {
                defines.push(format!("{name}=1"));
            }
        };
        define("__ARM_ARCH_7A__", !v8 && (gcc || !self.version.ve));
        define("__ARM_ARCH_7VE__", !v8 && self.version.ve && !gcc);
        define("__ARM_ARCH_8A__", v8 && (gcc || self.version.minor == 0));
        define("__ARM_ARCH_8_2A__", v8 && !gcc && self.version.minor == 2);
        define("__ARM_ARCH_8_4A__", v8 && !gcc && self.version.minor == 4);
        define("__ARM_ARCH_8_6A__", v8 && !gcc && self.version.minor == 6);
        define("__ARM_ARCH_EXT_IDIV__", idiv);
        define("__ARM_FEATURE_IDIV", idiv);
        define("__ARM_FEATURE_UNALIGNED", !self.strict_align);
        define(
            "__ARM_FEATURE_CRC32",
            self.features.contains(ArmFeature::Crc),
        );
        define("__ARM_FEATURE_DIRECTED_ROUNDING", v8 && !gcc);
        define(
            "__ARM_FEATURE_NUMERIC_MAXMIN",
            v8 && (!gcc || (neon && vfp >= 5)),
        );
        let aes = neon
            && (self.features.contains(ArmFeature::Aes)
                || self.features.contains(ArmFeature::Crypto));
        let sha2 = neon
            && (self.features.contains(ArmFeature::Sha2)
                || self.features.contains(ArmFeature::Crypto));
        define("__ARM_FEATURE_AES", aes);
        define("__ARM_FEATURE_SHA2", sha2);
        define("__ARM_FEATURE_CRYPTO", aes && sha2);
        let fp16_arith = !gcc && self.features.contains(ArmFeature::Fp16) && vfp >= 3 && neon;
        define("__ARM_FEATURE_FP16_SCALAR_ARITHMETIC", fp16_arith);
        define("__ARM_FEATURE_FP16_VECTOR_ARITHMETIC", fp16_arith);
        define(
            "__ARM_FEATURE_DOTPROD",
            !gcc && self.features.contains(ArmFeature::Dotprod) && neon,
        );
        define(
            "__ARM_FEATURE_MATMUL_INT8",
            self.features.contains(ArmFeature::I8mm) && neon,
        );
        let bf16 = !gcc && self.features.contains(ArmFeature::Bf16) && neon;
        define("__ARM_FEATURE_BF16", bf16);
        define("__ARM_FEATURE_BF16_VECTOR_ARITHMETIC", bf16);
        define("__ARM_FEATURE_FMA", vfp >= 4);
        define("__ARM_VFPV2__", vfp >= 2 && !gcc);
        define("__ARM_VFPV3__", vfp >= 3 && !gcc);
        define("__ARM_VFPV4__", vfp >= 4 && !gcc);
        define("__ARM_FPV5__", vfp >= 5 && !gcc);
        define("__ARM_NEON", neon);
        define("__ARM_NEON__", neon);
        define("__ARM_PCS_VFP", self.float_abi == ArmFloatAbi::Hard);
        define(
            "__SOFTFP__",
            self.float_abi == ArmFloatAbi::Soft
                || (vfp == 0 && self.float_abi != ArmFloatAbi::Hard),
        );
        for name in ["__thumb__", "__thumb2__", "__THUMBEL__"] {
            define(name, self.thumb);
        }
        define("__ARM_ASM_SYNTAX_UNIFIED__", gcc && self.thumb);
        define("__ARM_PCS", gcc && self.float_abi != ArmFloatAbi::Hard);
        if vfp >= 2 {
            defines.push(format!(
                "__ARM_FP={}",
                number(if fpu.half_precision() { 0xe } else { 0xc })
            ));
        }
        if neon {
            defines.push(format!(
                "__ARM_NEON_FP={}",
                number(if fpu.half_precision() { 0x6 } else { 0x4 })
            ));
        }
        if gcc && vfp >= 4 {
            for suffix in ["", "F", "F32", "F32x", "F64", "L"] {
                defines.push(format!("__FP_FAST_FMA{suffix}=1"));
            }
        }
        if gcc {
            match self.fp16_format {
                ArmFp16Format::Ieee => {
                    defines.push("__ARM_FP16_FORMAT_IEEE=1".into());
                    defines.push("__ARM_FP16_ARGS=1".into());
                }
                ArmFp16Format::Alternative => {
                    defines.push("__ARM_FP16_FORMAT_ALTERNATIVE=1".into());
                    defines.push("__ARM_FP16_ARGS=1".into());
                }
                ArmFp16Format::None => {}
            }
            let iec = if self.float_abi == ArmFloatAbi::Soft || self.general_regs_only {
                0
            } else {
                2
            };
            defines.push(format!("__GCC_IEC_559={iec}"));
            defines.push(format!("__GCC_IEC_559_COMPLEX={iec}"));
            if iec > 0 {
                defines.extend([
                    "__STDC_IEC_559__=1".into(),
                    "__STDC_IEC_559_COMPLEX__=1".into(),
                    "__STDC_IEC_60559_BFP__=201404L".into(),
                    "__STDC_IEC_60559_COMPLEX__=201404L".into(),
                ]);
            }
        }
        defines
    }
}
