use super::target_spec::{
    Arch, CrtObjectsFallback, Feature, Features, LinkerFlavor, Os, PanicStrategy, RelocationModel,
    RustcAbi, SpecCodeModel, StackProbes, TargetSpec,
};
use crate::backend::rust_ast::Runtime;
use slate_cargo_toml::{BuildConfig, CargoConfig, StdCrate, UnstableConfig};
use slate_parser::compiler_options::CodeModel;
use slate_parser::ir::{MachineCodegen, Module};
use slate_parser::target::aarch64_isa::{AArch64Feature, AArch64Isa, ArmVersion};
use slate_parser::target::arm_isa::ArmIsa;
use slate_parser::target::isa::TargetIsa;
use slate_parser::target::x86_isa::{X86Feature, X86Isa};
use slate_parser::target_info::TargetFamily;
use std::path::Path;

pub const I386_SPEC_FILE: &str = "i386-unknown-none.json";
pub const I386_HARDFLOAT_SPEC_FILE: &str = "i386-unknown-none-hardfloat.json";
pub const X86_64_HARDFLOAT_SPEC_FILE: &str = "x86_64-unknown-none-hardfloat.json";
const SPEC_FILES: [&str; 3] = [
    I386_SPEC_FILE,
    I386_HARDFLOAT_SPEC_FILE,
    X86_64_HARDFLOAT_SPEC_FILE,
];

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct BuildTarget {
    pub triple: String,
    pub spec: Option<TargetSpec>,
    pub rustflags: Vec<String>,
    pub build_std: bool,
}

impl BuildTarget {
    pub fn for_module(module: &Module) -> Self {
        let target = &module.target;
        let strict_align = match target.isa {
            TargetIsa::AArch64(isa) => isa.strict_align,
            TargetIsa::Arm(isa) => isa.strict_align,
            TargetIsa::X86(_) => false,
        };
        let host = Self {
            triple: target.triple.clone(),
            spec: None,
            rustflags: [
                (target.code16, "-Ctarget-feature=+16bit-mode,-32bit-mode"),
                (strict_align, "-Ctarget-feature=+strict-align"),
            ]
            .into_iter()
            .filter(|(on, _)| *on)
            .map(|(_, flag)| flag.to_string())
            .chain(frame_pointer_flag(module.machine))
            .collect(),
            build_std: false,
        };
        if Runtime::for_module(module).has_std() {
            return host;
        }
        let machine = module.machine;
        let freestanding = |triple: &str, spec: Option<TargetSpec>, flags: Vec<String>| Self {
            triple: triple.to_string(),
            spec,
            rustflags: host.rustflags.iter().cloned().chain(flags).collect(),
            build_std: true,
        };
        match target.isa {
            TargetIsa::AArch64(isa) => {
                let triple = match isa.features.contains(AArch64Feature::Fp) {
                    true => "aarch64-unknown-none",
                    false => "aarch64-unknown-none-softfloat",
                };
                freestanding(triple, None, aarch64_flags(machine, isa).collect())
            }
            TargetIsa::Arm(isa) => {
                let triple = match isa.hard_float() {
                    true => "armv7a-none-eabihf",
                    false => "armv7a-none-eabi",
                };
                freestanding(triple, None, arm_flags(machine, isa).collect())
            }
            TargetIsa::X86(isa) => {
                let soft_float = !isa.features.contains(X86Feature::Sse);
                match target.family {
                    TargetFamily::X86_64 if !target.code16 => {
                        let flags = x86_64_flags(machine)
                            .chain(shared_flags(machine, isa))
                            .collect();
                        match soft_float {
                            true => freestanding("x86_64-unknown-none", None, flags),
                            false => freestanding(
                                X86_64_HARDFLOAT_SPEC_FILE,
                                Some(x86_64_hardfloat_spec(isa)),
                                flags,
                            ),
                        }
                    }
                    TargetFamily::X86_64 | TargetFamily::X86 => Self {
                        triple: match soft_float {
                            true => I386_SPEC_FILE,
                            false => I386_HARDFLOAT_SPEC_FILE,
                        }
                        .to_string(),
                        spec: Some(i386_spec(isa, target.code16, soft_float)),
                        rustflags: frame_pointer_flag(machine)
                            .into_iter()
                            .chain(shared_flags(machine, isa))
                            .collect(),
                        build_std: true,
                    },
                    _ => host,
                }
            }
        }
    }

    pub fn describe(&self) -> String {
        if self.rustflags.is_empty() {
            self.triple.clone()
        } else {
            format!("{} with {}", self.triple, self.rustflags.join(" "))
        }
    }

    fn is_host_default(&self) -> bool {
        self.triple == env!("SLATE_BUILD_TARGET")
            && self.spec.is_none()
            && self.rustflags.is_empty()
            && !self.build_std
    }

    pub fn write_config(target: Option<&Self>, crate_dir: &Path) -> Result<(), String> {
        let spec = target.and_then(|target| Some((target.triple.as_str(), target.spec.as_ref()?)));
        for file in SPEC_FILES {
            let spec_path = crate_dir.join(file);
            match spec.filter(|(name, _)| *name == file) {
                Some((_, spec)) => write(
                    &spec_path,
                    &spec
                        .to_json()
                        .map_err(|e| format!("serialize {}: {e}", spec_path.display()))?,
                )?,
                None => remove(&spec_path)?,
            }
        }
        let directory = crate_dir.join(".cargo");
        let path = directory.join("config.toml");
        let Some(target) = target.filter(|target| !target.is_host_default()) else {
            return remove(&path);
        };
        let config = CargoConfig {
            build: Some(BuildConfig {
                target: Some(target.triple.clone()),
                rustflags: target.rustflags.clone(),
            }),
            unstable: (target.build_std || target.spec.is_some()).then(|| UnstableConfig {
                build_std: match target.build_std {
                    true => vec![StdCrate::Core, StdCrate::CompilerBuiltins],
                    false => Vec::new(),
                },
                json_target_spec: target.spec.is_some().then_some(true),
            }),
        };
        let text = config
            .to_toml()
            .map_err(|e| format!("serialize {}: {e}", path.display()))?;
        std::fs::create_dir_all(&directory)
            .map_err(|e| format!("create {}: {e}", directory.display()))?;
        write(&path, &text)
    }
}

pub fn project_build_target<'a>(
    units: impl IntoIterator<Item = (&'a str, &'a Module)>,
) -> Result<Option<BuildTarget>, String> {
    let mut first: Option<(&str, BuildTarget)> = None;
    for (stem, module) in units {
        let target = BuildTarget::for_module(module);
        match &first {
            None => first = Some((stem, target)),
            Some((first_stem, first_target)) if *first_target != target => {
                return Err(format!(
                    "units {first_stem} and {stem} build for different targets ({} and {}); translate them as separate projects",
                    first_target.describe(),
                    target.describe()
                ));
            }
            Some(_) => {}
        }
    }
    Ok(first.map(|(_, target)| target))
}

fn x86_64_flags(machine: MachineCodegen) -> impl Iterator<Item = String> {
    let code_model = match machine.code_model.unwrap_or(CodeModel::Small) {
        CodeModel::Kernel => None,
        model => Some(format!("-Ccode-model={}", model.spelling())),
    };
    let red_zone = (machine.red_zone != Some(false)).then(|| "-Cno-redzone=n".to_string());
    code_model.into_iter().chain(red_zone)
}

fn frame_pointer_flag(machine: MachineCodegen) -> Option<String> {
    (machine.omit_frame_pointer == Some(false)).then(|| "-Cforce-frame-pointers=yes".to_string())
}

fn relocation_model(machine: MachineCodegen) -> Option<String> {
    machine.pic.map(|pic| {
        let model = match pic.level {
            0 => "static",
            _ if pic.executable => "pie",
            _ => "pic",
        };
        format!("-Crelocation-model={model}")
    })
}

fn aarch64_flags(machine: MachineCodegen, isa: AArch64Isa) -> impl Iterator<Item = String> {
    let code_model = machine
        .code_model
        .map(|model| format!("-Ccode-model={}", model.spelling()));
    let protection = isa.branch_protection;
    let signing = protection.return_address_signing;
    let parts = [
        (signing.is_some(), "pac-ret"),
        (signing.is_some_and(|s| s.leaf), "leaf"),
        (signing.is_some_and(|s| s.b_key), "b-key"),
        (signing.is_some_and(|s| s.pc), "pc"),
        (protection.bti, "bti"),
        (protection.gcs, "gcs"),
    ]
    .into_iter()
    .filter_map(|(on, part)| on.then_some(part))
    .collect::<Vec<_>>();
    let branch_protection =
        (!parts.is_empty()).then(|| format!("-Zbranch-protection={}", parts.join(",")));
    let direct_access = machine
        .pic
        .is_some_and(|pic| pic.level > 0)
        .then(|| "-Zdirect-access-external-data=yes".to_string());
    relocation_model(machine)
        .into_iter()
        .chain(direct_access)
        .chain(code_model)
        .chain(branch_protection)
        .chain(
            [
                "-Zmerge-functions=disabled",
                "-Zunstable-options",
                "-Cpanic=immediate-abort",
            ]
            .map(String::from),
        )
}

fn arm_flags(machine: MachineCodegen, isa: ArmIsa) -> impl Iterator<Item = String> {
    let v8 = (isa.version >= ArmVersion::V8).then(|| "-Ctarget-feature=+v8".to_string());
    relocation_model(machine).into_iter().chain(v8).chain(
        [
            "-Zmerge-functions=disabled",
            "-Zunstable-options",
            "-Cpanic=immediate-abort",
        ]
        .map(String::from),
    )
}

fn shared_flags(machine: MachineCodegen, isa: X86Isa) -> impl Iterator<Item = String> {
    let relocation = relocation_model(machine);
    let cf_protection = machine.cf_protection.and_then(|bits| {
        let level = match bits & 3 {
            1 => "branch",
            2 => "return",
            3 => "full",
            _ => return None,
        };
        Some(format!("-Zcf-protection={level}"))
    });
    let switches = [
        (
            isa.features.contains(X86Feature::RetpolineExternalThunk),
            "-Zretpoline-external-thunk",
        ),
        (machine.retpoline, "-Zretpoline"),
        (
            machine.function_return_thunk_extern,
            "-Zfunction-return=thunk-extern",
        ),
        (
            machine.indirect_branch_cs_prefix,
            "-Zindirect-branch-cs-prefix",
        ),
        (
            !isa.features.contains(X86Feature::X87),
            "-Ctarget-feature=-x87",
        ),
    ]
    .into_iter()
    .filter(|(on, _)| *on)
    .map(|(_, flag)| flag.to_string());
    relocation
        .into_iter()
        .chain(cf_protection)
        .chain(switches)
        .chain(
            [
                "-Zmerge-functions=disabled",
                "-Zplt=yes",
                "-Zunstable-options",
                "-Cpanic=immediate-abort",
            ]
            .map(String::from),
        )
}

fn sse_features(isa: X86Isa) -> Vec<Feature> {
    [(X86Feature::Sse, "sse"), (X86Feature::Sse2, "sse2")]
        .into_iter()
        .filter(|(feature, _)| isa.features.contains(*feature))
        .map(|(_, name)| Feature::on(name))
        .collect()
}

fn x86_64_hardfloat_spec(isa: X86Isa) -> TargetSpec {
    TargetSpec {
        arch: Arch::X86_64,
        cpu: isa.arch.name().to_string(),
        data_layout:
            "e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-i128:128-f80:128-n8:16:32:64-S128"
                .to_string(),
        llvm_target: "x86_64-unknown-none-elf".to_string(),
        target_pointer_width: 64,
        max_atomic_width: 64,
        os: Os::None,
        panic_strategy: PanicStrategy::Abort,
        disable_redzone: true,
        code_model: Some(SpecCodeModel::Kernel),
        features: Features(sse_features(isa)),
        rustc_abi: None,
        linker: "rust-lld".to_string(),
        linker_flavor: LinkerFlavor::GnuLld,
        relocation_model: RelocationModel::Static,
        position_independent_executables: false,
        crt_objects_fallback: CrtObjectsFallback::False,
        stack_probes: StackProbes::Inline,
    }
}

fn i386_spec(isa: X86Isa, code16: bool, soft_float: bool) -> TargetSpec {
    let mut features = match soft_float {
        true => vec![
            Feature::off("mmx"),
            Feature::off("sse"),
            Feature::on("soft-float"),
        ],
        false => sse_features(isa),
    };
    if code16 {
        features.extend([Feature::on("16bit-mode"), Feature::off("32bit-mode")]);
    }
    TargetSpec {
        arch: Arch::X86,
        cpu: isa.arch.name().to_string(),
        data_layout:
            "e-m:e-p:32:32-p270:32:32-p271:32:32-p272:64:64-i128:128-f64:32:64-f80:32-n8:16:32-S128"
                .to_string(),
        llvm_target: "i386-unknown-none-elf".to_string(),
        target_pointer_width: 32,
        max_atomic_width: 64,
        os: Os::None,
        panic_strategy: PanicStrategy::Abort,
        disable_redzone: true,
        code_model: None,
        features: Features(features),
        rustc_abi: soft_float.then_some(RustcAbi::Softfloat),
        linker: "rust-lld".to_string(),
        linker_flavor: LinkerFlavor::GnuLld,
        relocation_model: RelocationModel::Static,
        position_independent_executables: false,
        crt_objects_fallback: CrtObjectsFallback::False,
        stack_probes: StackProbes::Inline,
    }
}

fn write(path: &Path, contents: &str) -> Result<(), String> {
    crate::backend::write_if_changed(path, contents)
}

fn remove(path: &Path) -> Result<(), String> {
    if path.exists() {
        std::fs::remove_file(path).map_err(|e| format!("remove {}: {e}", path.display()))
    } else {
        Ok(())
    }
}
