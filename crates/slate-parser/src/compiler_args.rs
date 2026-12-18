use crate::charset::{Charset, WideCharset};
use crate::compiler_options::{
    CodeModel, CodegenOptions, CompilerOptions, ComplexMethod, FpModel, GnuCharsets, LayoutOptions,
    LibraryBuiltins, MathOptions, MathSwitch, MicrosoftFlags, MsvcArch, MsvcArchLevel,
    MsvcArm64Arch, MsvcFavor, MsvcFloatingModel, MsvcFloatingPoint, MsvcRuntimeChecks,
    MsvcRuntimeLibrary, OperationValues, Optimization, Pic, SourceGraphs, StackProtector,
    TrivialAutoVarInit, ZeroInitPaddingBits,
};
use crate::diagnostics::{DiagnosticOptions, Warning};
use crate::files::SearchPaths;
use crate::ir::{AsmDialect, Contraction, Exceptions, Overflow, Rounding};
use crate::pp::{MacroOption, PreprocessorInputs};
use crate::rules::{Rule, Rules};
use crate::target::aarch64_isa::{ArmFeature, ArmMarch};
use crate::target::isa::{IsaRequest, March, TargetIsa};
use crate::target::x86_isa::{ApxFlag, X86Feature, X86IsaRequest};
use crate::target_info::{
    LongDoubleFormat, StructReturn, TargetEnvironment, TargetFamily, TargetInfo, TargetOs,
    VaListKind,
};
use crate::target_registry::{ArchMode, arch_variant};
use crate::{compiler_headers, native_headers, sysroot};
use std::collections::HashSet;
use std::path::{Path, PathBuf};
use std::str::FromStr;
use std::sync::{LazyLock, Mutex};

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

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LanguageStandard {
    C89,
    C94,
    Gnu89,
    C99,
    Gnu99,
    C11,
    Gnu11,
    C17,
    Gnu17,
    C23,
    Gnu23,
    C2y,
    Gnu2y,
}

impl LanguageStandard {
    pub const fn default_for(flavor: CompilerFlavor) -> Self {
        match flavor {
            CompilerFlavor::Gcc => Self::Gnu23,
            CompilerFlavor::Clang => Self::Gnu17,
            CompilerFlavor::Msvc => Self::C17,
        }
    }

    pub fn is_gnu(self) -> bool {
        matches!(
            self,
            Self::Gnu89 | Self::Gnu99 | Self::Gnu11 | Self::Gnu17 | Self::Gnu23 | Self::Gnu2y
        )
    }

    pub fn predefined_stdc_version(self, flavor: CompilerFlavor) -> Option<i64> {
        match (self, flavor) {
            (Self::C2y | Self::Gnu2y, CompilerFlavor::Gcc) => Some(202500),
            _ => self.stdc_version(),
        }
    }

    pub fn stdc_version(self) -> Option<i64> {
        match self {
            Self::C89 | Self::Gnu89 => None,
            Self::C94 => Some(199409),
            Self::C99 | Self::Gnu99 => Some(199901),
            Self::C11 | Self::Gnu11 => Some(201112),
            Self::C17 | Self::Gnu17 => Some(201710),
            Self::C23 | Self::Gnu23 => Some(202311),
            Self::C2y | Self::Gnu2y => Some(202400),
        }
    }

    pub fn at_least_c99(self) -> bool {
        self.stdc_version() >= Some(199901)
    }

    pub fn at_least_c11(self) -> bool {
        self.stdc_version() >= Some(201112)
    }

    pub fn at_least_c23(self) -> bool {
        self.stdc_version() >= Some(202311)
    }
}

impl FromStr for LanguageStandard {
    type Err = String;

    fn from_str(name: &str) -> Result<Self, Self::Err> {
        match name {
            "c89" | "c90" | "iso9899:1990" => Ok(Self::C89),
            "iso9899:199409" => Ok(Self::C94),
            "gnu89" | "gnu90" => Ok(Self::Gnu89),
            "c99" | "c9x" | "iso9899:1999" | "iso9899:199x" => Ok(Self::C99),
            "gnu99" | "gnu9x" => Ok(Self::Gnu99),
            "c11" | "c1x" | "iso9899:2011" => Ok(Self::C11),
            "gnu11" | "gnu1x" => Ok(Self::Gnu11),
            "c17" | "c18" | "iso9899:2017" | "iso9899:2018" => Ok(Self::C17),
            "gnu17" | "gnu18" => Ok(Self::Gnu17),
            "c23" | "c2x" | "iso9899:2024" => Ok(Self::C23),
            "gnu23" | "gnu2x" => Ok(Self::Gnu23),
            "c2y" => Ok(Self::C2y),
            "gnu2y" => Ok(Self::Gnu2y),
            _ => Err(format!("unknown language standard: {name}")),
        }
    }
}

#[derive(Debug, PartialEq, Eq)]
pub struct CompilerArgs {
    pub options: CompilerOptions,
    pub defines: Vec<String>,
    pub preprocessor_inputs: PreprocessorInputs,
    pub standard: LanguageStandard,
    pub include: Vec<String>,
    pub iquote: Vec<String>,
    pub isystem: Vec<String>,
    pub idirafter: Vec<String>,
    pub isysroot: Option<String>,
    pub sysroot: Option<String>,
    pub nostdlibinc: bool,
    pub flavor: CompilerFlavor,
    pub compiler: Option<String>,
    pub target: TargetInfo,
    pub search_spellings: std::collections::BTreeMap<String, String>,
}

impl CompilerArgs {
    pub fn search_paths(&self) -> Result<SearchPaths, CompilerArgError> {
        let explicit_root = self.isysroot.as_ref().or(self.sysroot.as_ref());
        let root = explicit_root.map_or_else(|| sysroot::path(&self.target.triple), PathBuf::from);
        let include_dir = |path: &str| match path.strip_prefix('=') {
            Some(relative) => root.join(relative.trim_start_matches('/')),
            None => PathBuf::from(path),
        };
        let mut system: Vec<PathBuf> = self.isystem.iter().map(|path| include_dir(path)).collect();
        if !self.options.nostdinc {
            system.extend(self.standard_system_paths(explicit_root.is_some(), &root)?);
        }
        system.extend(self.idirafter.iter().map(|path| include_dir(path)));
        let spellings = self
            .include
            .iter()
            .chain(&self.iquote)
            .chain(&self.isystem)
            .chain(&self.idirafter)
            .filter(|path| !path.starts_with('='))
            .map(|path| {
                let spelled = self.search_spellings.get(path).unwrap_or(path);
                (PathBuf::from(path), spelled.clone())
            })
            .collect();
        Ok(SearchPaths {
            quote: self.iquote.iter().map(|path| include_dir(path)).collect(),
            user: self.include.iter().map(|path| include_dir(path)).collect(),
            system,
            spellings,
        })
    }

    fn standard_system_paths(
        &self,
        explicit_root: bool,
        root: &Path,
    ) -> Result<Vec<PathBuf>, CompilerArgError> {
        let installed = || {
            let mut paths = compiler_headers::include_paths(&self.target, self.flavor);
            if !self.nostdlibinc {
                paths.extend(sysroot::include_paths_at(root, &self.target, self.flavor));
            }
            paths
        };
        if explicit_root || sysroot::pinned() || !native_headers::is_host(&self.target) {
            return Ok(installed());
        }
        let explicit = self.compiler.as_deref().and_then(|compiler| {
            native_headers::discover(&self.target, self.flavor, Some(compiler)).ok()
        });
        match explicit.map_or_else(
            || native_headers::discover(&self.target, self.flavor, None),
            Ok,
        ) {
            Ok(native) => Ok(native.system_paths(!self.nostdlibinc)),
            Err(_) if root.is_dir() => Ok(installed()),
            Err(error) => Err(CompilerArgError::SystemHeaders {
                triple: self.target.triple.clone(),
                reason: Box::new(error),
            }),
        }
    }

    fn resolve_paths_in(&mut self, directory: &Path) {
        let resolve = |path: &Path| {
            let path = directory.join(path);
            path.canonicalize().unwrap_or(path)
        };
        let resolve_dir = |path: &mut String| {
            if !path.starts_with('=') {
                *path = resolve(Path::new(path)).to_string_lossy().into_owned();
            }
        };
        let spellings = &mut self.search_spellings;
        self.include
            .iter_mut()
            .chain(&mut self.iquote)
            .chain(&mut self.isystem)
            .chain(&mut self.idirafter)
            .for_each(|path| {
                let spelled = path.clone();
                resolve_dir(path);
                spellings.entry(path.clone()).or_insert(spelled);
            });
        self.isysroot
            .iter_mut()
            .chain(&mut self.sysroot)
            .for_each(resolve_dir);
        let inputs = &mut self.preprocessor_inputs;
        inputs
            .includes
            .iter_mut()
            .chain(&mut inputs.imacros)
            .for_each(|path| *path = resolve(path));
    }
}

#[derive(Debug, thiserror::Error)]
pub enum CompilerArgError {
    #[error("invalid compiler argument `{argument}`: {reason}")]
    Invalid { argument: String, reason: String },
    #[error(transparent)]
    Target(#[from] crate::target_info::TargetError),
    #[error(transparent)]
    Rule(#[from] crate::rules::RuleError),
    #[error(
        "no system headers for {triple}: {reason}; install a toolchain or run `slate sysroot install {triple}`"
    )]
    SystemHeaders {
        triple: String,
        reason: Box<crate::native_headers::NativeHeaderError>,
    },
}

impl miette::Diagnostic for CompilerArgError {}

#[derive(Debug, Default)]
struct ParsedCompilerArgs {
    defines: Vec<String>,
    preprocessor_inputs: PreprocessorInputs,
    standard: Option<LanguageStandard>,
    include: Vec<String>,
    iquote: Vec<String>,
    isystem: Vec<String>,
    idirafter: Vec<String>,
    isysroot: Option<String>,
    sysroot: Option<String>,
    nostdlibinc: bool,
    nostdinc: bool,
    flavor: CompilerFlavor,
    compiler: Option<String>,
    target: String,
    arch_mode: Option<ArchMode>,
    regparm: Option<u8>,
    rtd: Option<bool>,
    ms_abi: Option<bool>,
    sse_regparm: bool,
    struct_return: Option<StructReturn>,
    hosted: Option<bool>,
    builtin: Option<bool>,
    no_builtin: Vec<String>,
    char_signed: Option<bool>,
    unsigned_bitfields: Option<bool>,
    c11_atomics: bool,
    msvc_warning_level: Option<u32>,
    msvc_convention: Option<(crate::ir::CallConv, String)>,
    msvc_source_charset: Option<(Charset, String)>,
    msvc_execution_charset: Option<(Charset, String)>,
    input_charset: Option<(String, String)>,
    exec_charset: Option<(String, String)>,
    wide_exec_charset: Option<(String, String)>,
    msvc_utf8: bool,
    msvc_floating_point: MsvcFloatingPoint,
    msvc_arch: Vec<String>,
    msvc_features: Vec<String>,
    msvc_runtime_library: Option<MsvcRuntimeLibrary>,
    msvc_debug_dll: bool,
    msvc_runtime_checks: Option<MsvcRuntimeChecks>,
    msvc_iso_volatile: Option<bool>,
    msvc_sdl: bool,
    msvc_kernel: bool,
    msvc_address_sanitizer: bool,
    msvc_control_flow_guard: bool,
    msvc_no_default_lib: bool,
    msvc_favor: Option<MsvcFavor>,
    msvc_fpcvt: Option<bool>,
    msvc_strict_ansi: bool,
    msvc_stdc_macro: bool,
    msvc_undefine_predefined: bool,
    msvc_openmp_llvm: bool,
    msvc_openmp_experimental: bool,
    short_wchar: Option<bool>,
    short_enums: Option<bool>,
    pack_struct: Option<bool>,
    pack_struct_alignment: Option<u32>,
    ms_bitfields: Option<bool>,
    align_double: Option<bool>,
    inline: Option<bool>,
    inline_functions: Option<bool>,
    exceptions: Option<bool>,
    exception_model_macro: Option<&'static str>,
    ms_anonymous_structs: Option<bool>,
    strict_flex_arrays: Option<u8>,
    pthread: bool,
    force_enable_int128: bool,
    openmp: Option<bool>,
    openmp_simd: Option<bool>,
    openmp_runtime: Option<String>,
    openmp_version: Option<String>,
    openmp_date: Option<u32>,
    delete_null_pointer_checks: Option<bool>,
    trivial_auto_var_init: Option<TrivialAutoVarInit>,
    zero_init_padding_bits: Option<ZeroInitPaddingBits>,
    macro_prefix_map: Vec<(String, String)>,
    fixed_registers: Vec<String>,
    late_parsed_attributes: Option<bool>,
    asynchronous_unwind_tables: Option<bool>,
    pic: Option<Pic>,
    stack_protector: Option<StackProtector>,
    stack_protector_guard: bool,
    cf_protection: Vec<u8>,
    sanitize: Vec<String>,
    code_model: Option<CodeModel>,
    red_zone: Option<bool>,
    omit_frame_pointer: Option<bool>,
    indirect_branch_cs_prefix: Option<bool>,
    retpoline: Option<bool>,
    function_return_thunk_extern: Option<bool>,
    three_dnow: Option<u8>,
    preferred_stack_boundary: Option<u32>,
    stack_alignment: Option<u32>,
    wrapv: Option<bool>,
    trapv: Option<bool>,
    signed_overflow: Overflow,
    strict_overflow: Option<bool>,
    math: Vec<(MathSwitch, bool)>,
    fast_optimization: Option<usize>,
    fp_contract: Option<(FpContract, usize)>,
    iso_flt_eval_method: bool,
    float_store: Option<bool>,
    single_precision_constant: Option<bool>,
    gnu89_inline: Option<bool>,
    common: Option<bool>,
    trigraphs: Option<bool>,
    digraphs: Option<bool>,
    dollars_in_identifiers: Option<bool>,
    raw_string_literals: Option<bool>,
    blocks: Option<bool>,
    defer_ts: Option<bool>,
    pascal_strings: Option<bool>,
    fixed_point: Option<bool>,
    ms_extensions: Option<bool>,
    ms_compatibility: Option<bool>,
    asm_blocks: Option<bool>,
    gnu_keywords: Option<bool>,
    gnu_inline_asm: Option<bool>,
    knr_functions: Option<bool>,
    undef_predefines: bool,
    gnuc_version: Option<[u32; 3]>,
    msc_version: Option<[u32; 3]>,
    long_double: Option<LongDoubleFormat>,
    x87_long_double_bytes: Option<u64>,
    asm_dialect: Option<AsmDialect>,
    optimization: Option<Optimization>,
    isa: IsaRequest,
    diagnostics: DiagnosticOptions,
    occurrences: Vec<(Opt, String)>,
}

impl ParsedCompilerArgs {
    fn saw(&mut self, opt: Opt, argument: &str) {
        self.occurrences.push((opt, argument.to_owned()));
    }

    fn has(&self, opt: Opt) -> bool {
        self.occurrences.iter().any(|(seen, _)| *seen == opt)
    }

    fn default_max_field_alignment(&self) -> Option<u64> {
        let bare = (self.flavor.is_clang() && self.pack_struct == Some(true)).then_some(1);
        self.pack_struct_alignment
            .or(bare)
            .filter(|alignment| *alignment != 0)
            .map(u64::from)
    }

    fn set_fast_optimization(&mut self, fast: bool) {
        if let Some(position) = self.fast_optimization.take() {
            self.math.remove(position);
            if let Some((_, contract_position)) = &mut self.fp_contract
                && *contract_position > position
            {
                *contract_position -= 1;
            }
        }
        if fast {
            self.fast_optimization = Some(self.math.len());
            self.math.push((MathSwitch::FastMath, true));
        }
    }

    fn openmp_date(&self) -> Result<Option<u32>, CompilerArgError> {
        let enabled = self.openmp == Some(true);
        if self.flavor.is_gcc() {
            return Ok(enabled.then_some(202111));
        }
        if self.flavor.is_msvc() {
            return Ok(enabled.then_some(if self.msvc_openmp_experimental {
                2019
            } else {
                200203
            }));
        }
        if !self.flavor.is_clang() {
            return Ok(None);
        }
        let runtime = self.openmp_runtime.as_deref().unwrap_or("libomp");
        if enabled && !matches!(runtime, "libomp" | "libiomp5" | "libgomp") {
            return Err(invalid(
                &format!("-fopenmp={runtime}"),
                "unsupported OpenMP runtime; expected libomp, libiomp5 or libgomp",
            ));
        }
        let openmp = enabled && runtime != "libgomp";
        let simd = !enabled && self.openmp_simd == Some(true);
        let version = match &self.openmp_version {
            Some(value) if openmp || simd => Some(parse_clang_integer(value).ok_or_else(|| {
                invalid(
                    &format!("-fopenmp-version={value}"),
                    "invalid integral value",
                )
            })?),
            _ => None,
        };
        Ok(openmp.then_some(match version {
            Some(31) => 201107,
            Some(40) => 201307,
            Some(45) => 201511,
            Some(50) => 201811,
            Some(52) => 202111,
            Some(60) => 202411,
            _ => 202011,
        }))
    }

    fn no_inline_requested(&self) -> bool {
        let inline = if self.flavor.is_clang() {
            self.inline.or(self.inline_functions)
        } else {
            self.inline
        };
        inline == Some(false)
    }

    fn fp_contract(&self, math: &MathOptions) -> Option<Contraction> {
        let explicit = self.fp_contract.map(|(request, _)| request.contraction());
        if self.flavor.is_gcc() {
            return explicit.or(math.unsafe_math.then_some(Contraction::Fast));
        }
        let mut contract = None;
        let mut last_seen = None;
        let mut umbrella = false;
        for (index, (switch, value)) in self.math.iter().enumerate() {
            if let Some((_, position)) = self.fp_contract
                && position == index
            {
                (contract, last_seen, umbrella) = (explicit, explicit, false);
            }
            match (switch, value) {
                (MathSwitch::FastMath | MathSwitch::UnsafeMath, true)
                | (MathSwitch::Model(FpModel::Fast | FpModel::Aggressive), _) => {
                    (contract, umbrella) = (Some(Contraction::Fast), true);
                }
                (MathSwitch::FastMath | MathSwitch::UnsafeMath, false) if umbrella => {
                    (contract, umbrella) = (last_seen, false);
                }
                (MathSwitch::Model(FpModel::Precise), _) => {
                    (contract, umbrella) = (Some(Contraction::On), false);
                }
                (MathSwitch::Model(FpModel::Strict), _) => {
                    (contract, umbrella) = (Some(Contraction::Off), false);
                }
                _ => {}
            }
        }
        match self.fp_contract {
            Some((_, position)) if position == self.math.len() => explicit,
            _ => contract,
        }
    }

    fn check_flavor(&self) -> Result<(), CompilerArgError> {
        match self.occurrences.iter().find(|(opt, argument)| {
            if opt.parse_switch(argument) == Some(false) {
                !opt.negation_accepted_by(self.flavor)
            } else {
                !opt.accepted_by(self.flavor)
            }
        }) {
            Some((_, argument)) => Err(invalid(
                argument,
                &format!("unknown option for the {} flavor", self.flavor),
            )),
            None => Ok(()),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum FpContract {
    Off,
    On,
    Fast,
    FastHonorPragmas,
}

impl FpContract {
    fn parse(value: &str) -> Option<Self> {
        match value {
            "off" => Some(Self::Off),
            "on" => Some(Self::On),
            "fast" => Some(Self::Fast),
            "fast-honor-pragmas" => Some(Self::FastHonorPragmas),
            _ => None,
        }
    }

    fn contraction(self) -> Contraction {
        match self {
            Self::Off => Contraction::Off,
            Self::On => Contraction::On,
            Self::Fast | Self::FastHonorPragmas => Contraction::Fast,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord)]
enum Opt {
    Define,
    Undef,
    UndefPredefines,
    GnucVersion,
    MsCompatibilityVersion,
    MscVersion,
    Asm,
    GnuInlineAsm,
    KnrFunctions,
    ForceInclude,
    Imacros,
    Standard,
    Ansi,
    Include,
    Iquote,
    Isystem,
    Idirafter,
    Isysroot,
    Sysroot,
    Nostdlibinc,
    Nostdinc,
    Flavor,
    Compiler,
    MainFileName,
    Target,
    ArchMode,
    RegParm,
    Rtd,
    X86Abi,
    SseRegParm,
    StructReturn,
    Freestanding,
    Hosted,
    Builtin,
    NoBuiltinFunction,
    UnsignedChar,
    SignedChar,
    UnsignedBitfields,
    SignedBitfields,
    ShortWchar,
    ShortEnums,
    PackStruct,
    PackStructAlignment,
    MsBitfields,
    AlignDouble,
    FpContract,
    Inline,
    InlineFunctions,
    InlineHintFunctions,
    Exceptions,
    SjljExceptions,
    SehExceptions,
    DwarfExceptions,
    WasmExceptions,
    MsAnonymousStructs,
    StrictFlexArrays,
    GccStrictFlexArrays,
    InputCharset,
    ExecCharset,
    WideExecCharset,
    LateParseAttributes,
    AsynchronousUnwindTables,
    SmallPic,
    LargePic,
    SmallPie,
    LargePie,
    StackProtector,
    StackProtectorLevel,
    StackProtectorExplicit,
    CfProtection,
    Sanitize,
    SanitizeChecks,
    SanitizeCoverage,
    CodeModel,
    RedZone,
    IndirectBranchCsPrefix,
    Retpoline,
    FunctionReturn,
    X87,
    SoftFloat,
    ClangX87,
    FpRetIn387,
    ThreeDNow,
    ThreeDNowA,
    PreferredStackBoundary,
    StackAlignment,
    Wrapv,
    Trapv,
    StrictOverflow,
    RoundingMath,
    TrappingMath,
    FastMath,
    UnsafeMath,
    AssociativeMath,
    ReciprocalMath,
    SignedZeros,
    MathErrno,
    FiniteMathOnly,
    SignalingNans,
    CxLimitedRange,
    CxFortranRules,
    ComplexArithmetic,
    FpModel,
    ExcessPrecision,
    PermittedFltEvalMethods,
    FloatStore,
    SinglePrecisionConstant,
    Gnu89Inline,
    Common,
    Trigraphs,
    ClangTrigraphs,
    ClangDigraphs,
    DollarsInIdentifiers,
    RawStringLiterals,
    Blocks,
    DeferTs,
    PascalStrings,
    MPascalStrings,
    FixedPoint,
    MsExtensions,
    MsCompatibility,
    AsmBlocks,
    LongDouble,
    X87LongDoubleBytes,
    AsmDialect,
    IsaFeature,
    Arch,
    FloatAbi,
    FpMath,
    Fpu,
    Fp16Format,
    Thumb,
    GeneralRegsOnly,
    SveVectorBits,
    BranchProtection,
    StrictAlign,
    CodegenOnly(&'static str),
    Warning,
    Pedantic,
    Optimize,
    Pthread,
    ForceEnableInt128,
    OpenMp,
    OpenMpSimd,
    OpenMpRuntime,
    OpenMpVersion,
    NoWarnings,
    ConformingPreprocessor,
    MsvcUnsignedChar,
    MsvcPack,
    MsvcDefine,
    MsvcUndef,
    MsvcInclude,
    MsvcForceInclude,
    MsvcNoStandardIncludes,
    MsvcStandard,
    MsvcC11Atomics,
    MsvcWarningLevel,
    MsvcNoWarnings,
    MsvcCallingConvention,
    MsvcUtf8,
    MsvcCharset,
    MsvcFloatingPoint,
    MsvcArch,
    MsvcFeature,
    MsvcRuntimeLibrary,
    MsvcRuntimeChecks,
    MsvcVolatile,
    MsvcSdl,
    MsvcKernel,
    MsvcSanitize,
    MsvcControlFlowGuard,
    MsvcNoDefaultLib,
    MsvcFavor,
    MsvcFpcvt,
    MsvcStrictAnsi,
    MsvcExtensions,
    MsvcStdcMacro,
    MsvcTrigraphs,
    MsvcUndefinePredefined,
    MsvcOpenMp,
    Permissive,
    ZeroInitPaddingBits,
    DeleteNullPointerChecks,
    TrivialAutoVarInit,
    MacroPrefixMap,
    FixedRegister,
    Mllvm,
}

impl std::fmt::Display for Opt {
    fn fmt(&self, formatter: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        let name = match self {
            Self::Define => "define",
            Self::Undef => "U",
            Self::UndefPredefines => "undef",
            Self::GnucVersion => "fgnuc-version=",
            Self::MsCompatibilityVersion => "fms-compatibility-version=",
            Self::MscVersion => "fmsc-version=",
            Self::Asm => "fasm",
            Self::GnuInlineAsm => "fgnu-inline-asm",
            Self::KnrFunctions => "fknr-functions",
            Self::ForceInclude => "include",
            Self::Imacros => "imacros",
            Self::Standard => "std",
            Self::Ansi => "ansi",
            Self::Include => "I",
            Self::Iquote => "iquote",
            Self::Isystem => "isystem",
            Self::Idirafter => "idirafter",
            Self::Isysroot => "isysroot",
            Self::Sysroot => "sysroot",
            Self::Nostdlibinc => "nostdlibinc",
            Self::Nostdinc => "nostdinc",
            Self::Flavor => "flavor",
            Self::Compiler => "compiler",
            Self::MainFileName => "main-file-name",
            Self::Target => "target",
            Self::ArchMode => "m16|m32|m64|mx32",
            Self::RegParm => "mregparm",
            Self::Rtd => "mrtd",
            Self::X86Abi => "mabi=ms|sysv",
            Self::SseRegParm => "msseregparm",
            Self::StructReturn => "fpcc-struct-return|freg-struct-return",
            Self::Freestanding => "ffreestanding",
            Self::Hosted => "fhosted",
            Self::Builtin => "fbuiltin",
            Self::NoBuiltinFunction => "fno-builtin-<function>",
            Self::UnsignedChar => "funsigned-char",
            Self::SignedChar => "fsigned-char",
            Self::UnsignedBitfields => "funsigned-bitfields",
            Self::SignedBitfields => "fsigned-bitfields",
            Self::ShortWchar => "fshort-wchar",
            Self::ShortEnums => "fshort-enums",
            Self::PackStruct => "fpack-struct",
            Self::PackStructAlignment => "fpack-struct=",
            Self::MsBitfields => "mms-bitfields",
            Self::AlignDouble => "malign-double",
            Self::FpContract => "ffp-contract=",
            Self::Inline => "finline",
            Self::InlineFunctions => "finline-functions",
            Self::InlineHintFunctions => "finline-hint-functions",
            Self::Exceptions => "fexceptions",
            Self::SjljExceptions => "fsjlj-exceptions",
            Self::SehExceptions => "fseh-exceptions",
            Self::DwarfExceptions => "fdwarf-exceptions",
            Self::WasmExceptions => "fwasm-exceptions",
            Self::MsAnonymousStructs => "fms-anonymous-structs",
            Self::StrictFlexArrays => "fstrict-flex-arrays=",
            Self::GccStrictFlexArrays => "fstrict-flex-arrays",
            Self::InputCharset => "finput-charset=",
            Self::ExecCharset => "fexec-charset=",
            Self::WideExecCharset => "fwide-exec-charset=",
            Self::LateParseAttributes => "fexperimental-late-parse-attributes",
            Self::AsynchronousUnwindTables => "fasynchronous-unwind-tables",
            Self::SmallPic => "fpic",
            Self::LargePic => "fPIC",
            Self::SmallPie => "fpie",
            Self::LargePie => "fPIE",
            Self::StackProtector => "fstack-protector",
            Self::StackProtectorLevel => "fstack-protector-<level>",
            Self::StackProtectorExplicit => "fstack-protector-explicit",
            Self::CfProtection => "fcf-protection",
            Self::Sanitize => "fsanitize=",
            Self::SanitizeChecks => "fsanitize-recover=",
            Self::SanitizeCoverage => "fsanitize-coverage=",
            Self::CodeModel => "mcmodel",
            Self::RedZone => "mred-zone",
            Self::IndirectBranchCsPrefix => "mindirect-branch-cs-prefix",
            Self::Retpoline => "mretpoline",
            Self::FunctionReturn => "mfunction-return",
            Self::X87 => "m80387",
            Self::SoftFloat => "msoft-float",
            Self::ClangX87 => "mx87",
            Self::FpRetIn387 => "mfp-ret-in-387",
            Self::ThreeDNow => "m3dnow",
            Self::ThreeDNowA => "m3dnowa",
            Self::PreferredStackBoundary => "preferred-stack-boundary",
            Self::StackAlignment => "stack-alignment",
            Self::Wrapv => "wrapv",
            Self::Trapv => "trapv",
            Self::StrictOverflow => "strict-overflow",
            Self::RoundingMath => "rounding-math",
            Self::TrappingMath => "trapping-math",
            Self::FastMath => "fast-math",
            Self::UnsafeMath => "unsafe-math-optimizations",
            Self::AssociativeMath => "associative-math",
            Self::ReciprocalMath => "reciprocal-math",
            Self::SignedZeros => "signed-zeros",
            Self::MathErrno => "math-errno",
            Self::FiniteMathOnly => "finite-math-only",
            Self::SignalingNans => "signaling-nans",
            Self::CxLimitedRange => "cx-limited-range",
            Self::CxFortranRules => "cx-fortran-rules",
            Self::ComplexArithmetic => "fcomplex-arithmetic=",
            Self::FpModel => "ffp-model=",
            Self::ExcessPrecision => "fexcess-precision",
            Self::PermittedFltEvalMethods => "fpermitted-flt-eval-methods",
            Self::FloatStore => "ffloat-store",
            Self::SinglePrecisionConstant => "fsingle-precision-constant",
            Self::Gnu89Inline => "gnu89-inline",
            Self::Common => "common",
            Self::Trigraphs => "trigraphs",
            Self::ClangTrigraphs => "ftrigraphs",
            Self::ClangDigraphs => "fdigraphs",
            Self::DollarsInIdentifiers => "fdollars-in-identifiers",
            Self::RawStringLiterals => "fraw-string-literals",
            Self::Blocks => "fblocks",
            Self::DeferTs => "fdefer-ts",
            Self::PascalStrings => "fpascal-strings",
            Self::MPascalStrings => "mpascal-strings",
            Self::FixedPoint => "ffixed-point",
            Self::MsExtensions => "ms-extensions",
            Self::MsCompatibility => "ms-compatibility",
            Self::AsmBlocks => "asm-blocks",
            Self::LongDouble => "long-double",
            Self::X87LongDoubleBytes => "m<96|128>bit-long-double",
            Self::AsmDialect => "masm",
            Self::IsaFeature => "m<feature>",
            Self::Arch => "march",
            Self::FloatAbi => "mfloat-abi",
            Self::FpMath => "mfpmath",
            Self::Fpu => "mfpu",
            Self::Fp16Format => "mfp16-format",
            Self::Thumb => "mthumb",
            Self::GeneralRegsOnly => "mgeneral-regs-only",
            Self::SveVectorBits => "msve-vector-bits",
            Self::BranchProtection => "mbranch-protection",
            Self::StrictAlign => "mstrict-align",
            Self::CodegenOnly(spelling) => spelling.trim_start_matches(['-', '/']),
            Self::Warning => "W",
            Self::Pedantic => "pedantic",
            Self::Optimize => "O",
            Self::Pthread => "pthread",
            Self::ForceEnableInt128 => "fforce-enable-int128",
            Self::OpenMp => "fopenmp",
            Self::OpenMpSimd => "fopenmp-simd",
            Self::OpenMpRuntime => "fopenmp=",
            Self::OpenMpVersion => "fopenmp-version=",
            Self::NoWarnings => "w",
            Self::ConformingPreprocessor => "Zc:preprocessor",
            Self::MsvcUnsignedChar => "J",
            Self::MsvcPack => "Zp",
            Self::MsvcDefine => "D",
            Self::MsvcUndef => "U",
            Self::MsvcInclude => "I",
            Self::MsvcForceInclude => "FI",
            Self::MsvcNoStandardIncludes => "X",
            Self::MsvcStandard => "std:",
            Self::MsvcC11Atomics => "experimental:c11atomics",
            Self::MsvcWarningLevel => "W",
            Self::MsvcNoWarnings => "w",
            Self::MsvcCallingConvention => "Gd",
            Self::MsvcUtf8 => "utf-8",
            Self::MsvcCharset => "source-charset",
            Self::MsvcFloatingPoint => "fp",
            Self::MsvcArch => "arch",
            Self::MsvcFeature => "feature",
            Self::MsvcRuntimeLibrary => "MT",
            Self::MsvcRuntimeChecks => "RTC",
            Self::MsvcVolatile => "volatile",
            Self::MsvcSdl => "sdl",
            Self::MsvcKernel => "kernel",
            Self::MsvcSanitize => "fsanitize",
            Self::MsvcControlFlowGuard => "guard:cf",
            Self::MsvcNoDefaultLib => "Zl",
            Self::MsvcFavor => "favor",
            Self::MsvcFpcvt => "fpcvt",
            Self::MsvcStrictAnsi => "Za",
            Self::MsvcExtensions => "Ze",
            Self::MsvcStdcMacro => "Zc:__STDC__",
            Self::MsvcTrigraphs => "Zc:trigraphs",
            Self::MsvcUndefinePredefined => "u",
            Self::MsvcOpenMp => "openmp",
            Self::Permissive => "fpermissive",
            Self::ZeroInitPaddingBits => "fzero-init-padding-bits",
            Self::DeleteNullPointerChecks => "fdelete-null-pointer-checks",
            Self::TrivialAutoVarInit => "ftrivial-auto-var-init",
            Self::MacroPrefixMap => "fmacro-prefix-map",
            Self::FixedRegister => "ffixed-<reg>",
            Self::Mllvm => "mllvm",
        };
        formatter.write_str(name)
    }
}

impl Opt {
    fn accepted_by(self, flavor: CompilerFlavor) -> bool {
        use CompilerFlavor::{Clang, Gcc, Msvc};
        let flavors: &[CompilerFlavor] = match self {
            Self::Define
            | Self::Undef
            | Self::ForceInclude
            | Self::Imacros
            | Self::Standard
            | Self::Include
            | Self::Iquote
            | Self::Isystem
            | Self::Idirafter
            | Self::Isysroot
            | Self::Sysroot
            | Self::Nostdlibinc
            | Self::Nostdinc
            | Self::Flavor
            | Self::Compiler
            | Self::MainFileName
            | Self::Target
            | Self::Warning
            | Self::Pedantic
            | Self::NoWarnings => &[Gcc, Clang, Msvc],
            Self::Wrapv
            | Self::Trapv
            | Self::StrictOverflow
            | Self::RoundingMath
            | Self::TrappingMath
            | Self::FastMath
            | Self::UnsafeMath
            | Self::AssociativeMath
            | Self::ReciprocalMath
            | Self::SignedZeros
            | Self::MathErrno
            | Self::FiniteMathOnly
            | Self::SignalingNans
            | Self::CxLimitedRange
            | Self::CxFortranRules
            | Self::ExcessPrecision
            | Self::Gnu89Inline
            | Self::Common
            | Self::Ansi
            | Self::UndefPredefines
            | Self::Asm
            | Self::Trigraphs
            | Self::MsExtensions
            | Self::MsCompatibility
            | Self::LongDouble
            | Self::AsmDialect
            | Self::IsaFeature
            | Self::Arch
            | Self::FloatAbi
            | Self::FpMath
            | Self::FloatStore
            | Self::Fpu
            | Self::Thumb
            | Self::GeneralRegsOnly
            | Self::SveVectorBits
            | Self::BranchProtection
            | Self::StrictAlign
            | Self::Optimize
            | Self::Freestanding
            | Self::Hosted
            | Self::Builtin
            | Self::NoBuiltinFunction
            | Self::UnsignedChar
            | Self::SignedChar
            | Self::UnsignedBitfields
            | Self::SignedBitfields
            | Self::ShortWchar
            | Self::ShortEnums
            | Self::PackStruct
            | Self::PackStructAlignment
            | Self::MsBitfields
            | Self::AlignDouble
            | Self::FpContract
            | Self::Inline
            | Self::InlineFunctions
            | Self::Exceptions
            | Self::StrictFlexArrays
            | Self::AsynchronousUnwindTables
            | Self::SmallPic
            | Self::LargePic
            | Self::SmallPie
            | Self::LargePie
            | Self::StackProtector
            | Self::StackProtectorLevel
            | Self::CfProtection
            | Self::Sanitize
            | Self::SanitizeChecks
            | Self::SanitizeCoverage
            | Self::CodeModel
            | Self::FunctionReturn
            | Self::RedZone
            | Self::IndirectBranchCsPrefix
            | Self::ArchMode
            | Self::RegParm
            | Self::X87
            | Self::ThreeDNow
            | Self::ThreeDNowA
            | Self::Pthread
            | Self::OpenMp
            | Self::OpenMpSimd
            | Self::DeleteNullPointerChecks
            | Self::TrivialAutoVarInit
            | Self::MacroPrefixMap
            | Self::DollarsInIdentifiers
            | Self::FixedRegister
            | Self::Rtd
            | Self::X86Abi
            | Self::InputCharset
            | Self::ExecCharset
            | Self::SoftFloat
            | Self::StructReturn => &[Gcc, Clang],
            Self::PreferredStackBoundary
            | Self::SseRegParm
            | Self::GccStrictFlexArrays
            | Self::WideExecCharset
            | Self::PermittedFltEvalMethods
            | Self::StackProtectorExplicit
            | Self::FpRetIn387
            | Self::X87LongDoubleBytes
            | Self::ZeroInitPaddingBits
            | Self::SinglePrecisionConstant
            | Self::Fp16Format
            | Self::Permissive => &[Gcc],
            Self::StackAlignment
            | Self::ClangX87
            | Self::AsmBlocks
            | Self::ClangTrigraphs
            | Self::ClangDigraphs
            | Self::RawStringLiterals
            | Self::Blocks
            | Self::DeferTs
            | Self::PascalStrings
            | Self::MPascalStrings
            | Self::SjljExceptions
            | Self::SehExceptions
            | Self::DwarfExceptions
            | Self::WasmExceptions
            | Self::FixedPoint
            | Self::MsAnonymousStructs
            | Self::LateParseAttributes
            | Self::InlineHintFunctions
            | Self::OpenMpRuntime
            | Self::OpenMpVersion
            | Self::ComplexArithmetic
            | Self::FpModel
            | Self::GnucVersion
            | Self::MsCompatibilityVersion
            | Self::MscVersion
            | Self::GnuInlineAsm
            | Self::KnrFunctions
            | Self::Retpoline
            | Self::ForceEnableInt128
            | Self::Mllvm => &[Clang],
            Self::ConformingPreprocessor
            | Self::MsvcUnsignedChar
            | Self::MsvcPack
            | Self::MsvcDefine
            | Self::MsvcUndef
            | Self::MsvcInclude
            | Self::MsvcForceInclude
            | Self::MsvcNoStandardIncludes
            | Self::MsvcStandard
            | Self::MsvcC11Atomics
            | Self::MsvcWarningLevel
            | Self::MsvcNoWarnings
            | Self::MsvcCallingConvention
            | Self::MsvcUtf8
            | Self::MsvcCharset
            | Self::MsvcFloatingPoint
            | Self::MsvcArch
            | Self::MsvcFeature
            | Self::MsvcRuntimeLibrary
            | Self::MsvcRuntimeChecks
            | Self::MsvcVolatile
            | Self::MsvcSdl
            | Self::MsvcKernel
            | Self::MsvcSanitize
            | Self::MsvcControlFlowGuard
            | Self::MsvcNoDefaultLib
            | Self::MsvcFavor
            | Self::MsvcFpcvt
            | Self::MsvcStrictAnsi
            | Self::MsvcExtensions
            | Self::MsvcStdcMacro
            | Self::MsvcTrigraphs
            | Self::MsvcUndefinePredefined
            | Self::MsvcOpenMp => &[Msvc],
            Self::CodegenOnly(spelling) => {
                codegen_only_flag_named(spelling).map_or(&[], |flag| flag.flavors)
            }
        };
        flavors.contains(&flavor)
    }

    fn negation_accepted_by(self, flavor: CompilerFlavor) -> bool {
        match self {
            Self::Freestanding | Self::Hosted => flavor.is_gcc(),
            Self::FpRetIn387 => !flavor.is_msvc(),
            Self::IndirectBranchCsPrefix => flavor.is_gcc(),
            Self::UnsignedBitfields | Self::SignedBitfields | Self::AlignDouble => flavor.is_gcc(),
            Self::InlineHintFunctions => false,
            Self::CodegenOnly(spelling) => codegen_only_flag_named(spelling)
                .is_some_and(|flag| flag.negation_flavors.contains(&flavor)),
            _ => self.accepted_by(flavor),
        }
    }

    fn switch(self) -> Option<&'static str> {
        Some(match self {
            Self::Wrapv => "-fwrapv",
            Self::Trapv => "-ftrapv",
            Self::StrictOverflow => "-fstrict-overflow",
            Self::RoundingMath => "-frounding-math",
            Self::TrappingMath => "-ftrapping-math",
            Self::FastMath => "-ffast-math",
            Self::UnsafeMath => "-funsafe-math-optimizations",
            Self::AssociativeMath => "-fassociative-math",
            Self::ReciprocalMath => "-freciprocal-math",
            Self::SignedZeros => "-fsigned-zeros",
            Self::MathErrno => "-fmath-errno",
            Self::FiniteMathOnly => "-ffinite-math-only",
            Self::SignalingNans => "-fsignaling-nans",
            Self::CxLimitedRange => "-fcx-limited-range",
            Self::CxFortranRules => "-fcx-fortran-rules",
            Self::Gnu89Inline => "-fgnu89-inline",
            Self::Common => "-fcommon",
            Self::FloatStore => "-ffloat-store",
            Self::SinglePrecisionConstant => "-fsingle-precision-constant",
            Self::ClangTrigraphs => "-ftrigraphs",
            Self::ClangDigraphs => "-fdigraphs",
            Self::DollarsInIdentifiers => "-fdollars-in-identifiers",
            Self::RawStringLiterals => "-fraw-string-literals",
            Self::Blocks => "-fblocks",
            Self::DeferTs => "-fdefer-ts",
            Self::PascalStrings => "-fpascal-strings",
            Self::MPascalStrings => "-mpascal-strings",
            Self::FixedPoint => "-ffixed-point",
            Self::MsExtensions => "-fms-extensions",
            Self::MsCompatibility => "-fms-compatibility",
            Self::AsmBlocks => "-fasm-blocks",
            Self::Asm => "-fasm",
            Self::GnuInlineAsm => "-fgnu-inline-asm",
            Self::KnrFunctions => "-fknr-functions",
            Self::Freestanding => "-ffreestanding",
            Self::Hosted => "-fhosted",
            Self::Builtin => "-fbuiltin",
            Self::UnsignedChar => "-funsigned-char",
            Self::SignedChar => "-fsigned-char",
            Self::UnsignedBitfields => "-funsigned-bitfields",
            Self::SignedBitfields => "-fsigned-bitfields",
            Self::ShortWchar => "-fshort-wchar",
            Self::ShortEnums => "-fshort-enums",
            Self::PackStruct => "-fpack-struct",
            Self::MsBitfields => "-mms-bitfields",
            Self::AlignDouble => "-malign-double",
            Self::Inline => "-finline",
            Self::InlineFunctions => "-finline-functions",
            Self::InlineHintFunctions => "-finline-hint-functions",
            Self::Exceptions => "-fexceptions",
            Self::SjljExceptions => "-fsjlj-exceptions",
            Self::SehExceptions => "-fseh-exceptions",
            Self::DwarfExceptions => "-fdwarf-exceptions",
            Self::WasmExceptions => "-fwasm-exceptions",
            Self::MsAnonymousStructs => "-fms-anonymous-structs",
            Self::GccStrictFlexArrays => "-fstrict-flex-arrays",
            Self::LateParseAttributes => "-fexperimental-late-parse-attributes",
            Self::AsynchronousUnwindTables => "-fasynchronous-unwind-tables",
            Self::SmallPic => "-fpic",
            Self::LargePic => "-fPIC",
            Self::SmallPie => "-fpie",
            Self::LargePie => "-fPIE",
            Self::StackProtector => "-fstack-protector",
            Self::RedZone => "-mred-zone",
            Self::Rtd => "-mrtd",
            Self::IndirectBranchCsPrefix => "-mindirect-branch-cs-prefix",
            Self::Retpoline => "-mretpoline",
            Self::X87 => "-m80387",
            Self::SoftFloat => "-msoft-float",
            Self::ClangX87 => "-mx87",
            Self::FpRetIn387 => "-mfp-ret-in-387",
            Self::ThreeDNow => "-m3dnow",
            Self::ThreeDNowA => "-m3dnowa",
            Self::DeleteNullPointerChecks => "-fdelete-null-pointer-checks",
            Self::OpenMp => "-fopenmp",
            Self::OpenMpSimd => "-fopenmp-simd",
            Self::CodegenOnly(spelling)
                if codegen_only_flag_named(spelling)
                    .is_some_and(|flag| flag.form == CodegenOnlyForm::Switch) =>
            {
                spelling
            }
            _ => return None,
        })
    }

    fn parse_switch(self, argument: &str) -> Option<bool> {
        parse_switch(self.switch()?, argument)
    }

    fn math_switch(self) -> Option<MathSwitch> {
        Some(match self {
            Self::FastMath => MathSwitch::FastMath,
            Self::UnsafeMath => MathSwitch::UnsafeMath,
            Self::AssociativeMath => MathSwitch::AssociativeMath,
            Self::ReciprocalMath => MathSwitch::ReciprocalMath,
            Self::SignedZeros => MathSwitch::SignedZeros,
            Self::TrappingMath => MathSwitch::TrappingMath,
            Self::MathErrno => MathSwitch::MathErrno,
            Self::FiniteMathOnly => MathSwitch::FiniteMathOnly,
            Self::RoundingMath => MathSwitch::RoundingMath,
            Self::SignalingNans => MathSwitch::SignalingNans,
            Self::CxLimitedRange => MathSwitch::CxLimitedRange,
            Self::CxFortranRules => MathSwitch::CxFortranRules,
            _ => return None,
        })
    }
}

pub(crate) fn math_switch_argument(argument: &str) -> Option<(MathSwitch, bool)> {
    SWITCH_OPTS.iter().find_map(|opt| {
        let switch = opt.math_switch()?;
        opt.parse_switch(argument).map(|value| (switch, value))
    })
}

fn parse_switch(switch: &str, argument: &str) -> Option<bool> {
    let argument = argument
        .strip_prefix('-')
        .filter(|rest| rest.starts_with('-'))
        .unwrap_or(argument);
    let (prefix, name) = switch.split_at(2);
    let rest = argument.strip_prefix(prefix)?;
    match rest.strip_prefix("no-") {
        Some(negated) if negated == name => Some(false),
        _ if rest == name => Some(true),
        _ => None,
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum IgnoredOption {
    Alone,
    TakesValue,
}

const IGNORED_DRIVER_FLAGS: &[&str] = &[
    "-c", "-S", "-MD", "-MMD", "-MP", "-MG", "-M", "-MM", "-pipe",
];

const IGNORED_VALUE_OPTIONS: &[&str] = &["-o", "-MF", "-MT", "-MQ", "-MJ"];

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum CodegenOnlyForm {
    Switch,
    Value(&'static [&'static str]),
    Exact,
    Toggle,
    Number,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
struct CodegenOnlyFlag {
    spelling: &'static str,
    form: CodegenOnlyForm,
    flavors: &'static [CompilerFlavor],
    negation_flavors: &'static [CompilerFlavor],
    separate: bool,
}

impl CodegenOnlyFlag {
    const fn switch(spelling: &'static str, flavors: &'static [CompilerFlavor]) -> Self {
        Self {
            spelling,
            form: CodegenOnlyForm::Switch,
            flavors,
            negation_flavors: flavors,
            separate: false,
        }
    }

    const fn exact(spelling: &'static str, flavors: &'static [CompilerFlavor]) -> Self {
        Self {
            form: CodegenOnlyForm::Exact,
            ..Self::switch(spelling, flavors)
        }
    }

    const fn toggle(spelling: &'static str, flavors: &'static [CompilerFlavor]) -> Self {
        Self {
            form: CodegenOnlyForm::Toggle,
            ..Self::switch(spelling, flavors)
        }
    }

    const fn number(spelling: &'static str, flavors: &'static [CompilerFlavor]) -> Self {
        Self {
            form: CodegenOnlyForm::Number,
            ..Self::switch(spelling, flavors)
        }
    }

    const fn separate(self) -> Self {
        Self {
            separate: true,
            ..self
        }
    }

    const fn value(spelling: &'static str, flavors: &'static [CompilerFlavor]) -> Self {
        Self {
            form: CodegenOnlyForm::Value(&[]),
            ..Self::switch(spelling, flavors)
        }
    }

    const fn one_of(self, values: &'static [&'static str]) -> Self {
        Self {
            form: CodegenOnlyForm::Value(values),
            ..self
        }
    }

    const fn negated_by(self, flavors: &'static [CompilerFlavor]) -> Self {
        Self {
            negation_flavors: flavors,
            ..self
        }
    }

    fn matches(&self, argument: &str) -> bool {
        match self.form {
            CodegenOnlyForm::Switch => parse_switch(self.spelling, argument).is_some(),
            CodegenOnlyForm::Value(_) => argument.starts_with(self.spelling),
            CodegenOnlyForm::Exact => argument == self.spelling,
            CodegenOnlyForm::Toggle => {
                matches!(argument.strip_prefix(self.spelling), Some("" | "-"))
            }
            CodegenOnlyForm::Number => argument.strip_prefix(self.spelling).is_some_and(|rest| {
                !rest.is_empty() && rest.bytes().all(|byte| byte.is_ascii_digit())
            }),
        }
    }

    fn check_value(&self, argument: &str) -> Result<(), CompilerArgError> {
        match (self.form, argument.strip_prefix(self.spelling)) {
            (CodegenOnlyForm::Value(values), Some(value))
                if !values.is_empty() && !values.contains(&value) =>
            {
                Err(invalid(
                    argument,
                    &format!("expected one of {}", values.join(", ")),
                ))
            }
            _ => Ok(()),
        }
    }
}

const ALL_FLAVORS: &[CompilerFlavor] = &[
    CompilerFlavor::Gcc,
    CompilerFlavor::Clang,
    CompilerFlavor::Msvc,
];
const GNU_FLAVORS: &[CompilerFlavor] = &[CompilerFlavor::Gcc, CompilerFlavor::Clang];
const GCC_ONLY: &[CompilerFlavor] = &[CompilerFlavor::Gcc];
const CLANG_ONLY: &[CompilerFlavor] = &[CompilerFlavor::Clang];
const MSVC_ONLY: &[CompilerFlavor] = &[CompilerFlavor::Msvc];

const CODEGEN_ONLY_FLAGS: &[CodegenOnlyFlag] = &[
    CodegenOnlyFlag::switch("-fomit-frame-pointer", ALL_FLAVORS),
    CodegenOnlyFlag::switch("-flto", ALL_FLAVORS),
    CodegenOnlyFlag::switch("-ffunction-sections", ALL_FLAVORS),
    CodegenOnlyFlag::switch("-fdata-sections", ALL_FLAVORS),
    CodegenOnlyFlag::switch("-fstrict-aliasing", ALL_FLAVORS),
    CodegenOnlyFlag::switch("-fplt", ALL_FLAVORS),
    CodegenOnlyFlag::switch("-fsemantic-interposition", ALL_FLAVORS),
    CodegenOnlyFlag::switch("-funwind-tables", ALL_FLAVORS),
    CodegenOnlyFlag::switch("-fstack-clash-protection", ALL_FLAVORS),
    CodegenOnlyFlag::switch("-fmerge-all-constants", ALL_FLAVORS),
    CodegenOnlyFlag::switch("-fident", ALL_FLAVORS),
    CodegenOnlyFlag::switch("-faddrsig", ALL_FLAVORS),
    CodegenOnlyFlag::value("-flto=", ALL_FLAVORS),
    CodegenOnlyFlag::value("-fvisibility=", ALL_FLAVORS),
    CodegenOnlyFlag::value("-fdebug-prefix-map=", ALL_FLAVORS),
    CodegenOnlyFlag::switch("-fjump-tables", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-fsplit-stack", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-fstack-check", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-foptimize-sibling-calls", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-fverbose-asm", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-funroll-loops", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-ftree-vectorize", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-ftree-vrp", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-fprefetch-loop-arrays", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-ffat-lto-objects", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-falign-functions", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-falign-loops", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-falign-jumps", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-falign-labels", GNU_FLAVORS),
    CodegenOnlyFlag::value("-falign-functions=", GNU_FLAVORS),
    CodegenOnlyFlag::value("-falign-loops=", GNU_FLAVORS),
    CodegenOnlyFlag::value("-falign-jumps=", GNU_FLAVORS),
    CodegenOnlyFlag::value("-falign-labels=", GNU_FLAVORS),
    CodegenOnlyFlag::value("-fpatchable-function-entry=", GNU_FLAVORS),
    CodegenOnlyFlag::value("-ftls-model=", GNU_FLAVORS).one_of(&[
        "global-dynamic",
        "local-dynamic",
        "initial-exec",
        "local-exec",
    ]),
    CodegenOnlyFlag::switch("-fdiagnostics-color", GNU_FLAVORS),
    CodegenOnlyFlag::value("-fdiagnostics-color=", GNU_FLAVORS)
        .one_of(&["always", "never", "auto"]),
    CodegenOnlyFlag::switch("-coverage", GNU_FLAVORS).negated_by(&[]),
    CodegenOnlyFlag::switch("-fsanitize-recover", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-fsanitize-trap", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-fsanitize-address-use-after-scope", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-fsanitize-undefined-trap-on-error", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-mskip-rax-setup", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-mvzeroupper", GNU_FLAVORS),
    CodegenOnlyFlag::value("-mtune=", GNU_FLAVORS),
    CodegenOnlyFlag::value("-mstack-protector-guard=", GNU_FLAVORS)
        .one_of(&["tls", "global", "sysreg"]),
    CodegenOnlyFlag::value("-mstack-protector-guard-reg=", GNU_FLAVORS)
        .one_of(&["fs", "gs", "sp_el0"]),
    CodegenOnlyFlag::switch("-mlittle-endian", GNU_FLAVORS),
    CodegenOnlyFlag::value("-mstack-protector-guard-symbol=", GNU_FLAVORS),
    CodegenOnlyFlag::value("-mstack-protector-guard-offset=", GNU_FLAVORS),
    CodegenOnlyFlag::switch("-fira-hoist-pressure", GCC_ONLY),
    CodegenOnlyFlag::switch("-ftree-ch", GCC_ONLY),
    CodegenOnlyFlag::switch("-ftree-loop-distribute-patterns", GCC_ONLY),
    CodegenOnlyFlag::value("-fira-region=", GCC_ONLY).one_of(&["all", "mixed", "one"]),
    CodegenOnlyFlag::value("-freorder-blocks-algorithm=", GCC_ONLY).one_of(&["simple", "stc"]),
    CodegenOnlyFlag::switch("-moutline", CLANG_ONLY),
    CodegenOnlyFlag::switch("-fsanitize-minimal-runtime", CLANG_ONLY),
    CodegenOnlyFlag::value("-fsanitize-ignorelist=", CLANG_ONLY),
    CodegenOnlyFlag::switch("-fintegrated-as", CLANG_ONLY),
    CodegenOnlyFlag::switch("-fcolor-diagnostics", CLANG_ONLY),
    CodegenOnlyFlag::switch("-fdiagnostics-show-inlining-chain", CLANG_ONLY),
    CodegenOnlyFlag::switch("-Qunused-arguments", CLANG_ONLY).negated_by(&[]),
    CodegenOnlyFlag::value("--warning-suppression-mappings=", CLANG_ONLY),
    CodegenOnlyFlag::exact("/nologo", MSVC_ONLY),
    CodegenOnlyFlag::exact("/c", MSVC_ONLY),
    CodegenOnlyFlag::value("/O", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/GS", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Gy", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Gw", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/GL", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/GR", MSVC_ONLY),
    CodegenOnlyFlag::exact("/GF", MSVC_ONLY),
    CodegenOnlyFlag::value("/Gs", MSVC_ONLY),
    CodegenOnlyFlag::exact("/Ge", MSVC_ONLY),
    CodegenOnlyFlag::exact("/Gh", MSVC_ONLY),
    CodegenOnlyFlag::exact("/GH", MSVC_ONLY),
    CodegenOnlyFlag::exact("/GT", MSVC_ONLY),
    CodegenOnlyFlag::exact("/Gu", MSVC_ONLY),
    CodegenOnlyFlag::exact("/GA", MSVC_ONLY),
    CodegenOnlyFlag::value("/Qspectre", MSVC_ONLY),
    CodegenOnlyFlag::value("/Qpar", MSVC_ONLY),
    CodegenOnlyFlag::value("/Qvec-report:", MSVC_ONLY),
    CodegenOnlyFlag::exact("/QIntel-jcc-erratum", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/guard:ehcont", MSVC_ONLY),
    CodegenOnlyFlag::exact("/homeparams", MSVC_ONLY),
    CodegenOnlyFlag::exact("/jumptablerdata", MSVC_ONLY),
    CodegenOnlyFlag::value("/vlen", MSVC_ONLY),
    CodegenOnlyFlag::exact("/bigobj", MSVC_ONLY),
    CodegenOnlyFlag::exact("/Z7", MSVC_ONLY),
    CodegenOnlyFlag::exact("/Zi", MSVC_ONLY),
    CodegenOnlyFlag::exact("/ZI", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zo", MSVC_ONLY),
    CodegenOnlyFlag::value("/ZH:", MSVC_ONLY).one_of(&["MD5", "SHA1", "SHA_256"]),
    CodegenOnlyFlag::toggle("/JMC", MSVC_ONLY),
    CodegenOnlyFlag::number("/F", MSVC_ONLY),
    CodegenOnlyFlag::value("/Fa", MSVC_ONLY),
    CodegenOnlyFlag::value("/FA", MSVC_ONLY),
    CodegenOnlyFlag::value("/Fd:", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/Fd", MSVC_ONLY),
    CodegenOnlyFlag::value("/Fe:", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/Fe", MSVC_ONLY),
    CodegenOnlyFlag::value("/Fi:", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/Fi", MSVC_ONLY),
    CodegenOnlyFlag::value("/Fm:", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/Fm", MSVC_ONLY),
    CodegenOnlyFlag::value("/Fo:", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/Fo", MSVC_ONLY),
    CodegenOnlyFlag::value("/Fp:", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/Fp", MSVC_ONLY),
    CodegenOnlyFlag::value("/FR:", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/FR", MSVC_ONLY),
    CodegenOnlyFlag::value("/Fr", MSVC_ONLY),
    CodegenOnlyFlag::exact("/FC", MSVC_ONLY),
    CodegenOnlyFlag::exact("/FS", MSVC_ONLY),
    CodegenOnlyFlag::exact("/MP", MSVC_ONLY),
    CodegenOnlyFlag::number("/MP", MSVC_ONLY),
    CodegenOnlyFlag::exact("/showIncludes", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/validate-charset", MSVC_ONLY),
    CodegenOnlyFlag::exact("/fastfail", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/volatileMetadata", MSVC_ONLY),
    CodegenOnlyFlag::value("/sourcelink:", MSVC_ONLY),
    CodegenOnlyFlag::value("/diagnostics:", MSVC_ONLY).one_of(&["caret", "column", "classic"]),
    CodegenOnlyFlag::value("/external:I", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/external:", MSVC_ONLY),
    CodegenOnlyFlag::value("/analyze:ruleset", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/analyze:log", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/analyze:plugin", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/analyze", MSVC_ONLY),
    CodegenOnlyFlag::value("/wd", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/we", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/wo", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/w1", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/w2", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/w3", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/w4", MSVC_ONLY).separate(),
    CodegenOnlyFlag::toggle("/WX", MSVC_ONLY),
    CodegenOnlyFlag::exact("/WL", MSVC_ONLY),
    CodegenOnlyFlag::value("/Wv:", MSVC_ONLY),
    CodegenOnlyFlag::value("/Y", MSVC_ONLY),
    CodegenOnlyFlag::exact("/TC", MSVC_ONLY),
    CodegenOnlyFlag::value("/Tc", MSVC_ONLY).separate(),
    CodegenOnlyFlag::value("/EH", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/permissive", MSVC_ONLY),
    CodegenOnlyFlag::exact("/presetPadding", MSVC_ONLY),
    CodegenOnlyFlag::value("/d2", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:wchar_t", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:forScope", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:inline", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:auto", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:rvalueCast", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:strictStrings", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:__cplusplus", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:externConstexpr", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:throwingNew", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:sizedDealloc", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:threadSafeInit", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:referenceBinding", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:ternary", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:hiddenFriend", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:lambda", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:noexceptTypes", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:twoPhase", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:alignedNew", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:implicitNoexcept", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:enumTypes", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:templateScope", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:checkGwOdr", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:nrvo", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:char8_t", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:gotoScope", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:zeroSizeArrayNew", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:static_assert", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:u8EscapeEncoding", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:externC", MSVC_ONLY),
    CodegenOnlyFlag::toggle("/Zc:tlsGuards", MSVC_ONLY),
];

fn codegen_only_flag(argument: &str) -> Option<&'static CodegenOnlyFlag> {
    CODEGEN_ONLY_FLAGS
        .iter()
        .find(|flag| flag.matches(argument))
}

fn codegen_only_flag_named(spelling: &str) -> Option<&'static CodegenOnlyFlag> {
    CODEGEN_ONLY_FLAGS
        .iter()
        .find(|flag| flag.spelling == spelling)
}

fn ignored_option(argument: &str) -> Option<IgnoredOption> {
    if IGNORED_VALUE_OPTIONS.contains(&argument) {
        return Some(IgnoredOption::TakesValue);
    }
    let joined_value = IGNORED_VALUE_OPTIONS
        .iter()
        .any(|option| argument.len() > option.len() && argument.starts_with(option));
    (IGNORED_DRIVER_FLAGS.contains(&argument) || argument.starts_with("-g") || joined_value)
        .then_some(IgnoredOption::Alone)
}

const SWITCH_OPTS: &[Opt] = &[
    Opt::FloatStore,
    Opt::SinglePrecisionConstant,
    Opt::Asm,
    Opt::GnuInlineAsm,
    Opt::KnrFunctions,
    Opt::OpenMp,
    Opt::OpenMpSimd,
    Opt::ClangTrigraphs,
    Opt::ClangDigraphs,
    Opt::DollarsInIdentifiers,
    Opt::RawStringLiterals,
    Opt::Blocks,
    Opt::DeferTs,
    Opt::PascalStrings,
    Opt::MPascalStrings,
    Opt::FixedPoint,
    Opt::DeleteNullPointerChecks,
    Opt::SmallPic,
    Opt::LargePic,
    Opt::SmallPie,
    Opt::LargePie,
    Opt::StackProtector,
    Opt::RedZone,
    Opt::Rtd,
    Opt::IndirectBranchCsPrefix,
    Opt::Retpoline,
    Opt::X87,
    Opt::SoftFloat,
    Opt::ClangX87,
    Opt::FpRetIn387,
    Opt::ThreeDNow,
    Opt::ThreeDNowA,
    Opt::Freestanding,
    Opt::Hosted,
    Opt::GccStrictFlexArrays,
    Opt::Builtin,
    Opt::UnsignedChar,
    Opt::SignedChar,
    Opt::UnsignedBitfields,
    Opt::SignedBitfields,
    Opt::ShortWchar,
    Opt::ShortEnums,
    Opt::PackStruct,
    Opt::MsBitfields,
    Opt::AlignDouble,
    Opt::Inline,
    Opt::InlineFunctions,
    Opt::InlineHintFunctions,
    Opt::Exceptions,
    Opt::SjljExceptions,
    Opt::SehExceptions,
    Opt::DwarfExceptions,
    Opt::WasmExceptions,
    Opt::MsAnonymousStructs,
    Opt::LateParseAttributes,
    Opt::AsynchronousUnwindTables,
    Opt::Gnu89Inline,
    Opt::Common,
    Opt::MsExtensions,
    Opt::MsCompatibility,
    Opt::AsmBlocks,
    Opt::Wrapv,
    Opt::Trapv,
    Opt::StrictOverflow,
    Opt::RoundingMath,
    Opt::TrappingMath,
    Opt::FastMath,
    Opt::UnsafeMath,
    Opt::AssociativeMath,
    Opt::ReciprocalMath,
    Opt::SignedZeros,
    Opt::MathErrno,
    Opt::FiniteMathOnly,
    Opt::SignalingNans,
    Opt::CxLimitedRange,
    Opt::CxFortranRules,
];

pub struct CompilerArgParser;

impl CompilerArgParser {
    pub fn parse<I>(args: I) -> Result<CompilerArgs, CompilerArgError>
    where
        I: IntoIterator<Item = String>,
    {
        let arguments = args.into_iter().collect::<Vec<_>>();
        let raw = parse_arguments(&arguments)?;
        raw.check_flavor()?;
        let triple = match raw.arch_mode {
            Some(mode) => arch_variant(&raw.target, mode)?,
            None => raw.target.clone(),
        };
        let mut target = TargetInfo::for_triple_and_flavor(&triple, raw.flavor)?;
        target.code16 = raw.arch_mode == Some(ArchMode::Code16);
        validate_rules(&target).check(&raw)?;
        if target.family == TargetFamily::X86 {
            target.abi.default_regparm = raw.regparm.unwrap_or(0);
        }
        target.abi.default_convention = match (target.family, raw.msvc_convention.as_ref()) {
            (TargetFamily::X86, Some((convention, _))) => *convention,
            (TargetFamily::X86_64, Some((crate::ir::CallConv::X86Vectorcall, _))) => {
                crate::ir::CallConv::X86Vectorcall
            }
            _ => crate::ir::CallConv::C,
        };
        let not_on_target = |argument: &str| {
            invalid(
                argument,
                &format!("not supported for target '{}'", target.triple),
            )
        };
        if raw.rtd == Some(true) {
            match target.family {
                TargetFamily::X86 => {
                    target.abi.default_convention = crate::ir::CallConv::X86Stdcall;
                    target.abi.main_takes_default_convention = raw.flavor.is_gcc();
                }
                TargetFamily::X86_64 if raw.flavor.is_gcc() => {}
                _ => return Err(not_on_target("-mrtd")),
            }
        }
        match (target.family, raw.ms_abi, raw.flavor.is_gcc()) {
            (_, None, _)
            | (TargetFamily::X86, Some(_), true)
            | (TargetFamily::X86 | TargetFamily::X86_64, Some(false), _) => {}
            (TargetFamily::X86_64, Some(true), true) => {
                target.abi.default_convention = crate::ir::CallConv::Win64;
                target.abi.main_takes_default_convention = true;
                target.profile.va_list = VaListKind::CharPointer;
            }
            (_, Some(ms), _) => {
                return Err(not_on_target(if ms { "-mabi=ms" } else { "-mabi=sysv" }));
            }
        }
        target.abi.sse_regparm = raw.sse_regparm && target.family == TargetFamily::X86;
        target.abi.struct_return = match (target.family, raw.struct_return) {
            (_, None) => None,
            (TargetFamily::X86, convention) => convention,
            (_, Some(StructReturn::Registers)) if raw.flavor.is_gcc() => None,
            (_, Some(StructReturn::Memory)) if raw.flavor.is_gcc() => Some(StructReturn::Memory),
            (_, Some(StructReturn::Memory)) => return Err(not_on_target("-fpcc-struct-return")),
            (_, Some(StructReturn::Registers)) => {
                return Err(not_on_target("-freg-struct-return"));
            }
        };
        let (msvc_arch, msvc_apx, msvc_arm64_arch) = if target.family == TargetFamily::AArch64 {
            let arm64 = resolve_msvc_arm64_arch(&raw.msvc_arch, &raw.msvc_features)?;
            (None, false, arm64)
        } else {
            let arch = resolve_msvc_arch(target.family, &raw.msvc_arch)?;
            (
                arch,
                resolve_msvc_apx(target.family, &raw.msvc_features)?,
                None,
            )
        };
        if raw.flavor.is_msvc() {
            check_msvc_conflicts(&raw.occurrences)?;
            check_msvc_target_options(&raw, target.family, msvc_arch)?;
        }
        let mut isa = raw.isa.clone();
        if let Some(arch) = msvc_arch {
            request_msvc_arch(arch, &mut isa.x86);
        }
        if let Some(arch) = msvc_arm64_arch {
            isa.march = Some(March::Arm(msvc_arm64_march(arch)));
        }
        if crate::target_registry::is_bare_arm(&raw.target) && isa.march.is_none() {
            return Err(invalid(
                &raw.target,
                "the default architecture of a bare arm triple (ARMv4T) is not modeled; pass -march=armv7-a or -march=armv8-a",
            ));
        }
        target.isa = TargetIsa::resolve(target.family, target.environment, &isa, raw.flavor)
            .map_err(|reason| invalid(&raw.target, &reason))?;
        let flavor = raw.flavor;
        let mut codegen = codegen_options(&raw, &target);
        codegen.sanitizers = crate::sanitizers::Sanitizers::resolve(
            &raw.sanitize,
            flavor,
            target.family,
            target.os,
            codegen.optimization,
        )?;
        let layout = LayoutOptions {
            long_double: raw.long_double,
            x87_long_double_bytes: raw.x87_long_double_bytes,
            preferred_stack_alignment: raw
                .preferred_stack_boundary
                .map(|exponent| 1u32 << exponent)
                .or(raw.stack_alignment),
            char_signed: raw.char_signed,
            short_wchar: raw.short_wchar,
            short_enums: raw.short_enums.unwrap_or(false),
            default_max_field_alignment: raw.default_max_field_alignment(),
            pack_records: flavor.is_gcc() && raw.pack_struct == Some(true),
            ms_bitfields: raw.ms_bitfields.unwrap_or(false),
            align_double: raw.align_double == Some(true),
            align_long_double: flavor.is_clang() && raw.align_double == Some(true),
            unsigned_bitfields: flavor.is_gcc() && raw.unsigned_bitfields == Some(true),
        };
        let mut math = MathOptions::resolve(flavor, &raw.math);
        math.contract = raw.fp_contract(&math);
        let mut options = CompilerOptions::from_values(
            flavor,
            layout,
            raw.diagnostics,
            OperationValues {
                signed_overflow: raw.signed_overflow,
                strict_overflow: raw.strict_overflow,
                math,
            },
        );
        options.iso_flt_eval_method = raw.iso_flt_eval_method;
        options.float_store = raw.float_store == Some(true);
        options.single_precision_constant = raw.single_precision_constant == Some(true);
        options.inline_semantics = raw.gnu89_inline.map(|enabled| {
            use crate::compiler_options::InlineSemantics;
            if enabled {
                InlineSemantics::SupressDef
            } else {
                InlineSemantics::ProvideDef
            }
        });
        options.codegen = codegen;
        options.common = raw.common.unwrap_or(false);
        options.graphs = SourceGraphs {
            trigraphs: raw.trigraphs,
            digraphs: raw.digraphs,
            dollars: raw.dollars_in_identifiers,
            raw_strings: raw.raw_string_literals,
            blocks: raw.blocks,
            defer_ts: raw.defer_ts,
            pascal_strings: raw.pascal_strings,
            fixed_point: raw.fixed_point,
        };
        options.microsoft = MicrosoftFlags {
            extensions: raw.ms_extensions,
            compatibility: raw.ms_compatibility,
            asm_blocks: raw.asm_blocks == Some(true),
            anonymous_structs: raw.ms_anonymous_structs,
            c11_atomics: raw.c11_atomics,
            warning_level: raw.msvc_warning_level,
            source_charset: raw
                .msvc_source_charset
                .map(|(charset, _)| charset)
                .or(raw.msvc_utf8.then_some(Charset::Utf8)),
            execution_charset: raw
                .msvc_execution_charset
                .map(|(charset, _)| charset)
                .or(raw.msvc_utf8.then_some(Charset::Utf8)),
            utf8: raw.msvc_utf8,
            floating_point: raw.msvc_floating_point,
            arch: msvc_arch,
            apx: msvc_apx,
            arm64_arch: msvc_arm64_arch,
            runtime_library: raw.msvc_runtime_library,
            debug_dll: raw.msvc_debug_dll,
            runtime_checks: raw.msvc_runtime_checks,
            iso_volatile: raw.msvc_iso_volatile,
            sdl: raw.msvc_sdl,
            kernel: raw.msvc_kernel,
            address_sanitizer: raw.msvc_address_sanitizer,
            control_flow_guard: raw.msvc_control_flow_guard,
            no_default_lib: raw.msvc_no_default_lib,
            favor: raw.msvc_favor,
            intel_float_conversions: raw.msvc_fpcvt,
            strict_ansi: raw.msvc_strict_ansi,
            stdc_macro: raw.msvc_stdc_macro,
            undefine_predefined: raw.msvc_undefine_predefined,
        };
        let floating_point = raw.msvc_floating_point;
        if floating_point.model == Some(MsvcFloatingModel::Strict) {
            options.operations.floating.rounding = Rounding::Environment;
        }
        if floating_point.exceptions() {
            options.operations.floating.exceptions = Exceptions::Observable;
        }
        if floating_point.model == Some(MsvcFloatingModel::Fast) {
            options.math.contract = Some(Contraction::Fast);
        } else if floating_point.contract {
            options.math.contract = Some(Contraction::On);
        }
        options.asm_dialect = raw.asm_dialect.unwrap_or_default();
        options.explicit_standard = raw.standard.is_some();
        options.hosted = raw.hosted.unwrap_or(true);
        options.library_builtins = LibraryBuiltins {
            enabled: options.hosted && raw.builtin.unwrap_or(true),
            disabled: raw.no_builtin,
        };
        options.nostdinc = raw.nostdinc;
        options.implicit_stdc_predef = options.hosted && !raw.nostdinc;
        options.asynchronous_unwind_tables = raw
            .asynchronous_unwind_tables
            .unwrap_or(options.hosted || !flavor.is_clang());
        options.late_parsed_attributes = raw.late_parsed_attributes == Some(true);
        options.openmp = raw.openmp_date.is_some();
        options.strict_flex_arrays = raw.strict_flex_arrays.unwrap_or(0);
        options.macro_prefix_map = raw.macro_prefix_map;
        options.fixed_registers = raw.fixed_registers;
        options.gnu_keywords = raw.gnu_keywords;
        options.gnu_inline_asm = raw.gnu_inline_asm.unwrap_or(true);
        options.knr_functions = raw.knr_functions.unwrap_or(true);
        options.undef_predefines = raw.undef_predefines;
        options.force_enable_int128 = raw.force_enable_int128;
        options.gnuc_version = raw.gnuc_version;
        options.msc_version = raw.msc_version.filter(|version| *version != [0; 3]);
        options.gnu_charsets = gnu_charsets(
            raw.input_charset.as_ref(),
            raw.exec_charset.as_ref(),
            raw.wide_exec_charset.as_ref(),
            flavor,
            options.effective_target(target.clone()).wchar_width,
        )?;
        Ok(CompilerArgs {
            options,
            defines: raw.defines,
            preprocessor_inputs: raw.preprocessor_inputs,
            standard: raw
                .standard
                .unwrap_or(LanguageStandard::default_for(flavor)),
            include: raw.include,
            iquote: raw.iquote,
            isystem: raw.isystem,
            idirafter: raw.idirafter,
            isysroot: raw.isysroot,
            sysroot: raw.sysroot,
            nostdlibinc: raw.nostdlibinc,
            flavor,
            compiler: raw.compiler,
            target,
            search_spellings: std::collections::BTreeMap::new(),
        })
    }

    pub fn parse_in<I>(args: I, directory: &Path) -> Result<CompilerArgs, CompilerArgError>
    where
        I: IntoIterator<Item = String>,
    {
        let mut parsed = Self::parse(args)?;
        parsed.resolve_paths_in(directory);
        Ok(parsed)
    }
}

fn gnu_narrow_charset(
    requested: Option<&(String, String)>,
    flavor: CompilerFlavor,
) -> Result<Option<(Charset, String)>, CompilerArgError> {
    match requested {
        Some((name, argument)) if flavor.is_clang() => {
            if !name.eq_ignore_ascii_case("utf-8") {
                return Err(invalid(argument, &format!("invalid value '{name}'")));
            }
            Ok(None)
        }
        Some((name, argument)) => {
            let charset = Charset::parse_gnu(name).ok_or_else(|| {
                invalid(
                    argument,
                    &format!("character set '{name}' is not supported"),
                )
            })?;
            Ok(Some((charset, name.clone())))
        }
        None => Ok(None),
    }
}

fn gnu_charsets(
    input_charset: Option<&(String, String)>,
    exec_charset: Option<&(String, String)>,
    wide_exec_charset: Option<&(String, String)>,
    flavor: CompilerFlavor,
    wchar_width: u32,
) -> Result<GnuCharsets, CompilerArgError> {
    let input = gnu_narrow_charset(input_charset, flavor)?.map(|(charset, _)| charset);
    let execution = gnu_narrow_charset(exec_charset, flavor)?;
    let wide_execution = match wide_exec_charset {
        Some((name, argument)) => {
            let charset = WideCharset::parse_gnu(name)
                .filter(|charset| charset.width == wchar_width)
                .ok_or_else(|| {
                    invalid(
                        argument,
                        &format!("character set '{name}' is not supported for a {wchar_width}-bit wchar_t"),
                    )
                })?;
            Some((charset, name.clone()))
        }
        None => None,
    };
    Ok(GnuCharsets {
        input,
        execution,
        wide_execution,
    })
}

fn parse_ms_compatibility_version(version: &str) -> Option<[u32; 3]> {
    let mut parts = [0; 3];
    for (index, piece) in version.split('.').enumerate() {
        if piece.is_empty() || !piece.bytes().all(|byte| byte.is_ascii_digit()) || index > 3 {
            return None;
        }
        if let Some(part) = parts.get_mut(index) {
            *part = piece.parse().ok()?;
        }
    }
    Some(parts)
}

fn parse_msc_version(version: &str) -> Option<[u32; 3]> {
    if version.is_empty() || !version.bytes().all(|byte| byte.is_ascii_digit()) {
        return None;
    }
    let mut value: u32 = version.parse().ok()?;
    if value < 100 {
        return Some([value, 0, 0]);
    }
    let (mut build, mut factor) = (0, 1);
    while value > 10000 {
        build += value % 10 * factor;
        value /= 10;
        factor *= 10;
    }
    Some([value / 100, value % 100, build])
}

fn parse_gnuc_version(version: &str) -> Option<[u32; 3]> {
    let mut parts = [0; 3];
    if version.is_empty() {
        return Some(parts);
    }
    let mut pieces = version.split('.');
    for (index, part) in parts.iter_mut().enumerate() {
        let Some(piece) = pieces.next() else {
            break;
        };
        if piece.is_empty() || !piece.bytes().all(|byte| byte.is_ascii_digit()) {
            return None;
        }
        *part = piece.parse().ok()?;
        if index > 0 && *part >= 100 {
            return None;
        }
    }
    pieces.next().is_none().then_some(parts)
}

fn parse_pedantic(argument: &str, diagnostics: &mut DiagnosticOptions) -> bool {
    match argument {
        "-pedantic" | "--pedantic" | "-Wpedantic" => diagnostics.pedantic = true,
        "-pedantic-errors" | "--pedantic-errors" => diagnostics.pedantic_errors = true,
        "-Wno-pedantic" => {
            diagnostics.pedantic = false;
            diagnostics.pedantic_errors = false;
        }
        _ => return false,
    }
    true
}

// unrecognized -W names are accepted and ignored, as clang does by default
fn apply_warning_flag(name: &str, diagnostics: &mut DiagnosticOptions) {
    if name == "error" {
        diagnostics.werror = true;
    } else if name == "no-error" {
        diagnostics.werror = false;
    } else if let Some(name) = name.strip_prefix("error=") {
        for warning in Warning::group(name) {
            diagnostics.set_error(warning, true);
        }
    } else if let Some(name) = name.strip_prefix("no-error=") {
        match Warning::from_name(name) {
            Some(warning) => diagnostics.set_error(warning, false),
            None => {
                for warning in Warning::group(name) {
                    diagnostics.set_no_error_from_group(warning);
                }
            }
        }
    } else if let Some(name) = name.strip_prefix("no-") {
        for warning in Warning::group(name) {
            diagnostics.set_enabled(warning, false);
        }
    } else {
        for warning in Warning::group(name) {
            diagnostics.set_enabled(warning, true);
        }
    }
}

fn parse_arguments(arguments: &[String]) -> Result<ParsedCompilerArgs, CompilerArgError> {
    let mut parsed = ParsedCompilerArgs {
        flavor: CompilerFlavor::Clang,
        target: crate::target_registry::host()
            .map_or("x86_64-unknown-linux-gnu", |spec| spec.triple)
            .into(),
        ..ParsedCompilerArgs::default()
    };
    let mut index = 0;
    while index < arguments.len() {
        let argument = &arguments[index];
        if let Some(ignored) = ignored_option(argument) {
            if ignored == IgnoredOption::TakesValue {
                next_value(arguments, &mut index, argument, "")?;
            }
        } else if let Some(flag) = codegen_only_flag(argument) {
            flag.check_value(argument)?;
            parsed.saw(Opt::CodegenOnly(flag.spelling), argument);
            parsed.stack_protector_guard |= flag.spelling.starts_with("-mstack-protector-guard");
            if flag.spelling == "-fomit-frame-pointer" {
                parsed.omit_frame_pointer = Some(argument == flag.spelling);
            }
            if flag.separate && argument == flag.spelling {
                next_value(arguments, &mut index, argument, "")?;
            }
        } else if let Some((opt, value)) = SWITCH_OPTS
            .iter()
            .find_map(|opt| opt.parse_switch(argument).map(|value| (*opt, value)))
        {
            parsed.saw(opt, argument);
            match opt {
                Opt::Wrapv => parsed.wrapv = Some(value),
                Opt::Trapv => parsed.trapv = Some(value),
                Opt::StrictOverflow => parsed.strict_overflow = Some(value),
                _ if let Some(switch) = opt.math_switch() => parsed.math.push((switch, value)),
                Opt::Gnu89Inline => parsed.gnu89_inline = Some(value),
                Opt::Common => parsed.common = Some(value),
                Opt::FloatStore => parsed.float_store = Some(value),
                Opt::SinglePrecisionConstant => parsed.single_precision_constant = Some(value),
                Opt::ClangTrigraphs => parsed.trigraphs = Some(value),
                Opt::ClangDigraphs => parsed.digraphs = Some(value),
                Opt::DollarsInIdentifiers => parsed.dollars_in_identifiers = Some(value),
                Opt::RawStringLiterals => parsed.raw_string_literals = Some(value),
                Opt::Blocks => parsed.blocks = Some(value),
                Opt::DeferTs => parsed.defer_ts = Some(value),
                Opt::PascalStrings | Opt::MPascalStrings => parsed.pascal_strings = Some(value),
                Opt::FixedPoint => parsed.fixed_point = Some(value),
                Opt::MsExtensions => {
                    parsed.ms_extensions = Some(value);
                    parsed.ms_anonymous_structs = Some(value);
                }
                Opt::MsCompatibility => {
                    parsed.ms_compatibility = Some(value);
                    if value {
                        parsed.ms_anonymous_structs = Some(true);
                    }
                }
                Opt::AsmBlocks => parsed.asm_blocks = Some(value),
                Opt::Asm => parsed.gnu_keywords = Some(value),
                Opt::GnuInlineAsm => parsed.gnu_inline_asm = Some(value),
                Opt::KnrFunctions => parsed.knr_functions = Some(value),
                Opt::Builtin => parsed.builtin = Some(value),
                Opt::UnsignedChar => parsed.char_signed = Some(!value),
                Opt::SignedChar => parsed.char_signed = Some(value),
                Opt::UnsignedBitfields => parsed.unsigned_bitfields = Some(value),
                Opt::SignedBitfields => parsed.unsigned_bitfields = Some(!value),
                Opt::ShortWchar => parsed.short_wchar = Some(value),
                Opt::ShortEnums => parsed.short_enums = Some(value),
                Opt::PackStruct => parsed.pack_struct = Some(value),
                Opt::MsBitfields => parsed.ms_bitfields = Some(value),
                Opt::AlignDouble => parsed.align_double = Some(value),
                Opt::Inline => parsed.inline = Some(value),
                Opt::InlineFunctions | Opt::InlineHintFunctions => {
                    parsed.inline_functions = Some(value)
                }
                Opt::OpenMp => parsed.openmp = Some(value),
                Opt::OpenMpSimd => parsed.openmp_simd = Some(value),
                Opt::Exceptions => parsed.exceptions = Some(value),
                Opt::SjljExceptions if value => {
                    parsed.exception_model_macro = Some("__USING_SJLJ_EXCEPTIONS__");
                }
                Opt::SehExceptions if value => parsed.exception_model_macro = Some("__SEH__"),
                Opt::DwarfExceptions | Opt::WasmExceptions if value => {
                    parsed.exception_model_macro = None;
                }
                Opt::SjljExceptions
                | Opt::SehExceptions
                | Opt::DwarfExceptions
                | Opt::WasmExceptions => {}
                Opt::MsAnonymousStructs => parsed.ms_anonymous_structs = Some(value),
                Opt::LateParseAttributes => parsed.late_parsed_attributes = Some(value),
                Opt::AsynchronousUnwindTables => parsed.asynchronous_unwind_tables = Some(value),
                Opt::Freestanding => parsed.hosted = Some(!value),
                Opt::Hosted => parsed.hosted = Some(value),
                Opt::GccStrictFlexArrays => {
                    parsed.strict_flex_arrays = Some(if value { 3 } else { 0 })
                }
                Opt::SmallPic | Opt::LargePic | Opt::SmallPie | Opt::LargePie => {
                    parsed.pic = Some(if value {
                        Pic {
                            level: if matches!(opt, Opt::SmallPic | Opt::SmallPie) {
                                1
                            } else {
                                2
                            },
                            executable: matches!(opt, Opt::SmallPie | Opt::LargePie),
                        }
                    } else {
                        Pic::OFF
                    })
                }
                Opt::StackProtector => {
                    parsed.stack_protector = Some(if value {
                        StackProtector::On
                    } else {
                        StackProtector::Off
                    })
                }
                Opt::RedZone => parsed.red_zone = Some(value),
                Opt::Rtd => parsed.rtd = Some(value),
                Opt::IndirectBranchCsPrefix => parsed.indirect_branch_cs_prefix = Some(value),
                Opt::Retpoline => parsed.retpoline = Some(value),
                Opt::X87 | Opt::ClangX87 => parsed.isa.x86.set(X86Feature::X87, value),
                Opt::SoftFloat => {
                    parsed.isa.soft_float = Some(value);
                    parsed.isa.float_abi = None;
                }
                Opt::FpRetIn387 => {
                    if !value {
                        parsed.isa.x86.set_for_clang(X86Feature::X87, false);
                    }
                }
                Opt::ThreeDNow => parsed.three_dnow = Some(u8::from(value)),
                Opt::ThreeDNowA => parsed.three_dnow = Some(if value { 2 } else { 0 }),
                Opt::DeleteNullPointerChecks => parsed.delete_null_pointer_checks = Some(value),
                _ => return Err(invalid(argument, "unknown flag")),
            }
        } else if let Some(level) = match argument.as_str() {
            "-fstack-protector-strong" => Some((Opt::StackProtectorLevel, StackProtector::Strong)),
            "-fstack-protector-all" => Some((Opt::StackProtectorLevel, StackProtector::All)),
            "-fstack-protector-explicit" => {
                Some((Opt::StackProtectorExplicit, StackProtector::Explicit))
            }
            _ => None,
        } {
            parsed.saw(level.0, argument);
            parsed.stack_protector = Some(level.1);
        } else if argument == "-fcf-protection" || argument.starts_with("-fcf-protection=") {
            parsed.saw(Opt::CfProtection, argument);
            parsed.cf_protection.push(
                match argument.strip_prefix("-fcf-protection").unwrap_or_default() {
                    "" | "=full" => 3,
                    "=none" => 0,
                    "=branch" => 1,
                    "=return" => 2,
                    "=check" => 8,
                    _ => return Err(invalid(argument, "unknown control-flow protection level")),
                },
            );
        } else if argument.starts_with("-fsanitize=") || argument.starts_with("-fno-sanitize=") {
            parsed.saw(Opt::Sanitize, argument);
            parsed.sanitize.push(argument.clone());
        } else if [
            "-fsanitize-recover=",
            "-fno-sanitize-recover=",
            "-fsanitize-trap=",
            "-fno-sanitize-trap=",
        ]
        .iter()
        .any(|prefix| argument.starts_with(prefix))
        {
            parsed.saw(Opt::SanitizeChecks, argument);
            parsed.sanitize.push(argument.clone());
        } else if argument.starts_with("-fsanitize-coverage=")
            || argument.starts_with("-fno-sanitize-coverage=")
        {
            parsed.saw(Opt::SanitizeCoverage, argument);
            parsed.sanitize.push(argument.clone());
        } else if argument == "-trigraphs" || argument == "--trigraphs" {
            parsed.saw(Opt::Trigraphs, argument);
            parsed.trigraphs = Some(true);
        } else if argument == "-pthread" {
            parsed.saw(Opt::Pthread, argument);
            parsed.pthread = true;
        } else if parsed.flavor.is_clang() && argument == "-fforce-enable-int128" {
            parsed.saw(Opt::ForceEnableInt128, argument);
            parsed.force_enable_int128 = true;
        } else if let Some(runtime) = argument.strip_prefix("-fopenmp=") {
            parsed.saw(Opt::OpenMpRuntime, argument);
            parsed.openmp = Some(true);
            parsed.openmp_runtime = Some(runtime.into());
        } else if let Some(version) = argument.strip_prefix("-fopenmp-version=") {
            parsed.saw(Opt::OpenMpVersion, argument);
            parsed.openmp_version = Some(version.into());
        } else if argument == "-w" {
            parsed.saw(Opt::NoWarnings, argument);
            parsed.diagnostics.ignore_warnings = true;
        } else if argument == "/Zc:preprocessor" {
            parsed.saw(Opt::ConformingPreprocessor, argument);
        } else if argument == "/J" {
            parsed.saw(Opt::MsvcUnsignedChar, argument);
            parsed.char_signed = Some(false);
        } else if let Some(alignment) = argument.strip_prefix("/Zp") {
            parsed.saw(Opt::MsvcPack, argument);
            let alignment = match alignment {
                "" => 1,
                _ => {
                    match parse_value::<u32>(alignment.to_owned(), argument, "numeric argument")? {
                        alignment @ (1 | 2 | 4 | 8 | 16) => alignment,
                        _ => 8,
                    }
                }
            };
            parsed.pack_struct_alignment = Some(alignment);
        } else if argument == "-fpermissive" || argument == "-fno-permissive" {
            parsed.saw(Opt::Permissive, argument);
            parsed.diagnostics.permissive = argument == "-fpermissive";
        } else if let Some(value) = argument.strip_prefix("-fzero-init-padding-bits=") {
            parsed.saw(Opt::ZeroInitPaddingBits, argument);
            parsed.zero_init_padding_bits = Some(parse_value(
                value.to_owned(),
                argument,
                "padding initialization",
            )?);
        } else if let Some(value) = argument.strip_prefix("-fexcess-precision=") {
            parsed.saw(Opt::ExcessPrecision, argument);
            let fast = match value {
                "fast" => true,
                "standard" | "16" => false,
                _ => return Err(invalid(argument, "expected one of fast, standard, 16")),
            };
            parsed.math.push((MathSwitch::FastExcessPrecision, fast));
        } else if let Some(value) = argument.strip_prefix("-fpermitted-flt-eval-methods=") {
            parsed.saw(Opt::PermittedFltEvalMethods, argument);
            if !matches!(value, "c11" | "ts-18661-3") {
                return Err(invalid(argument, "expected one of c11, ts-18661-3"));
            }
            parsed.iso_flt_eval_method = true;
        } else if let Some(value) = argument.strip_prefix("-ftrivial-auto-var-init=") {
            parsed.saw(Opt::TrivialAutoVarInit, argument);
            parsed.trivial_auto_var_init = Some(parse_value(
                value.to_owned(),
                argument,
                "automatic variable initialization",
            )?);
        } else if let Some(mapping) = argument
            .strip_prefix("-fmacro-prefix-map=")
            .or_else(|| argument.strip_prefix("-ffile-prefix-map="))
        {
            parsed.saw(Opt::MacroPrefixMap, argument);
            let (old, new) = mapping
                .split_once('=')
                .ok_or_else(|| invalid(argument, "expected OLD=NEW"))?;
            parsed
                .macro_prefix_map
                .push((old.to_owned(), new.to_owned()));
        } else if let Some(register) = argument
            .strip_prefix("-ffixed-")
            .filter(|register| !register.is_empty())
        {
            parsed.saw(Opt::FixedRegister, argument);
            parsed.fixed_registers.push(register.to_owned());
        } else if argument == "-mllvm" || argument.starts_with("-mllvm=") {
            parsed.saw(Opt::Mllvm, argument);
            if argument == "-mllvm" {
                index += 1;
                if index == arguments.len() {
                    return Err(invalid(argument, "missing value"));
                }
            }
        } else if let Some(mode) = argument.strip_prefix("-mfunction-return=") {
            parsed.saw(Opt::FunctionReturn, argument);
            parsed.function_return_thunk_extern = Some(match mode {
                "thunk-extern" => true,
                "keep" | "thunk" | "thunk-inline" => false,
                _ => return Err(invalid(argument, "unknown function return mode")),
            });
        } else if let Some(model) = argument.strip_prefix("-mcmodel=") {
            parsed.saw(Opt::CodeModel, argument);
            parsed.code_model = Some(
                CodeModel::parse(model).ok_or_else(|| invalid(argument, "unknown code model"))?,
            );
        } else if let Some(mode) = match argument.as_str() {
            "-m16" => Some(ArchMode::Code16),
            "-m32" => Some(ArchMode::Bits32),
            "-m64" => Some(ArchMode::Bits64),
            "-mx32" => Some(ArchMode::X32),
            _ => None,
        } {
            parsed.saw(Opt::ArchMode, argument);
            parsed.arch_mode = Some(mode);
        } else if let Some(count) = argument.strip_prefix("-mregparm=") {
            parsed.saw(Opt::RegParm, argument);
            parsed.regparm = Some(parse_value(count.to_owned(), argument, "register count")?);
        } else if let Some(convention) = match argument.as_str() {
            "-fpcc-struct-return" => Some(StructReturn::Memory),
            "-freg-struct-return" => Some(StructReturn::Registers),
            _ => None,
        } {
            parsed.saw(Opt::StructReturn, argument);
            parsed.struct_return = Some(convention);
        } else if let Some(ms) = match argument.as_str() {
            "-mabi=ms" => Some(true),
            "-mabi=sysv" => Some(false),
            _ => None,
        } {
            parsed.saw(Opt::X86Abi, argument);
            parsed.ms_abi = Some(ms);
        } else if argument == "-msseregparm" {
            parsed.saw(Opt::SseRegParm, argument);
            parsed.sse_regparm = true;
        } else if let Some(function) = argument
            .strip_prefix("-fno-builtin-")
            .filter(|function| !function.is_empty())
        {
            parsed.saw(Opt::NoBuiltinFunction, argument);
            parsed.no_builtin.push(function.to_owned());
        } else if let Some(alignment) = argument.strip_prefix("-fpack-struct=") {
            parsed.saw(Opt::PackStructAlignment, argument);
            parsed.pack_struct_alignment =
                Some(parse_value(alignment.to_owned(), argument, "alignment")?);
        } else if let Some(range) = argument.strip_prefix("-fcomplex-arithmetic=") {
            parsed.saw(Opt::ComplexArithmetic, argument);
            let range = match range {
                "basic" => ComplexMethod::Basic,
                "improved" => ComplexMethod::Improved,
                "full" => ComplexMethod::Full,
                "promoted" => ComplexMethod::Promoted,
                _ => {
                    return Err(invalid(
                        argument,
                        "expected one of basic, improved, full, promoted",
                    ));
                }
            };
            parsed
                .math
                .push((MathSwitch::ComplexArithmetic(range), true));
        } else if let Some(model) = argument.strip_prefix("-ffp-model=") {
            parsed.saw(Opt::FpModel, argument);
            let model = match model {
                "precise" => FpModel::Precise,
                "strict" => FpModel::Strict,
                "fast" => FpModel::Fast,
                "aggressive" => FpModel::Aggressive,
                _ => {
                    return Err(invalid(
                        argument,
                        "expected one of precise, strict, fast, aggressive",
                    ));
                }
            };
            parsed.math.push((MathSwitch::Model(model), true));
        } else if let Some(style) = argument.strip_prefix("-ffp-contract=") {
            parsed.saw(Opt::FpContract, argument);
            let request = FpContract::parse(style).ok_or_else(|| {
                invalid(
                    argument,
                    "expected one of off, on, fast, fast-honor-pragmas",
                )
            })?;
            parsed.fp_contract = Some((request, parsed.math.len()));
        } else if let Some(level) = argument.strip_prefix("-fstrict-flex-arrays=") {
            parsed.saw(Opt::StrictFlexArrays, argument);
            parsed.strict_flex_arrays = Some(parse_value(level.to_owned(), argument, "level")?);
        } else if let Some(name) = argument.strip_prefix("-finput-charset=") {
            parsed.saw(Opt::InputCharset, argument);
            parsed.input_charset = Some((name.to_owned(), argument.clone()));
        } else if let Some(name) = argument.strip_prefix("-fexec-charset=") {
            parsed.saw(Opt::ExecCharset, argument);
            parsed.exec_charset = Some((name.to_owned(), argument.clone()));
        } else if let Some(name) = argument.strip_prefix("-fwide-exec-charset=") {
            parsed.saw(Opt::WideExecCharset, argument);
            parsed.wide_exec_charset = Some((name.to_owned(), argument.clone()));
        } else if let Some(value) = option_value(argument, "D") {
            parsed.saw(Opt::Define, argument);
            let define = next_value(arguments, &mut index, argument, value)?;
            parsed.defines.push(define.clone());
            parsed
                .preprocessor_inputs
                .macros
                .push(MacroOption::Define(define));
        } else if let Some(value) = argument.strip_prefix("/D") {
            parsed.saw(Opt::MsvcDefine, argument);
            let define = next_value(arguments, &mut index, argument, value)?.replace('#', "=");
            parsed.defines.push(define.clone());
            parsed
                .preprocessor_inputs
                .macros
                .push(MacroOption::Define(define));
        } else if let Some(value) = argument.strip_prefix("/U") {
            parsed.saw(Opt::MsvcUndef, argument);
            parsed
                .preprocessor_inputs
                .macros
                .push(MacroOption::Undef(next_value(
                    arguments, &mut index, argument, value,
                )?));
        } else if let Some(value) = argument.strip_prefix("/FI") {
            parsed.saw(Opt::MsvcForceInclude, argument);
            parsed
                .preprocessor_inputs
                .includes
                .push(PathBuf::from(next_value(
                    arguments, &mut index, argument, value,
                )?));
        } else if let Some(value) = argument.strip_prefix("/I") {
            parsed.saw(Opt::MsvcInclude, argument);
            parsed
                .include
                .push(next_value(arguments, &mut index, argument, value)?);
        } else if argument == "/X" {
            parsed.saw(Opt::MsvcNoStandardIncludes, argument);
            parsed.nostdlibinc = true;
        } else if let Some(standard) = argument.strip_prefix("/std:") {
            parsed.saw(Opt::MsvcStandard, argument);
            parsed.standard = Some(match standard {
                "c11" => LanguageStandard::C11,
                "c17" => LanguageStandard::C17,
                "clatest" => LanguageStandard::C23,
                _ if standard.starts_with("c++") => {
                    return Err(invalid(argument, "a C++ standard does not apply to C"));
                }
                _ => return Err(invalid(argument, "expected one of c11, c17, clatest")),
            });
        } else if argument == "/experimental:c11atomics" {
            parsed.saw(Opt::MsvcC11Atomics, argument);
            parsed.c11_atomics = true;
        } else if let Some(convention) = msvc_convention(argument) {
            parsed.saw(Opt::MsvcCallingConvention, argument);
            if let Some((previous, spelling)) = &parsed.msvc_convention
                && *previous != convention
            {
                return Err(invalid(argument, &format!("incompatible with {spelling}")));
            }
            parsed.msvc_convention = Some((convention, argument.clone()));
        } else if let Some(mode) = argument.strip_prefix("/fp:") {
            parsed.saw(Opt::MsvcFloatingPoint, argument);
            let floating_point = &mut parsed.msvc_floating_point;
            let conflict = match mode {
                "strict" if floating_point.contract => Some("/fp:contract"),
                "contract" if floating_point.model == Some(MsvcFloatingModel::Strict) => {
                    Some("/fp:strict")
                }
                "fast" if floating_point.except == Some(true) => Some("/fp:except"),
                "except" if floating_point.model == Some(MsvcFloatingModel::Fast) => {
                    Some("/fp:fast")
                }
                "precise" | "strict" | "fast" | "contract" | "except" | "except-" => None,
                _ => {
                    return Err(invalid(
                        argument,
                        "expected one of precise, strict, fast, contract, except, except-",
                    ));
                }
            };
            if let Some(previous) = conflict {
                return Err(invalid(argument, &format!("incompatible with {previous}")));
            }
            match mode {
                "precise" => floating_point.model = Some(MsvcFloatingModel::Precise),
                "strict" => floating_point.model = Some(MsvcFloatingModel::Strict),
                "fast" => {
                    floating_point.model = Some(MsvcFloatingModel::Fast);
                    floating_point.contract = false;
                }
                "contract" => floating_point.contract = true,
                "except" => floating_point.except = Some(true),
                _ => floating_point.except = Some(false),
            }
        } else if argument.starts_with("/arch:") {
            parsed.saw(Opt::MsvcArch, argument);
            parsed.msvc_arch.push(argument.clone());
        } else if argument.starts_with("/feature:") {
            parsed.saw(Opt::MsvcFeature, argument);
            parsed.msvc_features.push(argument.clone());
        } else if argument == "/utf-8" {
            parsed.saw(Opt::MsvcUtf8, argument);
            if let Some((_, spelling)) = parsed
                .msvc_source_charset
                .as_ref()
                .or(parsed.msvc_execution_charset.as_ref())
            {
                return Err(invalid(argument, &format!("incompatible with {spelling}")));
            }
            parsed.msvc_utf8 = true;
        } else if let Some((slot, name)) = argument
            .strip_prefix("/source-charset:")
            .map(|name| (&mut parsed.msvc_source_charset, name))
            .or_else(|| {
                argument
                    .strip_prefix("/execution-charset:")
                    .map(|name| (&mut parsed.msvc_execution_charset, name))
            })
        {
            let charset = Charset::parse_msvc(name).ok_or_else(|| {
                invalid(
                    argument,
                    &format!("character set '{name}' is not supported"),
                )
            })?;
            *slot = Some((charset, argument.clone()));
            if parsed.msvc_utf8 {
                return Err(invalid(argument, "incompatible with /utf-8"));
            }
            parsed.saw(Opt::MsvcCharset, argument);
        } else if let Some(library) = msvc_runtime_library(argument) {
            parsed.saw(Opt::MsvcRuntimeLibrary, argument);
            match library {
                Some(library) => {
                    parsed.msvc_runtime_library = Some(library);
                    parsed.msvc_debug_dll = false;
                }
                None => parsed.msvc_debug_dll |= argument == "/LDd",
            }
        } else if let Some(checks) = argument.strip_prefix("/RTC") {
            parsed.saw(Opt::MsvcRuntimeChecks, argument);
            if checks.is_empty() || !checks.chars().all(|check| "1suc".contains(check)) {
                return Err(invalid(argument, "expected a combination of 1, s, u, c"));
            }
            let conversion = parsed
                .msvc_runtime_checks
                .is_some_and(|checks| checks.conversion);
            parsed.msvc_runtime_checks = Some(MsvcRuntimeChecks {
                conversion: conversion || checks.contains('c'),
            });
        } else if let Some(model) = argument.strip_prefix("/volatile:") {
            parsed.saw(Opt::MsvcVolatile, argument);
            parsed.msvc_iso_volatile = Some(match model {
                "iso" => true,
                "ms" => false,
                _ => return Err(invalid(argument, "expected one of iso, ms")),
            });
        } else if argument == "/sdl" || argument == "/sdl-" {
            parsed.saw(Opt::MsvcSdl, argument);
            parsed.msvc_sdl = argument == "/sdl";
        } else if argument == "/kernel" {
            parsed.saw(Opt::MsvcKernel, argument);
            parsed.msvc_kernel = true;
        } else if let Some(sanitizer) = argument.strip_prefix("/fsanitize=") {
            parsed.saw(Opt::MsvcSanitize, argument);
            match sanitizer {
                "address" | "kernel-address" => parsed.msvc_address_sanitizer = true,
                "fuzzer" => {}
                _ => {
                    return Err(invalid(
                        argument,
                        "expected one of address, kernel-address, fuzzer",
                    ));
                }
            }
        } else if argument == "/guard:cf" || argument == "/guard:cf-" {
            parsed.saw(Opt::MsvcControlFlowGuard, argument);
            parsed.msvc_control_flow_guard = argument == "/guard:cf";
        } else if argument == "/Zl" {
            parsed.saw(Opt::MsvcNoDefaultLib, argument);
            parsed.msvc_no_default_lib = true;
        } else if let Some(favor) = argument.strip_prefix("/favor:") {
            parsed.saw(Opt::MsvcFavor, argument);
            let favor = match favor {
                "blend" => MsvcFavor::Blend,
                "AMD64" => MsvcFavor::Amd64,
                "INTEL64" => MsvcFavor::Intel64,
                "ATOM" => MsvcFavor::Atom,
                _ => {
                    return Err(invalid(
                        argument,
                        "expected one of blend, AMD64, INTEL64, ATOM",
                    ));
                }
            };
            parsed.msvc_favor = Some(favor);
        } else if let Some(conversion) = argument.strip_prefix("/fpcvt:") {
            parsed.saw(Opt::MsvcFpcvt, argument);
            let intel = match conversion {
                "IA" => true,
                "BC" => false,
                _ => return Err(invalid(argument, "expected one of IA, BC")),
            };
            parsed.msvc_fpcvt = Some(intel);
        } else if argument == "/Za" {
            parsed.saw(Opt::MsvcStrictAnsi, argument);
            parsed.msvc_strict_ansi = true;
        } else if argument == "/Ze" {
            parsed.saw(Opt::MsvcExtensions, argument);
        } else if argument == "/Zc:__STDC__" {
            parsed.saw(Opt::MsvcStdcMacro, argument);
            parsed.msvc_stdc_macro = true;
        } else if argument == "/Zc:trigraphs" || argument == "/Zc:trigraphs-" {
            parsed.saw(Opt::MsvcTrigraphs, argument);
            parsed.trigraphs = Some(argument == "/Zc:trigraphs");
        } else if argument == "/u" {
            parsed.saw(Opt::MsvcUndefinePredefined, argument);
            parsed.msvc_undefine_predefined = true;
        } else if matches!(
            argument.as_str(),
            "/openmp" | "/openmp:llvm" | "/openmp:experimental" | "/openmp-"
        ) {
            parsed.saw(Opt::MsvcOpenMp, argument);
            parsed.openmp = Some(argument != "/openmp-");
            parsed.msvc_openmp_llvm =
                argument == "/openmp:llvm" || (parsed.msvc_openmp_llvm && argument != "/openmp-");
            parsed.msvc_openmp_experimental = argument == "/openmp:experimental";
        } else if argument == "/w" {
            parsed.saw(Opt::MsvcNoWarnings, argument);
            parsed.msvc_warning_level = parsed
                .msvc_warning_level
                .filter(|level| *level == 100)
                .or(Some(0));
            parsed.diagnostics.ignore_warnings = true;
            parsed.diagnostics.msvc_warning_level = Some(0);
        } else if let Some(value) = argument.strip_prefix("/W") {
            parsed.saw(Opt::MsvcWarningLevel, argument);
            let level = match next_value(arguments, &mut index, argument, value)? {
                level if level == "all" => 100,
                level => match parse_value::<u32>(level, argument, "numeric argument")? {
                    level @ 0..=4 => level,
                    _ => 1,
                },
            };
            parsed.diagnostics.ignore_warnings = level == 0;
            parsed.diagnostics.msvc_warning_level = Some(level);
            if parsed.msvc_warning_level != Some(100) {
                parsed.msvc_warning_level = Some(level);
            }
        } else if ["/TP", "/Tp", "/clr", "/ZW", "/await"]
            .iter()
            .any(|prefix| argument.starts_with(prefix))
        {
            return Err(invalid(argument, "a C++ option does not apply to C"));
        } else if argument == "-undef" {
            parsed.saw(Opt::UndefPredefines, argument);
            parsed.undef_predefines = true;
        } else if let Some(version) = argument.strip_prefix("-fgnuc-version=") {
            parsed.saw(Opt::GnucVersion, argument);
            parsed.gnuc_version = Some(parse_gnuc_version(version).ok_or_else(|| {
                invalid(
                    argument,
                    "expected <major>[.<minor>[.<patchlevel>]], minor and patchlevel below 100",
                )
            })?);
        } else if let Some((opt, version)) = argument
            .strip_prefix("-fms-compatibility-version=")
            .map(|version| {
                (
                    Opt::MsCompatibilityVersion,
                    parse_ms_compatibility_version(version),
                )
            })
            .or_else(|| {
                argument
                    .strip_prefix("-fmsc-version=")
                    .map(|version| (Opt::MscVersion, parse_msc_version(version)))
            })
        {
            let other = match opt {
                Opt::MscVersion => Opt::MsCompatibilityVersion,
                _ => Opt::MscVersion,
            };
            if parsed.has(other) {
                return Err(invalid(
                    argument,
                    "-fmsc-version= and -fms-compatibility-version= are mutually exclusive",
                ));
            }
            parsed.saw(opt, argument);
            parsed.msc_version = Some(version.ok_or_else(|| invalid(argument, "invalid version"))?);
        } else if let Some(value) = option_value(argument, "U") {
            parsed.saw(Opt::Undef, argument);
            parsed
                .preprocessor_inputs
                .macros
                .push(MacroOption::Undef(next_value(
                    arguments, &mut index, argument, value,
                )?));
        } else if let Some(value) = option_value(argument, "include") {
            parsed.saw(Opt::ForceInclude, argument);
            parsed
                .preprocessor_inputs
                .includes
                .push(PathBuf::from(next_value(
                    arguments, &mut index, argument, value,
                )?));
        } else if let Some(value) = option_value(argument, "imacros") {
            parsed.saw(Opt::Imacros, argument);
            parsed
                .preprocessor_inputs
                .imacros
                .push(PathBuf::from(next_value(
                    arguments, &mut index, argument, value,
                )?));
        } else if let Some(value) = option_value(argument, "std") {
            parsed.saw(Opt::Standard, argument);
            parsed.standard = Some(parse_value(
                next_value(arguments, &mut index, argument, value)?,
                argument,
                "language standard",
            )?);
        } else if matches!(argument.as_str(), "-ansi" | "--ansi") {
            parsed.saw(Opt::Ansi, argument);
            parsed.standard = Some(LanguageStandard::C89);
        } else if let Some(value) = option_value(argument, "I") {
            parsed.saw(Opt::Include, argument);
            parsed
                .include
                .push(next_value(arguments, &mut index, argument, value)?);
        } else if let Some(value) = option_value(argument, "iquote") {
            parsed.saw(Opt::Iquote, argument);
            parsed
                .iquote
                .push(next_value(arguments, &mut index, argument, value)?);
        } else if let Some(value) = option_value(argument, "isystem") {
            parsed.saw(Opt::Isystem, argument);
            parsed
                .isystem
                .push(next_value(arguments, &mut index, argument, value)?);
        } else if let Some(value) = option_value(argument, "idirafter") {
            parsed.saw(Opt::Idirafter, argument);
            parsed
                .idirafter
                .push(next_value(arguments, &mut index, argument, value)?);
        } else if let Some(value) = option_value(argument, "isysroot") {
            parsed.saw(Opt::Isysroot, argument);
            parsed.isysroot = Some(next_value(arguments, &mut index, argument, value)?);
        } else if let Some(value) = option_value(argument, "sysroot") {
            parsed.saw(Opt::Sysroot, argument);
            parsed.sysroot = Some(next_value(arguments, &mut index, argument, value)?);
        } else if matches!(argument.as_str(), "-nostdlibinc" | "--nostdlibinc") {
            parsed.saw(Opt::Nostdlibinc, argument);
            parsed.nostdlibinc = true;
        } else if argument == "-nostdinc" {
            parsed.saw(Opt::Nostdinc, argument);
            parsed.nostdinc = true;
        } else if let Some(value) = option_value(argument, "flavor") {
            parsed.saw(Opt::Flavor, argument);
            parsed.flavor = parse_value(
                next_value(arguments, &mut index, argument, value)?,
                argument,
                "compiler flavor",
            )?;
        } else if let Some(value) = option_value(argument, "compiler") {
            parsed.saw(Opt::Compiler, argument);
            parsed.compiler = Some(next_value(arguments, &mut index, argument, value)?);
        } else if let Some(value) = option_value(argument, "main-file-name") {
            parsed.saw(Opt::MainFileName, argument);
            parsed.preprocessor_inputs.main_file_name =
                Some(next_value(arguments, &mut index, argument, value)?);
        } else if let Some(value) = option_value(argument, "target") {
            parsed.saw(Opt::Target, argument);
            parsed.target = next_value(arguments, &mut index, argument, value)?;
        } else if let Some(value) = option_value(argument, "mpreferred-stack-boundary") {
            parsed.saw(Opt::PreferredStackBoundary, argument);
            parsed.preferred_stack_boundary = Some(parse_value(
                next_value(arguments, &mut index, argument, value)?,
                argument,
                "integer exponent",
            )?);
        } else if let Some(value) = option_value(argument, "mstack-alignment") {
            parsed.saw(Opt::StackAlignment, argument);
            parsed.stack_alignment = Some(parse_value(
                next_value(arguments, &mut index, argument, value)?,
                argument,
                "byte alignment",
            )?);
        } else if let Some(value) = option_value(argument, "long-double") {
            parsed.saw(Opt::LongDouble, argument);
            parsed.long_double = Some(parse_value(
                next_value(arguments, &mut index, argument, value)?,
                argument,
                "long double format",
            )?);
        } else if let Some(value) = option_value(argument, "masm") {
            parsed.saw(Opt::AsmDialect, argument);
            parsed.asm_dialect = Some(parse_value(
                next_value(arguments, &mut index, argument, value)?,
                argument,
                "asm dialect",
            )?);
        } else if let Some(value) = option_value(argument, "march") {
            parsed.saw(Opt::Arch, argument);
            parsed.isa.march = Some(parse_value(
                next_value(arguments, &mut index, argument, value)?,
                argument,
                "architecture",
            )?);
        } else if let Some(value) = option_value(argument, "mfpmath") {
            parsed.saw(Opt::FpMath, argument);
            parsed.isa.x86.fpmath = Some(parse_value(
                next_value(arguments, &mut index, argument, value)?,
                argument,
                "FP unit",
            )?);
        } else if let Some(value) = option_value(argument, "mfloat-abi") {
            parsed.saw(Opt::FloatAbi, argument);
            parsed.isa.soft_float = None;
            parsed.isa.float_abi = Some(parse_value(
                next_value(arguments, &mut index, argument, value)?,
                argument,
                "float ABI",
            )?);
        } else if let Some(value) = option_value(argument, "mfpu") {
            parsed.saw(Opt::Fpu, argument);
            parsed.isa.fpu = Some(parse_value(
                next_value(arguments, &mut index, argument, value)?,
                argument,
                "FPU",
            )?);
        } else if let Some(value) = option_value(argument, "mfp16-format") {
            parsed.saw(Opt::Fp16Format, argument);
            parsed.isa.fp16_format = Some(parse_value(
                next_value(arguments, &mut index, argument, value)?,
                argument,
                "fp16 format",
            )?);
        } else if let Some(value) = option_value(argument, "msve-vector-bits") {
            parsed.saw(Opt::SveVectorBits, argument);
            parsed.isa.sve_vector_bits = Some(parse_value(
                next_value(arguments, &mut index, argument, value)?,
                argument,
                "SVE vector length",
            )?);
        } else if let Some(value) = option_value(argument, "mbranch-protection") {
            parsed.saw(Opt::BranchProtection, argument);
            parsed.isa.branch_protection = Some(parse_value(
                next_value(arguments, &mut index, argument, value)?,
                argument,
                "branch protection",
            )?);
        } else if matches!(
            argument.as_str(),
            "-mgeneral-regs-only" | "--mgeneral-regs-only"
        ) {
            parsed.saw(Opt::GeneralRegsOnly, argument);
            let position = parsed.isa.x86.next_position();
            parsed.isa.general_regs_only.push(position);
        } else if let Some(thumb) = thumb_flag(argument) {
            parsed.saw(Opt::Thumb, argument);
            parsed.isa.thumb = Some(thumb);
        } else if let Some(strict) = strict_align_flag(argument) {
            parsed.saw(Opt::StrictAlign, argument);
            parsed.isa.strict_align = Some(strict);
        } else if let Some((feature, enabled)) = X86Feature::parse_flag(argument) {
            parsed.saw(Opt::IsaFeature, argument);
            parsed.isa.x86.set(feature, enabled);
        } else if let Some(flag) = ApxFlag::parse(argument) {
            parsed.saw(Opt::IsaFeature, argument);
            parsed.isa.x86.set_apx(flag);
        } else if parse_pedantic(argument, &mut parsed.diagnostics) {
            parsed.saw(Opt::Pedantic, argument);
        } else if let Some(name) = argument.strip_prefix("-W") {
            parsed.saw(Opt::Warning, argument);
            apply_warning_flag(name, &mut parsed.diagnostics);
        } else if let Some(level) = argument.strip_prefix("-O") {
            parsed.saw(Opt::Optimize, argument);
            parsed.optimization = Some(match level {
                "0" => Optimization::None,
                "" | "1" | "2" | "3" | "g" | "fast" => Optimization::Speed,
                "s" | "z" => Optimization::Size,
                _ => return Err(invalid(argument, "unknown optimization level")),
            });
            parsed.set_fast_optimization(level == "fast");
        } else if let Some(bytes) = x87_long_double_bytes_flag(argument) {
            parsed.saw(Opt::X87LongDoubleBytes, argument);
            parsed.x87_long_double_bytes = Some(bytes);
        } else if let Some(format) = long_double_flag(argument) {
            parsed.saw(Opt::LongDouble, argument);
            parsed.long_double = Some(format);
        } else {
            report_unsupported_flag(argument);
        }
        index += 1;
    }
    if let (true, Some(position)) = (parsed.flavor.is_gcc(), parsed.fast_optimization) {
        let entry = parsed.math.remove(position);
        parsed.math.insert(0, entry);
    }
    parsed.signed_overflow = signed_overflow(parsed.flavor, arguments);
    let optimization_macros = match parsed.optimization {
        None | Some(Optimization::None) => Vec::new(),
        Some(Optimization::Speed) => vec!["__OPTIMIZE__"],
        Some(Optimization::Size) => vec!["__OPTIMIZE__", "__OPTIMIZE_SIZE__"],
    };
    if !optimization_macros.is_empty() && !parsed.undef_predefines {
        let keep_no_inline = parsed.no_inline_requested();
        parsed.preprocessor_inputs.macros.splice(
            0..0,
            (!keep_no_inline)
                .then(|| MacroOption::Undef("__NO_INLINE__".into()))
                .into_iter()
                .chain(
                    optimization_macros
                        .into_iter()
                        .map(|name| MacroOption::Define(name.into())),
                ),
        );
    }
    if parsed.exceptions == Some(true) && !parsed.undef_predefines {
        parsed
            .preprocessor_inputs
            .macros
            .insert(0, MacroOption::Define("__EXCEPTIONS".into()));
    }
    if let Some(name) = parsed.exception_model_macro
        && !parsed.undef_predefines
    {
        parsed
            .preprocessor_inputs
            .macros
            .insert(0, MacroOption::Define(format!("{name}=1")));
    }
    parsed.openmp_date = parsed.openmp_date()?;
    if let Some(date) = parsed.openmp_date
        && !parsed.msvc_undefine_predefined
        && !parsed.undef_predefines
    {
        parsed
            .preprocessor_inputs
            .macros
            .insert(0, MacroOption::Define(format!("_OPENMP={date}")));
        if parsed.msvc_openmp_llvm {
            parsed
                .preprocessor_inputs
                .macros
                .insert(0, MacroOption::Define("_OPENMP_LLVM_RUNTIME".into()));
        }
    }
    if parsed.force_enable_int128 && !parsed.undef_predefines {
        parsed
            .preprocessor_inputs
            .macros
            .insert(0, MacroOption::Define("__SIZEOF_INT128__=16".into()));
    }
    let reentrant = match parsed.flavor {
        CompilerFlavor::Gcc => parsed.pthread || parsed.openmp_date.is_some(),
        _ => parsed.pthread && !parsed.undef_predefines,
    };
    if reentrant {
        parsed
            .preprocessor_inputs
            .macros
            .insert(0, MacroOption::Define("_REENTRANT".into()));
    }
    if parsed.flavor.is_gcc() {
        parsed.macro_prefix_map.reverse();
    } else {
        parsed
            .macro_prefix_map
            .sort_by(|left, right| right.0.cmp(&left.0));
    }
    Ok(parsed)
}

fn signed_overflow(flavor: CompilerFlavor, arguments: &[String]) -> Overflow {
    let wrap = match (
        last_flag(arguments, Opt::Wrapv),
        last_flag(arguments, Opt::StrictOverflow),
    ) {
        (Some(wrap), Some(strict)) if strict.0 > wrap.0 => Some((strict.0, !strict.1)),
        (None, Some(strict)) => Some((strict.0, !strict.1)),
        (wrap, _) => wrap,
    };
    let trap = last_flag(arguments, Opt::Trapv);
    match (
        wrap.filter(|(_, value)| *value),
        trap.filter(|(_, value)| *value),
    ) {
        (_, Some(_)) if flavor.is_clang() => Overflow::Trap,
        (Some(wrap), Some(trap)) if trap.0 > wrap.0 => Overflow::Trap,
        (Some(_), _) => Overflow::Wrap,
        (_, Some(_)) => Overflow::Trap,
        _ => Overflow::Undefined,
    }
}

fn codegen_options(raw: &ParsedCompilerArgs, target: &TargetInfo) -> CodegenOptions {
    let snapshot = target.profile.predefines(raw.flavor);
    let snapshot_has = |name| snapshot.is_some_and(|predefines| predefines.value(name).is_some());
    let default_protector = [
        ("__SSP_ALL__", StackProtector::All),
        ("__SSP_STRONG__", StackProtector::Strong),
        ("__SSP__", StackProtector::On),
    ]
    .into_iter()
    .find_map(|(name, level)| snapshot_has(name).then_some(level))
    .unwrap_or(StackProtector::Off);
    let pic_fixed = target.os == TargetOs::Darwin || target.environment == TargetEnvironment::Msvc;
    let cf_protection = raw.cf_protection.iter().fold(None, |bits, &level| {
        Some(match (raw.flavor, level) {
            (CompilerFlavor::Gcc, 0) => bits.unwrap_or(0) & 8,
            (CompilerFlavor::Gcc, level) => bits.unwrap_or(0) | level,
            (_, level) => level,
        })
    });
    CodegenOptions {
        pic: raw.pic.filter(|_| !pic_fixed),
        stack_protector: raw.stack_protector.map(|level| match level {
            StackProtector::On if raw.flavor.is_clang() => level.max(default_protector),
            level => level,
        }),
        stack_protector_guard: raw.stack_protector_guard,
        cf_protection,
        code_model: raw.code_model,
        red_zone: raw.red_zone,
        omit_frame_pointer: raw.omit_frame_pointer,
        indirect_branch_cs_prefix: raw.indirect_branch_cs_prefix.unwrap_or(false),
        retpoline: raw.retpoline.unwrap_or(false),
        function_return_thunk_extern: raw.function_return_thunk_extern.unwrap_or(false),
        three_dnow: raw.three_dnow.unwrap_or(0),
        delete_null_pointer_checks: raw.delete_null_pointer_checks.unwrap_or(true),
        trivial_auto_var_init: raw.trivial_auto_var_init.unwrap_or_default(),
        zero_init_padding_bits: raw.zero_init_padding_bits.unwrap_or_default(),
        optimization: raw.optimization.unwrap_or_default(),
        sanitizers: Default::default(),
    }
}

fn last_flag(arguments: &[String], opt: Opt) -> Option<(usize, bool)> {
    arguments
        .iter()
        .enumerate()
        .rev()
        .find_map(|(index, argument)| opt.parse_switch(argument).map(|value| (index, value)))
}

fn msvc_convention(argument: &str) -> Option<crate::ir::CallConv> {
    use crate::ir::CallConv;
    Some(match argument {
        "/Gd" => CallConv::C,
        "/Gr" => CallConv::X86Fastcall,
        "/Gz" => CallConv::X86Stdcall,
        "/Gv" => CallConv::X86Vectorcall,
        _ => return None,
    })
}

fn option_value<'a>(argument: &'a str, name: &str) -> Option<&'a str> {
    let short = format!("-{name}");
    let long = format!("--{name}");
    [short, long].iter().find_map(|spelling| {
        argument.strip_prefix(spelling).and_then(|rest| {
            (rest.is_empty()
                || matches!(
                    name,
                    "I" | "iquote"
                        | "isystem"
                        | "idirafter"
                        | "isysroot"
                        | "D"
                        | "U"
                        | "include"
                        | "imacros"
                ))
            .then_some(rest)
            .or_else(|| rest.strip_prefix('='))
        })
    })
}

fn next_value(
    arguments: &[String],
    index: &mut usize,
    argument: &str,
    attached: &str,
) -> Result<String, CompilerArgError> {
    if !attached.is_empty() {
        return Ok(attached.into());
    }
    *index += 1;
    arguments
        .get(*index)
        .filter(|value| !value.starts_with('-'))
        .cloned()
        .ok_or_else(|| invalid(argument, "missing value"))
}

fn parse_value<T>(value: String, argument: &str, description: &str) -> Result<T, CompilerArgError>
where
    T: FromStr,
    T::Err: std::fmt::Display,
{
    value
        .parse()
        .map_err(|error| invalid(argument, &format!("invalid {description}: {error}")))
}

fn thumb_flag(argument: &str) -> Option<bool> {
    match argument {
        "-mthumb" | "--mthumb" => Some(true),
        "-marm" | "--marm" => Some(false),
        _ => None,
    }
}

fn strict_align_flag(argument: &str) -> Option<bool> {
    match argument {
        "-mstrict-align" | "-mno-unaligned-access" => Some(true),
        "-mno-strict-align" | "-munaligned-access" => Some(false),
        _ => None,
    }
}

fn x87_long_double_bytes_flag(argument: &str) -> Option<u64> {
    match argument {
        "-m96bit-long-double" => Some(12),
        "-m128bit-long-double" => Some(16),
        _ => None,
    }
}

fn long_double_flag(argument: &str) -> Option<LongDoubleFormat> {
    match argument {
        "-mlong-double-64" | "--mlong-double-64" => Some(LongDoubleFormat::Binary64),
        "-mlong-double-80" | "--mlong-double-80" => Some(LongDoubleFormat::X87),
        "-mlong-double-128" | "--mlong-double-128" => Some(LongDoubleFormat::Binary128),
        _ => None,
    }
}

fn report_unsupported_flag(argument: &str) {
    static REPORTED: LazyLock<Mutex<HashSet<String>>> = LazyLock::new(Default::default);
    if let Ok(mut reported) = REPORTED.lock()
        && reported.insert(argument.to_string())
    {
        eprintln!("  ⚠ unsupported compiler flag `{argument}` ignored");
    }
}

pub(crate) fn parse_clang_integer(value: &str) -> Option<i32> {
    let (negative, digits) = match value.strip_prefix('-') {
        Some(rest) => (true, rest),
        None => (false, value),
    };
    let (radix, digits) = if let Some(rest) = digits
        .strip_prefix("0x")
        .or_else(|| digits.strip_prefix("0X"))
    {
        (16, rest)
    } else if let Some(rest) = digits
        .strip_prefix("0b")
        .or_else(|| digits.strip_prefix("0B"))
    {
        (2, rest)
    } else if let Some(rest) = digits.strip_prefix("0o") {
        (8, rest)
    } else if digits.len() > 1
        && let Some(rest) = digits.strip_prefix('0')
    {
        (8, rest)
    } else {
        (10, digits)
    };
    if digits.is_empty() || digits.starts_with(['+', '-']) {
        return None;
    }
    let magnitude = i64::from_str_radix(digits, radix).ok()?;
    i32::try_from(if negative { -magnitude } else { magnitude }).ok()
}

fn invalid(argument: &str, reason: &str) -> CompilerArgError {
    CompilerArgError::Invalid {
        argument: argument.into(),
        reason: reason.into(),
    }
}

fn msvc_x86_arch_level(argument: &str) -> Result<(MsvcArchLevel, Option<u32>), CompilerArgError> {
    Ok(match &argument["/arch:".len()..] {
        "IA32" => (MsvcArchLevel::Ia32, None),
        "SSE" => (MsvcArchLevel::Sse, None),
        "SSE2" => (MsvcArchLevel::Sse2, None),
        "SSE4.2" => (MsvcArchLevel::Sse42, None),
        "AVX" => (MsvcArchLevel::Avx, None),
        "AVX2" => (MsvcArchLevel::Avx2, None),
        "AVX512" => (MsvcArchLevel::Avx512, None),
        "AVX10.1" => (MsvcArchLevel::Avx512, Some(1)),
        "AVX10.2" => (MsvcArchLevel::Avx512, Some(2)),
        _ => {
            return Err(invalid(
                argument,
                "expected one of IA32, SSE, SSE2, SSE4.2, AVX, AVX2, AVX512, AVX10.1, AVX10.2",
            ));
        }
    })
}

fn resolve_msvc_apx(family: TargetFamily, features: &[String]) -> Result<bool, CompilerArgError> {
    for argument in features {
        if argument != "/feature:APX" {
            return Err(invalid(argument, "expected APX"));
        }
        if family != TargetFamily::X86_64 {
            return Err(invalid(argument, "only supported on x64"));
        }
    }
    Ok(!features.is_empty())
}

fn resolve_msvc_arm64_arch(
    arches: &[String],
    features: &[String],
) -> Result<Option<MsvcArm64Arch>, CompilerArgError> {
    if arches.is_empty() && features.is_empty() {
        return Ok(None);
    }
    let mut version = (8, 0);
    let mut extensions = Vec::new();
    for argument in arches {
        let mut names = argument["/arch:".len()..].split('+');
        version = names.next().and_then(msvc_arm64_version).ok_or_else(|| {
            invalid(
                argument,
                "expected one of armv8.0 through armv8.9, armv9.0 through armv9.4",
            )
        })?;
        extensions = names
            .map(|name| msvc_arm64_feature(argument, name))
            .collect::<Result<_, _>>()?;
    }
    for argument in features {
        for name in argument["/feature:".len()..].split('+') {
            extensions.push(msvc_arm64_feature(argument, name)?);
        }
    }
    let (major, minor) = version;
    let level = if major == 9 { 5 + minor } else { minor };
    let mut arch = MsvcArm64Arch {
        major,
        minor,
        lse: level >= 1,
        rcpc: u8::from(level >= 3) + u8::from(level >= 4),
    };
    for name in extensions {
        match name {
            "lse" => arch.lse = true,
            "rcpc" => arch.rcpc = arch.rcpc.max(1),
            _ => arch.rcpc = 2,
        }
    }
    Ok(Some(arch))
}

fn msvc_arm64_version(name: &str) -> Option<(u8, u8)> {
    let (major, minor) = name.strip_prefix("armv")?.split_once('.')?;
    let last = match major {
        "8" => b'9',
        "9" => b'4',
        _ => return None,
    };
    match minor.as_bytes() {
        &[digit @ b'0'..=b'9'] if digit <= last => Some((major.parse().ok()?, digit - b'0')),
        _ => None,
    }
}

fn msvc_arm64_feature<'a>(argument: &str, name: &'a str) -> Result<&'a str, CompilerArgError> {
    match name {
        "lse" | "rcpc" | "rcpc2" => Ok(name),
        _ => Err(invalid(argument, "expected one of lse, rcpc, rcpc2")),
    }
}

fn msvc_arm64_march(arch: MsvcArm64Arch) -> ArmMarch {
    let features = [
        (arch.lse, ArmFeature::Lse),
        (arch.rcpc > 0, ArmFeature::Rcpc),
    ];
    ArmMarch::with_features(
        arch.major,
        arch.minor,
        &features
            .into_iter()
            .filter_map(|(enabled, feature)| enabled.then_some(feature))
            .collect::<Vec<_>>(),
    )
}

fn resolve_msvc_arch(
    family: TargetFamily,
    options: &[String],
) -> Result<Option<MsvcArch>, CompilerArgError> {
    let mut resolved: Option<MsvcArch> = None;
    let mut avx10: Option<&str> = None;
    for argument in options {
        let (level, version) = &msvc_x86_arch_level(argument)?;
        match family {
            TargetFamily::X86_64 if *level < MsvcArchLevel::Sse2 => {
                return Err(invalid(argument, "only supported on x86"));
            }
            TargetFamily::X86 if *level == MsvcArchLevel::Sse42 => {
                return Err(invalid(argument, "only supported on x64"));
            }
            TargetFamily::X86 | TargetFamily::X86_64 => {}
            _ => return Err(invalid(argument, "only supported on x86, x64 and arm64")),
        }
        if family == TargetFamily::X86 && *level <= MsvcArchLevel::Sse2 {
            if let Some(previous) = avx10 {
                return Err(invalid(argument, &format!("unsupported after {previous}")));
            }
            resolved = Some(MsvcArch {
                level: *level,
                avx10: None,
            });
            continue;
        }
        if version.is_some() {
            avx10 = Some(argument);
        }
        resolved = Some(MsvcArch {
            level: resolved.map_or(*level, |resolved| resolved.level.max(*level)),
            avx10: version.or(resolved.and_then(|resolved| resolved.avx10)),
        });
    }
    Ok(resolved)
}

fn msvc_runtime_library(argument: &str) -> Option<Option<MsvcRuntimeLibrary>> {
    Some(Some(match argument {
        "/MT" => MsvcRuntimeLibrary::Static,
        "/MTd" => MsvcRuntimeLibrary::StaticDebug,
        "/MD" => MsvcRuntimeLibrary::Dynamic,
        "/MDd" => MsvcRuntimeLibrary::DynamicDebug,
        "/LD" | "/LDd" => return Some(None),
        _ => return None,
    }))
}

fn check_msvc_conflicts(occurrences: &[(Opt, String)]) -> Result<(), CompilerArgError> {
    let mut optimization: Option<String> = None;
    let mut runtime_checks: Option<&str> = None;
    let mut edit_and_continue: Option<&str> = None;
    let mut address_sanitizer: Option<&str> = None;
    let mut control_flow_guard: Option<&str> = None;
    let mut rtti: Option<&str> = None;
    let mut kernel: Option<&str> = None;
    let mut fpcvt: Option<&str> = None;
    let mut extensions: Option<&str> = None;
    let mut standard: Option<&str> = None;
    let conflict = |argument: &str, previous: &str| {
        invalid(argument, &format!("incompatible with {previous}"))
    };
    for (opt, argument) in occurrences {
        let argument = argument.as_str();
        match (opt, argument) {
            (Opt::CodegenOnly("/O"), _) => {
                let mut letters = argument["/O".len()..].chars().peekable();
                while let Some(letter) = letters.next() {
                    match letter {
                        'b' => drop(letters.next_if(char::is_ascii_digit)),
                        'g' if letters.next_if_eq(&'-').is_some() => {}
                        '1' | '2' | 'x' | 'g' => {
                            if let Some(checks) = runtime_checks {
                                return Err(conflict(argument, checks));
                            }
                            optimization = Some(format!("/O{letter}"));
                        }
                        'd' => optimization = None,
                        _ => {}
                    }
                }
            }
            (Opt::MsvcRuntimeChecks, _) => {
                if let Some(optimization) = &optimization {
                    return Err(conflict(argument, optimization));
                }
                runtime_checks = Some(argument);
            }
            (Opt::CodegenOnly("/ZI"), _) => {
                if let Some(previous) = address_sanitizer.or(control_flow_guard) {
                    return Err(conflict(argument, previous));
                }
                edit_and_continue = Some(argument);
            }
            (Opt::CodegenOnly("/Zi" | "/Z7"), _) => edit_and_continue = None,
            (Opt::MsvcSanitize, "/fsanitize=address" | "/fsanitize=kernel-address") => {
                if let Some(previous) =
                    edit_and_continue.or(address_sanitizer.filter(|previous| *previous != argument))
                {
                    return Err(conflict(argument, previous));
                }
                address_sanitizer = Some(argument);
            }
            (Opt::MsvcControlFlowGuard, "/guard:cf") => {
                if let Some(previous) = edit_and_continue {
                    return Err(conflict(argument, previous));
                }
                control_flow_guard = Some(argument);
            }
            (Opt::MsvcControlFlowGuard, _) => control_flow_guard = None,
            (Opt::CodegenOnly("/GR"), "/GR") => {
                if let Some(previous) = kernel {
                    return Err(conflict(argument, previous));
                }
                rtti = Some(argument);
            }
            (Opt::CodegenOnly("/GR"), _) => rtti = None,
            (Opt::MsvcKernel, _) => {
                if let Some(previous) = rtti {
                    return Err(conflict(argument, previous));
                }
                kernel = Some(argument);
            }
            (Opt::MsvcFpcvt, _) => {
                if let Some(previous) = fpcvt.filter(|previous| *previous != argument) {
                    return Err(conflict(argument, previous));
                }
                fpcvt = Some(argument);
            }
            (Opt::MsvcStrictAnsi, _) => {
                if let Some(previous) = extensions.filter(|previous| *previous != argument) {
                    return Err(conflict(argument, previous));
                }
                if let Some(previous) = standard {
                    return Err(conflict(argument, previous));
                }
                extensions = Some(argument);
            }
            (Opt::MsvcExtensions, _) => {
                if let Some(previous) = extensions.filter(|previous| *previous != argument) {
                    return Err(conflict(argument, previous));
                }
                extensions = Some(argument);
            }
            (Opt::MsvcStandard, _) => {
                if let Some(previous) = extensions.filter(|previous| *previous == "/Za") {
                    return Err(conflict(argument, previous));
                }
                standard = Some(argument);
            }
            _ => {}
        }
    }
    Ok(())
}

fn check_msvc_target_options(
    raw: &ParsedCompilerArgs,
    family: TargetFamily,
    arch: Option<MsvcArch>,
) -> Result<(), CompilerArgError> {
    for (opt, argument) in &raw.occurrences {
        match (opt, family, argument.as_str()) {
            (Opt::MsvcFavor, TargetFamily::X86, "/favor:AMD64" | "/favor:INTEL64") => {
                return Err(invalid(argument, "only supported on x64"));
            }
            (Opt::MsvcFavor | Opt::MsvcFpcvt, _, _) if !family.is_x86() => {
                return Err(invalid(argument, "only supported on x86 and x64"));
            }
            _ => {}
        }
    }
    let Some(arch) = arch.filter(|_| raw.msvc_kernel) else {
        return Ok(());
    };
    let kernel_limit = match family {
        TargetFamily::X86 => MsvcArchLevel::Ia32,
        _ => MsvcArchLevel::Sse42,
    };
    if arch.level > kernel_limit
        && let Some(argument) = raw.msvc_arch.iter().rev().find(|argument| {
            msvc_x86_arch_level(argument).is_ok_and(|(level, _)| level > kernel_limit)
        })
    {
        return Err(invalid(argument, "incompatible with /kernel"));
    }
    Ok(())
}

fn request_msvc_arch(arch: MsvcArch, request: &mut X86IsaRequest) {
    use X86Feature::*;
    let features: &[X86Feature] = match arch.level {
        MsvcArchLevel::Ia32 => return request.set(Sse, false),
        MsvcArchLevel::Sse => return request.set(Sse2, false),
        MsvcArchLevel::Sse2 => &[],
        MsvcArchLevel::Sse42 => &[Sse42],
        MsvcArchLevel::Avx => &[Avx],
        MsvcArchLevel::Avx2 => &[Avx2],
        MsvcArchLevel::Avx512 => &[Avx512f, Avx512cd, Avx512bw, Avx512dq, Avx512vl],
    };
    for &feature in features {
        request.set(feature, true);
    }
    match arch.avx10 {
        Some(1) => request.set(Avx101, true),
        Some(_) => request.set(Avx102, true),
        None => {}
    }
}

fn validate_rules<'a>(target: &'a TargetInfo) -> Rule<'a, ParsedCompilerArgs> {
    Rules::pipeline([
        common_rules(),
        strict_flex_arrays_rule(),
        long_double_target_rule(target),
        isa_target_rule(target),
        flavor_rules(target),
    ])
}

fn isa_target_rule<'a>(target: &'a TargetInfo) -> Rule<'a, ParsedCompilerArgs> {
    Rule::validate("target ISA options", move |args: &ParsedCompilerArgs| {
        TargetIsa::resolve(target.family, target.environment, &args.isa, args.flavor)
            .map(drop)
            .map_err(|reason| format!("{reason} for {}", target.triple))
    })
}

fn long_double_target_rule<'a>(target: &'a TargetInfo) -> Rule<'a, ParsedCompilerArgs> {
    Rule::validate(
        "target long double options",
        move |args: &ParsedCompilerArgs| {
            if (args.long_double.is_some() || args.x87_long_double_bytes.is_some())
                && matches!(target.family, TargetFamily::AArch64 | TargetFamily::Arm32)
            {
                Err(format!(
                    "long double format options are unsupported for {}",
                    target.triple
                ))
            } else {
                Ok(())
            }
        },
    )
}

fn common_rules<'a>() -> Rule<'a, ParsedCompilerArgs> {
    Rule::validate("stack alignment options", |args: &ParsedCompilerArgs| {
        if args.preferred_stack_boundary.is_some() && args.stack_alignment.is_some() {
            Err("preferred stack boundary and stack alignment are mutually exclusive".into())
        } else {
            Ok(())
        }
    })
}

fn strict_flex_arrays_rule<'a>() -> Rule<'a, ParsedCompilerArgs> {
    Rule::validate(
        "strict flex arrays level",
        |args: &ParsedCompilerArgs| match args.strict_flex_arrays {
            Some(level) if level > 3 => Err(format!("expected a level in 0..=3, found {level}")),
            _ => Ok(()),
        },
    )
}

fn flavor_rules<'a>(target: &'a TargetInfo) -> Rule<'a, ParsedCompilerArgs> {
    Rules::branch(
        |args: &ParsedCompilerArgs| args.flavor,
        [
            (CompilerFlavor::Gcc, gcc_rules(target)),
            (CompilerFlavor::Clang, clang_rules()),
            (CompilerFlavor::Msvc, Rules::pipeline([])),
        ],
    )
}

fn gcc_rules<'a>(target: &'a TargetInfo) -> Rule<'a, ParsedCompilerArgs> {
    Rules::pipeline([
        Rule::validate("GCC asm dialect", move |args: &ParsedCompilerArgs| {
            if args.asm_dialect.is_some() && !target.family.is_x86() {
                Err(format!("asm dialect is unsupported for {}", target.triple))
            } else {
                Ok(())
            }
        }),
        Rule::validate("GCC MS bit-fields", move |args: &ParsedCompilerArgs| {
            if args.ms_bitfields.is_some() && !target.family.is_x86() {
                Err(format!(
                    "MS bit-fields are unsupported for {}",
                    target.triple
                ))
            } else {
                Ok(())
            }
        }),
        Rule::validate("GCC double alignment", move |args: &ParsedCompilerArgs| {
            if args.align_double.is_some() && !target.family.is_x86() {
                Err(format!(
                    "double alignment is unsupported for {}",
                    target.triple
                ))
            } else {
                Ok(())
            }
        }),
        Rule::validate(
            "GCC contraction style",
            |args: &ParsedCompilerArgs| match args.fp_contract {
                Some((FpContract::FastHonorPragmas, _)) => {
                    Err("unknown floating point contraction style 'fast-honor-pragmas'".to_owned())
                }
                _ => Ok(()),
            },
        ),
        Rule::validate(
            "GCC structure packing",
            |args: &ParsedCompilerArgs| match args.pack_struct_alignment {
                Some(alignment) if !matches!(alignment, 1 | 2 | 4 | 8 | 16) => Err(format!(
                    "structure alignment must be a small power of two, not {alignment}"
                )),
                _ => Ok(()),
            },
        ),
        Rule::validate(
            "GCC register parameters",
            |args: &ParsedCompilerArgs| match args.regparm {
                Some(count) if count > 3 => {
                    Err(format!("expected a count in 0..=3, found {count}"))
                }
                _ => Ok(()),
            },
        ),
        Rule::validate("GCC MS modes", |args: &ParsedCompilerArgs| {
            if args.has(Opt::MsCompatibility) {
                Err(format!(
                    "`{}` is not emulated for GCC",
                    Opt::MsCompatibility
                ))
            } else {
                Ok(())
            }
        }),
        Rules::when(
            |args: &ParsedCompilerArgs| args.preferred_stack_boundary.is_some(),
            Rule::validate(
                "GCC preferred stack boundary",
                move |args: &ParsedCompilerArgs| {
                    let value = args.preferred_stack_boundary.unwrap_or_default();
                    if !target.family.is_x86() {
                        return Err(format!(
                            "preferred stack boundary is unsupported for {}",
                            target.triple
                        ));
                    }
                    let minimum = if target.family == TargetFamily::X86_64 {
                        4
                    } else {
                        2
                    };
                    if (minimum..=12).contains(&value) {
                        Ok(())
                    } else {
                        Err(format!(
                            "expected an exponent in {minimum}..=12 for target {}",
                            target.triple
                        ))
                    }
                },
            ),
        ),
    ])
}

fn clang_rules<'a>() -> Rule<'a, ParsedCompilerArgs> {
    Rules::pipeline([
        Rules::when(
            |args: &ParsedCompilerArgs| args.stack_alignment.is_some(),
            Rule::validate("Clang stack alignment", |args: &ParsedCompilerArgs| {
                let value = args.stack_alignment.unwrap_or_default();
                if value.is_power_of_two() {
                    Ok(())
                } else {
                    Err(format!("expected a power of two, found {value}"))
                }
            }),
        ),
        Rule::validate(
            "Clang structure packing",
            |args: &ParsedCompilerArgs| match args.pack_struct_alignment {
                Some(alignment) if alignment != 0 && !alignment.is_power_of_two() => Err(format!(
                    "a structure packing of {alignment}, which is not a power of two, is not emulated"
                )),
                _ => Ok(()),
            },
        ),
        Rule::validate(
            "Clang control-flow protection",
            |args: &ParsedCompilerArgs| {
                if args.cf_protection.contains(&8) {
                    Err("`check` is a gcc-only level".into())
                } else {
                    Ok(())
                }
            },
        ),
    ])
}
