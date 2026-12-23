use super::*;
use slate_ir::target_info::TargetFamily;

const X86_FEATURES: &[(&str, &str, Option<rust::Feature>)] = &[
    ("adx", "adx", None),
    ("aes", "aes", None),
    (
        "amx-avx512",
        "amx-avx512",
        Some(rust::Feature::X86AmxIntrinsics),
    ),
    (
        "amx-bf16",
        "amx-bf16",
        Some(rust::Feature::X86AmxIntrinsics),
    ),
    (
        "amx-complex",
        "amx-complex",
        Some(rust::Feature::X86AmxIntrinsics),
    ),
    (
        "amx-fp16",
        "amx-fp16",
        Some(rust::Feature::X86AmxIntrinsics),
    ),
    ("amx-fp8", "amx-fp8", Some(rust::Feature::X86AmxIntrinsics)),
    (
        "amx-int8",
        "amx-int8",
        Some(rust::Feature::X86AmxIntrinsics),
    ),
    (
        "amx-movrs",
        "amx-movrs",
        Some(rust::Feature::X86AmxIntrinsics),
    ),
    (
        "amx-tile",
        "amx-tile",
        Some(rust::Feature::X86AmxIntrinsics),
    ),
    ("avx", "avx", None),
    (
        "avx10.1",
        "avx10.1",
        Some(rust::Feature::Avx10TargetFeature),
    ),
    (
        "avx10.2",
        "avx10.2",
        Some(rust::Feature::Avx10TargetFeature),
    ),
    ("avx2", "avx2", None),
    ("avx512bf16", "avx512bf16", None),
    ("avx512bitalg", "avx512bitalg", None),
    ("avx512bw", "avx512bw", None),
    ("avx512cd", "avx512cd", None),
    ("avx512dq", "avx512dq", None),
    ("avx512f", "avx512f", None),
    ("avx512fp16", "avx512fp16", None),
    ("avx512ifma", "avx512ifma", None),
    ("avx512vbmi", "avx512vbmi", None),
    ("avx512vbmi2", "avx512vbmi2", None),
    ("avx512vl", "avx512vl", None),
    ("avx512vnni", "avx512vnni", None),
    ("avx512vp2intersect", "avx512vp2intersect", None),
    ("avx512vpopcntdq", "avx512vpopcntdq", None),
    ("avxifma", "avxifma", None),
    ("avxneconvert", "avxneconvert", None),
    ("avxvnni", "avxvnni", None),
    ("avxvnniint16", "avxvnniint16", None),
    ("avxvnniint8", "avxvnniint8", None),
    ("bmi", "bmi1", None),
    ("bmi2", "bmi2", None),
    (
        "clflushopt",
        "clflushopt",
        Some(rust::Feature::ClflushoptTargetFeature),
    ),
    ("crc32", "sse4.2", None),
    ("cx16", "cmpxchg16b", None),
    ("f16c", "f16c", None),
    ("fma", "fma", None),
    ("fma4", "fma4", Some(rust::Feature::Fma4TargetFeature)),
    ("fxsr", "fxsr", None),
    ("gfni", "gfni", None),
    ("kl", "kl", None),
    ("lzcnt", "lzcnt", None),
    ("movbe", "movbe", None),
    (
        "movdir64b",
        "movdir64b",
        Some(rust::Feature::Movdir64bTargetFeature),
    ),
    (
        "movdiri",
        "movdiri",
        Some(rust::Feature::MovdiriTargetFeature),
    ),
    ("movrs", "movrs", Some(rust::Feature::MovrsTargetFeature)),
    ("pclmul", "pclmulqdq", None),
    ("popcnt", "popcnt", None),
    ("rdrnd", "rdrand", None),
    ("rdseed", "rdseed", None),
    ("rtm", "rtm", Some(rust::Feature::RtmTargetFeature)),
    ("sha", "sha", None),
    ("sha512", "sha512", None),
    ("sm3", "sm3", None),
    ("sm4", "sm4", None),
    ("sse", "sse", None),
    ("sse2", "sse2", None),
    ("sse3", "sse3", None),
    ("sse4.1", "sse4.1", None),
    ("sse4.2", "sse4.2", None),
    ("sse4a", "sse4a", None),
    ("ssse3", "ssse3", None),
    ("tbm", "tbm", None),
    ("vaes", "vaes", None),
    ("vpclmulqdq", "vpclmulqdq", None),
    ("widekl", "widekl", None),
    ("xop", "xop", Some(rust::Feature::XopTargetFeature)),
    ("xsave", "xsave", None),
    ("xsavec", "xsavec", None),
    ("xsaveopt", "xsaveopt", None),
    ("xsaves", "xsaves", None),
];

const AARCH64_FEATURES: &[(&str, &[&str])] = &[
    ("aes", &["aes"]),
    ("bf16", &["bf16"]),
    ("bti", &["bti"]),
    ("complxnum", &["fcma"]),
    ("crc", &["crc"]),
    ("cssc", &["cssc"]),
    ("dotprod", &["dotprod"]),
    ("f32mm", &["f32mm"]),
    ("f64mm", &["f64mm"]),
    ("faminmax", &["faminmax"]),
    ("fp16", &["fp16"]),
    ("fp16fml", &["fhm"]),
    ("fp8", &["fp8"]),
    ("fp8dot2", &["fp8dot2"]),
    ("fp8dot4", &["fp8dot4"]),
    ("fp8fma", &["fp8fma"]),
    ("fptoint", &["frintts"]),
    ("fullfp16", &["fp16"]),
    ("i8mm", &["i8mm"]),
    ("jsconv", &["jsconv"]),
    ("lse", &["lse"]),
    ("lut", &["lut"]),
    ("mops", &["mops"]),
    ("neon", &["neon"]),
    ("rand", &["rand"]),
    ("rcpc", &["rcpc"]),
    ("rcpc3", &["rcpc3"]),
    ("rdm", &["rdm"]),
    ("rdma", &["rdm"]),
    ("rng", &["rand"]),
    ("sha2", &["sha2"]),
    ("sha3", &["sha3"]),
    ("simd", &["neon"]),
    ("sm4", &["sm4"]),
    ("sme", &["sme"]),
    ("sme2", &["sme2"]),
    ("sve", &["sve"]),
    ("sve2", &["sve2"]),
    ("sve2-aes", &["sve2-aes"]),
    ("sve2-bitperm", &["sve2-bitperm"]),
    ("sve2-sha3", &["sve2-sha3"]),
    ("sve2-sm4", &["sve2-sm4"]),
    ("sve2p1", &["sve2p1"]),
    ("v8.1a", &["rdm"]),
    ("v8.3a", &["fcma", "jsconv"]),
    ("v8.5a", &["frintts"]),
];

const ARM32_FEATURES: &[(&str, &[&str])] = &[
    ("aes", &["aes"]),
    ("bf16", &["bf16"]),
    ("crc", &["crc"]),
    ("dotprod", &["dotprod"]),
    ("dsp", &["dsp"]),
    (
        "fpu=crypto-neon-fp-armv8",
        &["neon", "fp-armv8", "aes", "sha2"],
    ),
    ("fpu=fp-armv8", &["fp-armv8"]),
    ("fpu=neon", &["neon"]),
    ("fpu=neon-fp-armv8", &["neon", "fp-armv8"]),
    ("fpu=neon-vfpv3", &["neon"]),
    ("fpu=neon-vfpv4", &["neon", "vfp4"]),
    ("fpu=vfp", &["vfp2"]),
    ("fpu=vfpv3", &["vfp3"]),
    ("fpu=vfpv4", &["vfp4"]),
    ("fullfp16", &["fp16"]),
    ("i8mm", &["i8mm"]),
    ("neon", &["neon"]),
    ("sha2", &["sha2"]),
];

fn arm32_arch_features(arch: &str) -> Option<Vec<&'static str>> {
    let mut parts = arch.split('+');
    let base = parts.next()?.strip_prefix("armv")?.strip_suffix("-a")?;
    let mut features = vec![match base.split('.').next()? {
        "7" => "v7",
        "8" => "v8",
        _ => return None,
    }];
    for extension in parts {
        let extension = match extension {
            "simd" => "neon",
            "crypto" => "fpu=crypto-neon-fp-armv8",
            extension => extension,
        };
        let (_, rustc) = ARM32_FEATURES.iter().find(|(name, _)| *name == extension)?;
        for feature in *rustc {
            if !features.contains(feature) {
                features.push(feature);
            }
        }
    }
    Some(features)
}

fn arm32_llvm_only(name: &str) -> bool {
    name.strip_prefix('v')
        .is_some_and(|version| version.ends_with('a') && version.contains('.'))
}

const AARCH64_UNSTABLE_FEATURES: &[&str] = &[
    "cssc", "faminmax", "fp8", "fp8dot2", "fp8dot4", "fp8fma", "lut", "mops", "rcpc3", "sme",
    "sme2", "sve2p1",
];

const X86_UNDETECTABLE_FEATURES: &[&str] = &["fma4", "crc32"];

const X86_LLVM_ONLY_FEATURES: &[&str] = &[
    "amx-tf32",
    "cldemote",
    "clwb",
    "clzero",
    "enqcmd",
    "fsgsbase",
    "hreset",
    "invpcid",
    "lwp",
    "mmx",
    "mwaitx",
    "pconfig",
    "pku",
    "prefetchi",
    "ptwrite",
    "raoint",
    "rdpid",
    "rdpru",
    "serialize",
    "sgx",
    "shstk",
    "tsxldtrk",
    "uintr",
    "usermsr",
    "waitpkg",
    "wbnoinvd",
];

fn x86_llvm_only(name: &str) -> bool {
    X86_LLVM_ONLY_FEATURES.contains(&name.trim())
}

fn rustc_x86_feature(clang: &str) -> Option<(&'static str, Option<rust::Feature>)> {
    X86_FEATURES
        .iter()
        .find_map(|(name, rustc, gate)| (*name == clang).then_some((*rustc, *gate)))
}

fn feature_gate(family: TargetFamily, rustc: &str) -> Option<rust::Feature> {
    match family {
        TargetFamily::AArch64 => AARCH64_UNSTABLE_FEATURES
            .contains(&rustc)
            .then_some(rust::Feature::Aarch64UnstableTargetFeature),
        TargetFamily::Arm32 => Some(rust::Feature::ArmTargetFeature),
        family if family.is_x86() => X86_FEATURES
            .iter()
            .find_map(|(_, name, gate)| (*name == rustc).then_some(*gate)?),
        _ => None,
    }
}

pub(super) fn unit_target_features(target: &TargetInfo) -> Vec<&'static str> {
    let spellings: Vec<&'static str> = match target.isa {
        slate_ir::target::isa::TargetIsa::X86(isa) => isa
            .enabled_beyond(slate_ir::target::x86_isa::X86Isa::baseline(target.family))
            .collect(),
        slate_ir::target::isa::TargetIsa::AArch64(isa) => {
            isa.enabled_beyond(slate_ir::target::aarch64_isa::AArch64Isa::baseline())
        }
        slate_ir::target::isa::TargetIsa::Arm(isa) => isa.enabled_beyond(
            slate_ir::target::arm_isa::ArmIsa::baseline(target.environment),
        ),
    };
    let mut features = Vec::new();
    for rustc in spellings
        .into_iter()
        .filter_map(|spelling| rustc_features(target.family, spelling))
        .flatten()
    {
        if !features.contains(rustc) {
            features.push(*rustc);
        }
    }
    features.sort_unstable();
    features
}

// rustc refuses vector records in a C signature unless neon is on, and its armv7 baseline has none
pub(crate) fn uses_neon_records(module: &ir::Module) -> bool {
    let slate_ir::target::isa::TargetIsa::Arm(isa) = module.target.isa else {
        return false;
    };
    isa.has_neon()
        && module
            .types
            .iter()
            .any(|definition| match &definition.kind {
                ir::TypeDefinitionKind::Record {
                    fields: Some(fields),
                    ..
                } => fields.iter().any(|field| holds_vector(module, &field.ty)),
                _ => false,
            })
}

fn holds_vector(module: &ir::Module, ty: &ir::Type) -> bool {
    match ty {
        ir::Type::Vector { .. } => true,
        ir::Type::Array { element, .. } => holds_vector(module, element),
        ir::Type::Defined(id) => match &module.types[id.0 as usize].kind {
            ir::TypeDefinitionKind::Alias(inner) => holds_vector(module, inner),
            _ => false,
        },
        _ => false,
    }
}

fn rustc_features(family: TargetFamily, name: &str) -> Option<&'static [&'static str]> {
    match family {
        TargetFamily::AArch64 => rustc_aarch64_feature(name.strip_prefix('+').unwrap_or(name)),
        TargetFamily::Arm32 => ARM32_FEATURES
            .iter()
            .find_map(|(name_, rustc)| (*name_ == name).then_some(*rustc)),
        family if family.is_x86() && name == "general-regs-only" => Some(&[]),
        family if family.is_x86() => X86_FEATURES
            .iter()
            .find(|(clang, _, _)| *clang == name)
            .map(|(_, rustc, _)| std::slice::from_ref(rustc)),
        _ => None,
    }
}

fn rustc_aarch64_feature(clang: &str) -> Option<&'static [&'static str]> {
    AARCH64_FEATURES
        .iter()
        .find_map(|(name, rustc)| (*name == clang).then_some(*rustc))
}

impl Tables<'_> {
    fn is_x86(&self) -> bool {
        self.target.family.is_x86()
    }

    pub(super) fn target_feature_attr(
        &self,
        function: &ir::Function,
        gates: &mut BTreeSet<rust::Feature>,
    ) -> Result<Option<Attr>> {
        let enabled = self.enabled_target_features(function)?;
        gates.extend(
            enabled
                .iter()
                .filter_map(|rustc| feature_gate(self.target.family, rustc)),
        );
        Ok((!enabled.is_empty()).then(|| Attr::TargetFeature(enabled.join(","))))
    }

    pub(super) fn vector_abi_feature(
        &self,
        function: &ir::Function,
    ) -> Result<Option<&'static str>> {
        if !self.function_has_vector(function) {
            return Ok(None);
        }
        let barrier = |detail: String| -> Failure {
            Construct::Function {
                name: function.name.clone(),
                detail,
            }
            .into()
        };
        let Some(signature) = &function.abi else {
            return Err(barrier("vector C ABI".into()));
        };
        if function.symbol.weak
            || !matches!(self.target.family, TargetFamily::AArch64) && !self.is_x86()
        {
            return Err(barrier(format!("vector C ABI {signature}")));
        }
        let passes = fixed_parameters(&function.parameters)
            .iter()
            .map(|parameter| &parameter.ty)
            .zip(&signature.arguments)
            .chain(function.return_type.iter().zip([&signature.result]));
        let mut widest = 0;
        let mut scalable = false;
        for (ty, pass) in passes {
            if !matches!(self.resolve_type(ty), ir::Type::Vector { .. }) {
                continue;
            }
            if *pass == ir::AbiPass::Scalable {
                scalable = true;
                continue;
            }
            if *pass != ir::AbiPass::Direct {
                return Err(barrier(format!("vector C ABI {signature}")));
            }
            let (size, _) = self.storage_of(ty).ok_or_else(|| unsupported_type(ty))?;
            widest = widest.max(size);
        }
        Ok(match widest {
            _ if scalable => Some("sve"),
            32 if self.is_x86() => Some("avx"),
            64 if self.is_x86() => Some("avx512f"),
            _ => None,
        })
    }

    pub(super) fn reject_sme_state(&self, function: &ir::Function) -> Result<()> {
        let Some(sme) = function.semantics.sme.first() else {
            return Ok(());
        };
        let states = if sme.states.is_empty() {
            String::new()
        } else {
            format!("({})", sme.states.join(","))
        };
        Err(Construct::Function {
            name: function.name.clone(),
            detail: format!("SME function state `{:?}{states}`", sme.kind),
        }
        .into())
    }

    pub(super) fn enabled_target_features(
        &self,
        function: &ir::Function,
    ) -> Result<Vec<&'static str>> {
        let unsupported = |detail: String| -> Failure {
            Construct::Function {
                name: function.name.clone(),
                detail,
            }
            .into()
        };
        self.reject_sme_state(function)?;
        let mut enabled = self.unit_features.clone();
        for feature in &function.semantics.target {
            match feature {
                ir::TargetFeature::Enable(name) if name == "default" => {}
                ir::TargetFeature::Enable(name) => {
                    let rustc = rustc_features(self.target.family, name).ok_or_else(|| {
                        unsupported(
                            if self.is_x86() && x86_llvm_only(name)
                                || self.target.family == TargetFamily::Arm32
                                    && arm32_llvm_only(name)
                            {
                                format!("target feature `{name}` has no rustc spelling")
                            } else {
                                format!("target feature `{name}`")
                            },
                        )
                    })?;
                    for feature in rustc {
                        if !enabled.contains(feature) {
                            enabled.push(feature);
                        }
                    }
                }
                ir::TargetFeature::Arch(arch) if self.target.family == TargetFamily::Arm32 => {
                    let rustc = arm32_arch_features(arch)
                        .ok_or_else(|| unsupported(format!("target arch `{arch}`")))?;
                    for feature in rustc {
                        if !enabled.contains(&feature) {
                            enabled.push(feature);
                        }
                    }
                }
                ir::TargetFeature::Arch(cpu) => {
                    return Err(unsupported(format!("target arch `{cpu}`")));
                }
                ir::TargetFeature::Disable(_)
                | ir::TargetFeature::Tune(_)
                | ir::TargetFeature::BranchProtection(_) => {}
            }
        }
        Ok(enabled)
    }

    fn string_argument(&self, value: &ir::Value) -> Option<&str> {
        match &value.node.value {
            ValueKind::Convert {
                kind: ir::ConversionKind::PointerCast,
                operand,
                ..
            } => self.string_argument(operand),
            ValueKind::ArrayDecay {
                place:
                    ir::Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                ..
            } => std::str::from_utf8(self.strings.get(id)?)
                .ok()
                .map(|text| text.trim_end_matches('\0')),
            _ => None,
        }
    }
}

impl FunctionLowerer<'_, '_> {
    pub(super) fn require_builtin_features(&self, builtin: BindingId) -> Result<()> {
        let Some(requirement) = self.tables.builtin_features.get(&builtin) else {
            return Ok(());
        };
        let target = self.tables.target;
        let satisfies = |alternative: &str| {
            target
                .isa
                .function_satisfies(target.family, &self.function_target, alternative)
        };
        if !satisfies(requirement) {
            return Err(self.builtin_feature_barrier(builtin, requirement, ""));
        }
        let rustc_reachable = !target.family.is_x86()
            || requirement.split('|').any(|alternative| {
                satisfies(alternative) && !alternative.split(',').any(x86_llvm_only)
            });
        if rustc_reachable {
            return Ok(());
        }
        Err(self.builtin_feature_barrier(builtin, requirement, ", which rustc cannot enable"))
    }

    fn builtin_feature_barrier(
        &self,
        builtin: BindingId,
        requirement: &str,
        reason: &str,
    ) -> Failure {
        Construct::Function {
            name: self.owner.clone(),
            detail: format!(
                "builtin `{}` needs target feature `{requirement}`{reason}",
                self.tables.builtin_name(builtin).unwrap_or_default()
            ),
        }
        .into()
    }

    pub(super) fn lower_cpu_builtin(
        &mut self,
        value: &ir::Value,
        builtin: BindingId,
        arguments: &[ir::Value],
    ) -> Result<Expr> {
        if !self.tables.is_x86() {
            return Err(unsupported_value(value));
        }
        match (self.tables.builtin_name(builtin), arguments) {
            (Some("__builtin_cpu_init"), []) => Ok(Expr::Block(Box::default())),
            (Some("__builtin_cpu_supports"), [feature]) => {
                let (rustc, gate) = self
                    .tables
                    .string_argument(feature)
                    .filter(|clang| !X86_UNDETECTABLE_FEATURES.contains(clang))
                    .and_then(rustc_x86_feature)
                    .ok_or_else(|| unsupported_value(value))?;
                self.dependencies.feature_gates.extend(gate);
                Ok(Expr::Macro {
                    name: "std::arch::is_x86_feature_detected".into(),
                    args: vec![Expr::Str(rustc.into())],
                })
            }
            _ => Err(unsupported_value(value)),
        }
    }
}
