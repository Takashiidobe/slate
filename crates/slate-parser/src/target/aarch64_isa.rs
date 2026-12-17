use crate::compiler_args::CompilerFlavor;
use std::str::FromStr;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ArmFeature {
    Fp,
    Simd,
    Fp16,
    Fp16fml,
    Crc,
    Lse,
    Rcpc,
    Pauth,
    Dotprod,
    Bti,
    Bf16,
    I8mm,
    Mops,
    Cssc,
    Sve,
    Sve2,
    Sve2p1,
    Aes,
    Sha2,
    Crypto,
    CryptoPair,
    Faminmax,
    Lut,
    Fcma,
    Jscvt,
    Frintts,
    Rng,
    Fp8,
    Fp8dot4,
    Fp8dot2,
    Fp8fma,
}

const ALL_FEATURES: &[ArmFeature] = &[
    ArmFeature::Fp,
    ArmFeature::Simd,
    ArmFeature::Fp16,
    ArmFeature::Fp16fml,
    ArmFeature::Crc,
    ArmFeature::Lse,
    ArmFeature::Rcpc,
    ArmFeature::Pauth,
    ArmFeature::Dotprod,
    ArmFeature::Bti,
    ArmFeature::Bf16,
    ArmFeature::I8mm,
    ArmFeature::Mops,
    ArmFeature::Cssc,
    ArmFeature::Sve,
    ArmFeature::Sve2,
    ArmFeature::Sve2p1,
    ArmFeature::Aes,
    ArmFeature::Sha2,
    ArmFeature::Crypto,
    ArmFeature::CryptoPair,
    ArmFeature::Faminmax,
    ArmFeature::Lut,
    ArmFeature::Fcma,
    ArmFeature::Jscvt,
    ArmFeature::Frintts,
    ArmFeature::Rng,
    ArmFeature::Fp8,
    ArmFeature::Fp8dot4,
    ArmFeature::Fp8dot2,
    ArmFeature::Fp8fma,
];

/// clang and gcc resolve the same `-march` string to different feature sets.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(super) enum Rules {
    Clang,
    Gcc,
}

impl From<CompilerFlavor> for Rules {
    fn from(flavor: CompilerFlavor) -> Self {
        match flavor {
            CompilerFlavor::Gcc => Self::Gcc,
            _ => Self::Clang,
        }
    }
}

const MODIFIERS: &[(&str, ArmFeature)] = &[
    ("simd", ArmFeature::Simd),
    ("fp", ArmFeature::Fp),
    ("fp16", ArmFeature::Fp16),
    ("crc", ArmFeature::Crc),
    ("crypto", ArmFeature::Crypto),
    ("aes", ArmFeature::Aes),
    ("sha2", ArmFeature::Sha2),
    ("lse", ArmFeature::Lse),
    ("dotprod", ArmFeature::Dotprod),
    ("sve", ArmFeature::Sve),
    ("sve2", ArmFeature::Sve2),
    ("bf16", ArmFeature::Bf16),
    ("i8mm", ArmFeature::I8mm),
    ("fp16fml", ArmFeature::Fp16fml),
    ("rng", ArmFeature::Rng),
    ("fp8", ArmFeature::Fp8),
    ("fp8dot4", ArmFeature::Fp8dot4),
    ("fp8dot2", ArmFeature::Fp8dot2),
    ("fp8fma", ArmFeature::Fp8fma),
    ("faminmax", ArmFeature::Faminmax),
    ("lut", ArmFeature::Lut),
];

impl ArmFeature {
    fn bit(self) -> u32 {
        1 << self as u32
    }

    fn enables(self, rules: Rules) -> ArmFeatures {
        use ArmFeature::*;
        match self {
            Simd | Fp16 => ArmFeatures::of(&[Fp]),
            Sve if rules == Rules::Gcc => ArmFeatures::of(&[Fp16, Simd, Fcma]),
            Fcma => ArmFeatures::of(&[Simd]),
            Jscvt | Frintts => ArmFeatures::of(&[Fp]),
            Sve => ArmFeatures::of(&[Fp16]),
            Sve2 => ArmFeatures::of(&[Sve]),
            Crypto | Bf16 | I8mm | Dotprod | Aes | Sha2 | Fp8 | Faminmax | Lut => {
                ArmFeatures::of(&[Simd])
            }
            Fp8dot2 | Fp8dot4 | Fp8fma => ArmFeatures::of(&[Fp8]),
            Fp16fml => ArmFeatures::of(&[Simd, Fp16]),
            _ => ArmFeatures::default(),
        }
    }

    fn disables(self, rules: Rules) -> ArmFeatures {
        use ArmFeature::*;
        match (self, rules) {
            (Fp, Rules::Clang) => ArmFeatures::of(&[Simd, Fp16]),
            (Fp, Rules::Gcc) => ArmFeatures::of(&[Simd, Fp16, Bf16, Jscvt, Frintts]),
            (Simd, Rules::Clang) => ArmFeatures::of(&[
                Dotprod, Bf16, I8mm, Aes, Sha2, Crypto, CryptoPair, Fp16fml, Fp8, Fp8dot2, Fp8dot4,
                Fp8fma, Faminmax, Lut,
            ]),
            // gcc keeps bf16 and fp16fml, and only their vector macros need simd
            (Simd, Rules::Gcc) => ArmFeatures::of(&[
                Dotprod, I8mm, Aes, Sha2, Crypto, CryptoPair, Sve, Faminmax, Lut, Fcma, Fp8,
                Fp8dot2, Fp8dot4, Fp8fma,
            ]),
            (feature, _) => feature.disables_under_both(),
        }
    }

    fn disables_under_both(self) -> ArmFeatures {
        use ArmFeature::*;
        match self {
            Fp16 => ArmFeatures::of(&[Sve, Fp16fml]),
            Fp8 => ArmFeatures::of(&[Fp8dot2, Fp8dot4, Fp8fma]),
            Sve => ArmFeatures::of(&[Sve2]),
            Sve2 => ArmFeatures::of(&[Sve2p1]),
            Aes | Sha2 => ArmFeatures::of(&[Crypto, CryptoPair]),
            Crypto | CryptoPair => ArmFeatures::of(&[Aes, Sha2, Crypto, CryptoPair]),
            _ => ArmFeatures::default(),
        }
    }
}

#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
pub struct ArmFeatures(u32);

impl ArmFeatures {
    pub(super) fn of(features: &[ArmFeature]) -> Self {
        Self(
            features
                .iter()
                .fold(0, |bits, feature| bits | feature.bit()),
        )
    }

    pub fn contains(self, feature: ArmFeature) -> bool {
        self.0 & feature.bit() != 0
    }

    pub(super) fn union(self, other: Self) -> Self {
        Self(self.0 | other.0)
    }

    pub(super) fn without(self, other: Self) -> Self {
        Self(self.0 & !other.0)
    }

    fn closure(feature: ArmFeature, step: impl Fn(ArmFeature) -> Self) -> Self {
        let mut closed = Self::of(&[feature]);
        let mut pending = vec![feature];
        while let Some(next) = pending.pop() {
            let reached = step(next);
            for candidate in ALL_FEATURES.iter().copied() {
                if reached.contains(candidate) && !closed.contains(candidate) {
                    closed = closed.union(Self::of(&[candidate]));
                    pending.push(candidate);
                }
            }
        }
        closed
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord)]
pub struct ArmVersion {
    pub(super) major: u8,
    pub(super) minor: u8,
    pub(super) ve: bool,
}

impl ArmVersion {
    pub const V7: Self = Self {
        major: 7,
        minor: 0,
        ve: false,
    };
    pub const V7VE: Self = Self {
        major: 7,
        minor: 0,
        ve: true,
    };
    pub const V8: Self = Self {
        major: 8,
        minor: 0,
        ve: false,
    };

    fn v8_equivalent(self) -> u8 {
        match self.major {
            9 => 5 + self.minor,
            _ => self.minor,
        }
    }

    fn is_v8(self, minimum: u8) -> bool {
        self.major >= 8 && self.v8_equivalent() >= minimum
    }

    fn fp16_implies_fp16fml(self) -> bool {
        self.major == 8 && self.minor >= 4
    }

    fn default_features(self, rules: Rules) -> ArmFeatures {
        use ArmFeature::*;
        let gcc = rules == Rules::Gcc;
        let mut features = ArmFeatures::of(&[Fp, Simd]);
        for (minimum, added, present) in [
            (1, &[Crc, Lse][..], true),
            (3, &[Rcpc, Pauth, Fcma, Jscvt], true),
            (4, &[Dotprod], true),
            (5, &[Bti, Frintts], true),
            (6, &[Bf16, I8mm], true),
            (8, &[Mops], !gcc),
            (9, &[Cssc], !gcc),
            (10, &[Faminmax, Lut], gcc),
        ] {
            if present && self.is_v8(minimum) {
                features = features.union(ArmFeatures::of(added));
            }
        }
        if self.major == 9 {
            features = features.union(ArmFeatures::of(&[Fp16, Sve, Sve2]));
            if gcc {
                features = features.union(ArmFeatures::of(&[Fp16fml]));
            }
        }
        if self.major == 9 && self.minor >= 4 {
            features = features.union(ArmFeatures::of(&[Sve2p1]));
        }
        features
    }

    pub(super) fn arm32_default_features(self, rules: Rules) -> ArmFeatures {
        use ArmFeature::*;
        let mut features = ArmFeatures::of(&[Fp, Simd]);
        if self.major < 8 {
            return features;
        }
        if rules == Rules::Clang {
            features = features.union(ArmFeatures::of(&[Crc, Aes, Sha2, Crypto, CryptoPair]));
            if self.minor >= 4 {
                features = features.union(ArmFeatures::of(&[Dotprod]));
            }
            if self.minor >= 6 {
                features = features.union(ArmFeatures::of(&[Bf16, I8mm]));
            }
        } else if self.minor >= 1 {
            features = features.union(ArmFeatures::of(&[Crc]));
        }
        features
    }
}

impl FromStr for ArmVersion {
    type Err = String;

    fn from_str(name: &str) -> Result<Self, Self::Err> {
        if name == "armv7ve" {
            return Ok(Self::V7VE);
        }
        let version = name
            .strip_prefix("armv")
            .and_then(|rest| rest.strip_suffix("-a"))
            .ok_or_else(|| format!("unsupported Arm architecture: {name}"))?;
        let (major, minor) = version.split_once('.').unwrap_or((version, "0"));
        let parsed = match (major.parse::<u8>(), minor.parse::<u8>()) {
            (Ok(major), Ok(minor)) => Self {
                major,
                minor,
                ve: false,
            },
            _ => return Err(format!("unsupported Arm architecture: {name}")),
        };
        let supported = match parsed.major {
            7 => parsed.minor == 0,
            8 => parsed.minor <= 9,
            9 => parsed.minor <= 6,
            _ => false,
        };
        if supported {
            Ok(parsed)
        } else {
            Err(format!("unsupported Arm architecture: {name}"))
        }
    }
}

#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
pub(super) struct Selection {
    enabled: ArmFeatures,
    disabled: ArmFeatures,
}

impl Selection {
    pub(super) fn set(
        &mut self,
        version: ArmVersion,
        feature: ArmFeature,
        enabled: bool,
        rules: Rules,
    ) {
        if enabled {
            let mut added = ArmFeatures::closure(feature, |next| next.enables(rules));
            if added.contains(ArmFeature::Fp16) && version.fp16_implies_fp16fml() {
                added = added.union(ArmFeatures::closure(ArmFeature::Fp16fml, |next| {
                    next.enables(rules)
                }));
            }
            if self.enabled.union(added).contains(ArmFeature::Aes)
                && self.enabled.union(added).contains(ArmFeature::Sha2)
            {
                added = added.union(ArmFeatures::of(&[ArmFeature::CryptoPair]));
            }
            self.enabled = self.enabled.union(added);
            self.disabled = self.disabled.without(added);
        } else {
            let paired = self.enabled.contains(ArmFeature::Crypto)
                || self.enabled.contains(ArmFeature::CryptoPair);
            let removed = if !paired && matches!(feature, ArmFeature::Aes | ArmFeature::Sha2) {
                ArmFeatures::of(&[feature]).union(feature.disables(rules))
            } else {
                ArmFeatures::closure(feature, |next| next.disables(rules))
            };
            self.disabled = self.disabled.union(removed);
            self.enabled = self.enabled.without(removed);
        }
    }

    pub(super) fn apply(self, defaults: ArmFeatures) -> ArmFeatures {
        defaults.union(self.enabled).without(self.disabled)
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ArmMarch {
    pub version: ArmVersion,
    clang: Selection,
    gcc: Selection,
    fp: Option<bool>,
    simd: Option<bool>,
    arm32_unsupported_modifiers: bool,
}

impl ArmMarch {
    fn plain(version: ArmVersion) -> Self {
        Self {
            version,
            clang: Selection::default(),
            gcc: Selection::default(),
            fp: None,
            simd: None,
            arm32_unsupported_modifiers: false,
        }
    }

    pub fn with_features(major: u8, minor: u8, features: &[ArmFeature]) -> Self {
        let mut march = Self::plain(ArmVersion {
            major,
            minor,
            ve: false,
        });
        for &feature in features {
            march.clang.set(march.version, feature, true, Rules::Clang);
            march.gcc.set(march.version, feature, true, Rules::Gcc);
            if !is_arm32_feature(feature) {
                march.arm32_unsupported_modifiers = true;
            }
        }
        march
    }

    pub fn arm32_fp_simd(self) -> Option<(Option<bool>, Option<bool>)> {
        let valid_version = matches!(self.version, ArmVersion::V7 | ArmVersion::V7VE)
            || (self.version.major == 8 && matches!(self.version.minor, 0 | 2 | 4 | 6));
        (valid_version && !self.arm32_unsupported_modifiers).then_some((self.fp, self.simd))
    }

    pub(super) fn selection(self, rules: Rules) -> Selection {
        match rules {
            Rules::Clang => self.clang,
            Rules::Gcc => self.gcc,
        }
    }
}

fn is_arm32_feature(feature: ArmFeature) -> bool {
    use ArmFeature::*;
    matches!(
        feature,
        Fp | Simd | Crc | Crypto | Aes | Sha2 | Fp16 | Dotprod | I8mm | Bf16
    )
}

impl FromStr for ArmMarch {
    type Err = String;

    fn from_str(value: &str) -> Result<Self, Self::Err> {
        let mut parts = value.split('+');
        let mut march = Self::plain(parts.next().unwrap_or_default().parse()?);
        for modifier in parts {
            let (name, enabled) = match modifier.strip_prefix("no") {
                Some(name) => (name, false),
                None => (modifier, true),
            };
            let feature = MODIFIERS
                .iter()
                .find(|(spelling, _)| *spelling == name)
                .map(|(_, feature)| *feature)
                .ok_or_else(|| format!("unsupported AArch64 extension: {modifier}"))?;
            march
                .clang
                .set(march.version, feature, enabled, Rules::Clang);
            march.gcc.set(march.version, feature, enabled, Rules::Gcc);
            match feature {
                ArmFeature::Fp => march.fp = Some(enabled),
                ArmFeature::Simd => march.simd = Some(enabled),
                other if !is_arm32_feature(other) => march.arm32_unsupported_modifiers = true,
                _ => {}
            }
        }
        Ok(march)
    }
}

#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
pub struct BranchProtection {
    pub return_address_signing: Option<ReturnAddressSigning>,
    pub bti: bool,
    pub gcs: bool,
}

#[derive(Debug, Default, Clone, Copy, PartialEq, Eq)]
pub struct ReturnAddressSigning {
    pub b_key: bool,
    pub leaf: bool,
    pub pc: bool,
}

impl BranchProtection {
    fn pac_default(self) -> Option<u8> {
        let signing = self.return_address_signing?;
        Some(
            if signing.b_key { 2 } else { 1 }
                | u8::from(signing.leaf) << 2
                | u8::from(signing.pc) << 3,
        )
    }

    fn predefines(self, defines: &mut Vec<String>) {
        if self.bti {
            defines.push("__ARM_FEATURE_BTI_DEFAULT=1".into());
        }
        if self.gcs {
            defines.push("__ARM_FEATURE_GCS_DEFAULT=1".into());
        }
        if let Some(pac) = self.pac_default() {
            defines.push(format!("__ARM_FEATURE_PAC_DEFAULT={pac}"));
        }
    }
}

impl FromStr for BranchProtection {
    type Err = String;

    fn from_str(value: &str) -> Result<Self, Self::Err> {
        let unsupported = || format!("unsupported branch protection: {value}");
        match value {
            "none" => return Ok(Self::default()),
            "standard" => {
                return Ok(Self {
                    return_address_signing: Some(ReturnAddressSigning::default()),
                    bti: true,
                    gcs: true,
                });
            }
            _ => {}
        }
        let mut protection = Self::default();
        let mut parts = value.split('+').peekable();
        while let Some(part) = parts.next() {
            match part {
                "bti" if !protection.bti => protection.bti = true,
                "gcs" if !protection.gcs => protection.gcs = true,
                "pac-ret" if protection.return_address_signing.is_none() => {
                    let mut signing = ReturnAddressSigning::default();
                    while let Some(&modifier) = parts.peek() {
                        match modifier {
                            "leaf" if !signing.leaf => signing.leaf = true,
                            "b-key" if !signing.b_key => signing.b_key = true,
                            "pc" if !signing.pc => signing.pc = true,
                            _ => break,
                        }
                        parts.next();
                    }
                    protection.return_address_signing = Some(signing);
                }
                _ => return Err(unsupported()),
            }
        }
        Ok(protection)
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SveVectorBits {
    Scalable,
    Fixed(u32),
}

impl FromStr for SveVectorBits {
    type Err = String;

    fn from_str(value: &str) -> Result<Self, Self::Err> {
        if value == "scalable" {
            return Ok(Self::Scalable);
        }
        match value.parse::<u32>() {
            Ok(bits) if (128..=2048).contains(&bits) && bits.is_power_of_two() => {
                Ok(Self::Fixed(bits))
            }
            _ => Err(format!("unsupported SVE vector length: {value}")),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct AArch64Isa {
    pub version: ArmVersion,
    pub features: ArmFeatures,
    pub sve_vector_bits: Option<SveVectorBits>,
    pub branch_protection: BranchProtection,
    pub strict_align: bool,
}

impl AArch64Isa {
    pub fn baseline() -> Self {
        Self::resolve(
            None,
            None,
            false,
            BranchProtection::default(),
            CompilerFlavor::Clang,
        )
    }

    pub fn resolve(
        march: Option<ArmMarch>,
        sve_vector_bits: Option<SveVectorBits>,
        general_regs_only: bool,
        branch_protection: BranchProtection,
        flavor: CompilerFlavor,
    ) -> Self {
        let rules = Rules::from(flavor);
        let march = march.unwrap_or(ArmMarch::plain(ArmVersion::V8));
        let mut selection = march.selection(rules);
        if general_regs_only {
            for feature in [ArmFeature::Fp, ArmFeature::Simd, ArmFeature::Crypto] {
                selection.set(march.version, feature, false, rules);
            }
        }
        Self {
            version: march.version,
            features: selection.apply(march.version.default_features(rules)),
            sve_vector_bits,
            branch_protection,
            strict_align: false,
        }
    }

    pub fn enabled_beyond(self, baseline: Self) -> Vec<&'static str> {
        use ArmFeature::*;
        let has = |isa: Self, feature| isa.features.contains(feature);
        let crypto = |isa: Self| has(isa, Crypto);
        let crypto_v84 = |isa: Self| crypto(isa) && isa.version.is_v8(4);
        let mut enabled = Vec::new();
        let mut add = |spelling: &'static str, present: bool, in_baseline: bool| {
            if present && !in_baseline && !enabled.contains(&spelling) {
                enabled.push(spelling);
            }
        };
        add("v8.1a", self.version.is_v8(1), baseline.version.is_v8(1));
        for (feature, spelling) in [
            (Simd, "neon"),
            (Fp16, "fullfp16"),
            (Fp16fml, "fp16fml"),
            (Crc, "crc"),
            (Lse, "lse"),
            (Rcpc, "rcpc"),
            (Dotprod, "dotprod"),
            (Bti, "bti"),
            (Bf16, "bf16"),
            (I8mm, "i8mm"),
            (Mops, "mops"),
            (Cssc, "cssc"),
            (Sve, "sve"),
            (Sve2, "sve2"),
            (Sve2p1, "sve2p1"),
            (Aes, "aes"),
            (Sha2, "sha2"),
            (Faminmax, "faminmax"),
            (Lut, "lut"),
            (Fcma, "complxnum"),
            (Jscvt, "jsconv"),
            (Frintts, "fptoint"),
            (Rng, "rand"),
            (Fp8, "fp8"),
            (Fp8dot4, "fp8dot4"),
            (Fp8dot2, "fp8dot2"),
            (Fp8fma, "fp8fma"),
        ] {
            add(spelling, has(self, feature), has(baseline, feature));
        }
        add("aes", crypto(self), crypto(baseline) || has(baseline, Aes));
        add(
            "sha2",
            crypto(self),
            crypto(baseline) || has(baseline, Sha2),
        );
        add("sha3", crypto_v84(self), crypto_v84(baseline));
        add("sm4", crypto_v84(self), crypto_v84(baseline));
        enabled
    }

    pub fn predefines(self, flavor: CompilerFlavor, iso_flt_eval_method: bool) -> Vec<String> {
        match flavor {
            CompilerFlavor::Gcc => self.gcc_predefines(iso_flt_eval_method),
            _ => self.clang_predefines(),
        }
    }

    fn clang_predefines(self) -> Vec<String> {
        use ArmFeature::*;
        let has = |feature| self.features.contains(feature);
        let version = self.version;
        let mut defines = vec![format!("__ARM_ARCH={}", version.major)];
        let mut define = |name: &str, present: bool| {
            if present {
                defines.push(format!("{name}=1"));
            }
        };
        define("__ARM_FEATURE_QRDMX", version.is_v8(1));
        define("__ARM_FEATURE_COMPLEX", version.is_v8(3));
        define("__ARM_FEATURE_JCVT", version.is_v8(3));
        define("__ARM_FEATURE_FRINT", version.is_v8(5));
        define("__ARM_FEATURE_UNALIGNED", !self.strict_align);
        for (feature, name) in [
            (Rcpc, "__ARM_FEATURE_RCPC"),
            (Pauth, "__ARM_FEATURE_PAUTH"),
            (Bti, "__ARM_FEATURE_BTI"),
            (Mops, "__ARM_FEATURE_MOPS"),
            (Cssc, "__ARM_FEATURE_CSSC"),
            (Crc, "__ARM_FEATURE_CRC32"),
            (Lse, "__ARM_FEATURE_ATOMICS"),
            (Dotprod, "__ARM_FEATURE_DOTPROD"),
            (I8mm, "__ARM_FEATURE_MATMUL_INT8"),
            (Sve2, "__ARM_FEATURE_SVE2"),
            (Sve2p1, "__ARM_FEATURE_SVE2p1"),
            (Fp16, "__ARM_FEATURE_FP16_SCALAR_ARITHMETIC"),
            (Rng, "__ARM_FEATURE_RNG"),
            (Fp8, "__ARM_FEATURE_FP8"),
            (Fp8dot4, "__ARM_FEATURE_FP8DOT4"),
            (Fp8dot2, "__ARM_FEATURE_FP8DOT2"),
            (Fp8fma, "__ARM_FEATURE_FP8FMA"),
        ] {
            define(name, has(feature));
        }
        define("__ARM_NEON", has(Simd));
        define(
            "__ARM_FEATURE_FP16_VECTOR_ARITHMETIC",
            has(Simd) && has(Fp16),
        );
        define("__ARM_FEATURE_FP16_FML", has(Simd) && has(Fp16fml));
        for name in [
            "__ARM_FEATURE_BF16",
            "__ARM_FEATURE_BF16_SCALAR_ARITHMETIC",
            "__ARM_FEATURE_BF16_VECTOR_ARITHMETIC",
            "__ARM_BF16_FORMAT_ALTERNATIVE",
        ] {
            define(name, has(Bf16));
        }
        let sve = has(Sve) && has(Simd);
        define("__ARM_FEATURE_SVE", sve);
        define("__ARM_FEATURE_SVE_BF16", sve && has(Bf16));
        define("__ARM_FEATURE_SVE_MATMUL_INT8", sve && has(I8mm));
        let aes = has(Aes) || has(Crypto);
        let sha2 = has(Sha2) || has(Crypto);
        define("__ARM_FEATURE_AES", aes);
        define("__ARM_FEATURE_SHA2", sha2);
        define("__ARM_FEATURE_CRYPTO", aes && sha2);
        for name in [
            "__ARM_FEATURE_SHA3",
            "__ARM_FEATURE_SHA512",
            "__ARM_FEATURE_SM3",
            "__ARM_FEATURE_SM4",
        ] {
            define(name, has(Crypto) && version.is_v8(4));
        }
        if has(Fp) {
            defines.push("__ARM_FP=0xE".into());
        }
        if has(Simd) {
            defines.push("__ARM_NEON_FP=0xE".into());
        }
        if sve {
            defines.push("__ARM_FEATURE_SVE_VECTOR_OPERATORS=2".into());
        }
        if let Some(SveVectorBits::Fixed(bits)) = self.sve_vector_bits {
            defines.push(format!("__ARM_FEATURE_SVE_BITS={bits}"));
        }
        self.branch_protection.predefines(&mut defines);
        defines
    }

    fn gcc_predefines(self, iso_flt_eval_method: bool) -> Vec<String> {
        use ArmFeature::*;
        let has = |feature| self.features.contains(feature);
        let version = self.version;
        let (fp, simd) = (has(Fp), has(Simd));
        let sve = has(Sve);
        let mut defines = vec![format!("__ARM_ARCH={}", version.major)];
        let mut define = |name: &str, present: bool| {
            if present {
                defines.push(format!("{name}=1"));
            }
        };
        define("__ARM_FEATURE_QRDMX", simd && version.is_v8(1));
        define("__ARM_FEATURE_UNALIGNED", true);
        for (feature, name) in [
            (Fcma, "__ARM_FEATURE_COMPLEX"),
            (Jscvt, "__ARM_FEATURE_JCVT"),
            (Frintts, "__ARM_FEATURE_FRINT"),
            (Rcpc, "__ARM_FEATURE_RCPC"),
            (Pauth, "__ARM_FEATURE_PAUTH"),
            (Bti, "__ARM_FEATURE_BTI"),
            (Crc, "__ARM_FEATURE_CRC32"),
            (Lse, "__ARM_FEATURE_ATOMICS"),
            (Dotprod, "__ARM_FEATURE_DOTPROD"),
            (I8mm, "__ARM_FEATURE_MATMUL_INT8"),
            (Sve, "__ARM_FEATURE_SVE"),
            (Sve2, "__ARM_FEATURE_SVE2"),
            (Sve2p1, "__ARM_FEATURE_SVE2p1"),
            (Fp16, "__ARM_FEATURE_FP16_SCALAR_ARITHMETIC"),
            (Bf16, "__ARM_FEATURE_BF16"),
            (Bf16, "__ARM_FEATURE_BF16_SCALAR_ARITHMETIC"),
            (Faminmax, "__ARM_FEATURE_FAMINMAX"),
            (Lut, "__ARM_FEATURE_LUT"),
            (Rng, "__ARM_FEATURE_RNG"),
            (Fp8, "__ARM_FEATURE_FP8"),
            (Fp8dot4, "__ARM_FEATURE_FP8DOT4"),
            (Fp8dot2, "__ARM_FEATURE_FP8DOT2"),
            (Fp8fma, "__ARM_FEATURE_FP8FMA"),
            (Fp, "__ARM_FEATURE_FMA"),
            (Fp, "__ARM_FP16_ARGS"),
            (Fp, "__ARM_FP16_FORMAT_IEEE"),
            (Fp, "__FP_FAST_FMA"),
            (Fp, "__FP_FAST_FMAF"),
            (Fp, "__FP_FAST_FMAF32"),
            (Fp, "__FP_FAST_FMAF32x"),
            (Fp, "__FP_FAST_FMAF64"),
            (Fp, "__STDC_IEC_559__"),
            (Fp, "__STDC_IEC_559_COMPLEX__"),
            (Simd, "__ARM_NEON"),
            (Simd, "__ARM_FEATURE_NUMERIC_MAXMIN"),
        ] {
            define(name, has(feature));
        }
        define("__ARM_FEATURE_FP16_VECTOR_ARITHMETIC", simd && has(Fp16));
        define("__ARM_FEATURE_FP16_FML", simd && has(Fp16fml));
        define("__ARM_FEATURE_BF16_VECTOR_ARITHMETIC", simd && has(Bf16));
        define("__ARM_FEATURE_SVE_BF16", sve && has(Bf16));
        define("__ARM_FEATURE_SVE_MATMUL_INT8", sve && has(I8mm));
        let aes = has(Aes) || has(Crypto);
        let sha2 = has(Sha2) || has(Crypto);
        define("__ARM_FEATURE_AES", aes);
        define("__ARM_FEATURE_SHA2", sha2);
        define("__ARM_FEATURE_CRYPTO", aes && sha2);
        if fp {
            defines.push("__ARM_FP=14".into());
            defines.push("__STDC_IEC_60559_BFP__=201404L".into());
            defines.push("__STDC_IEC_60559_COMPLEX__=201404L".into());
        }
        let iec_559 = if fp { 2 } else { 0 };
        defines.push(format!("__GCC_IEC_559={iec_559}"));
        defines.push(format!("__GCC_IEC_559_COMPLEX={iec_559}"));
        let eval_method = if has(Fp16) { 16 } else { 0 };
        let iso_eval_method = if iso_flt_eval_method { 0 } else { eval_method };
        defines.push(format!("__FLT_EVAL_METHOD__={iso_eval_method}"));
        defines.push(format!("__FLT_EVAL_METHOD_C99__={eval_method}"));
        defines.push(format!("__FLT_EVAL_METHOD_TS_18661_3__={eval_method}"));
        let destructive_size = if version.major == 9 { 64 } else { 256 };
        defines.push(format!("__GCC_DESTRUCTIVE_SIZE={destructive_size}"));
        self.branch_protection.predefines(&mut defines);
        if sve {
            let (bits, operators) = match self.sve_vector_bits {
                Some(SveVectorBits::Fixed(bits)) => (bits, 1),
                _ => (0, 2),
            };
            defines.push(format!("__ARM_FEATURE_SVE_BITS={bits}"));
            defines.push(format!("__ARM_FEATURE_SVE_VECTOR_OPERATORS={operators}"));
            defines.push(format!("__ARM_FEATURE_SVE_PREDICATE_OPERATORS={operators}"));
        }
        defines
    }
}
