use crate::function_identity::{CallBinding, FunctionIdentity};
use ordered_float::OrderedFloat;
use std::collections::{BTreeMap, BTreeSet};

pub fn temp_index(name: &str) -> Option<u32> {
    name.strip_prefix("__v")?.parse().ok()
}

pub fn is_temp_name(name: &str) -> bool {
    temp_index(name).is_some()
}

#[derive(Debug, Clone, Default, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct Program {
    pub items: Vec<Item>,
    pub macro_outcomes: Vec<MacroOutcome>,
    pub runtime: Runtime,
    pub no_unwind: bool,
    pub no_builtins: bool,
    pub stack_protector: Option<slate_parser::compiler_options::StackProtector>,
    pub stack_protector_guard: bool,
    pub sanitize: Option<slate_parser::sanitizers::Instrumentation>,
    pub reg_struct_return: bool,
    pub regparm: u8,
    pub linux: bool,
    pub shadowed: BTreeMap<Ident, Ident>,
}

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Runtime {
    #[default]
    Std,
    Core,
}

impl Runtime {
    pub fn for_module(module: &slate_ir::Module) -> Self {
        if module.hosted && !module.nostdinc {
            Self::Std
        } else {
            Self::Core
        }
    }

    pub fn has_std(self) -> bool {
        self == Self::Std
    }
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct MacroOutcome {
    pub name: String,
    pub inline: Option<&'static str>,
}

impl Program {
    pub fn cargo_features(&self, out: &mut BTreeSet<String>) {
        for item in &self.items {
            item.cargo_features(out);
        }
    }
}

impl Item {
    fn cargo_features(&self, out: &mut BTreeSet<String>) {
        match self {
            Item::Cfg { cfg, item } => {
                cfg.feature_names(out);
                item.cargo_features(out);
            }
            Item::InlineMod { items, .. } => {
                for item in items {
                    item.cargo_features(out);
                }
            }
            _ => {}
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Item {
    Fn(FnDef),
    Comment(Comment),
    CrateAttrs(Vec<CrateAttr>),
    Mod {
        name: Ident,
        path: Option<String>,
    },
    InlineMod {
        vis: Visibility,
        name: Ident,
        items: Vec<Item>,
    },
    Use {
        vis: Visibility,
        path: Path,
        alias: Option<Ident>,
    },
    Static {
        comments: Vec<Comment>,
        attrs: Vec<Attr>,
        vis: Visibility,
        mutable: bool,
        name: String,
        ty: Type,
        init: Expr,
    },
    Const {
        attrs: Vec<Attr>,
        name: String,
        ty: Type,
        init: Expr,
    },
    ExternBlock {
        abi: String,
        decls: Vec<ExternDecl>,
    },
    TypeAlias {
        name: String,
        ty: Type,
    },
    Enum(EnumDef),
    Record(RecordDef),
    Struct(StructDef),
    Impl(ImplBlock),
    Macro {
        name: String,
        args: Vec<Expr>,
    },
    MacroUseMod {
        name: Ident,
    },
    MacroRules {
        comments: Vec<Comment>,
        name: String,
        params: Vec<MacroParam>,
        body: Vec<Stmt>,
        value: bool,
        returns: bool,
        constant: Option<Type>,
    },
    Cfg {
        cfg: Cfg,
        item: Box<Item>,
    },
    SupportModule(SupportModule),
    GlobalAsm(InlineAsm),
    Comdat {
        symbol: String,
        asm: InlineAsm,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum MacroParamShape {
    Expr,
    Ident,
    Type,
    Repeat,
    Tokens,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct MacroParam {
    pub name: String,
    pub shape: MacroParamShape,
}

const MACRO_TEMPLATE_MARK: &str = "__slate_template_";

pub fn macro_template_name(base: &str, key: &str) -> String {
    let digest = key.bytes().fold(0xcbf29ce484222325u64, |hash, byte| {
        (hash ^ u64::from(byte)).wrapping_mul(0x100000001b3)
    });
    format!("{base}{MACRO_TEMPLATE_MARK}{digest:016x}")
}

pub fn macro_template_base(name: &str) -> Option<&str> {
    name.split_once(MACRO_TEMPLATE_MARK).map(|(base, _)| base)
}

pub fn is_valid_macro_template_base(name: &str) -> bool {
    crate::backend::engine::is_valid_macro_name(name)
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct SupportModule {
    pub name: Ident,
    pub source: String,
    pub exports: Vec<Path>,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct Comment {
    pub lines: Vec<String>,
    pub attach: CommentAttach,
    pub doc: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum CommentAttach {
    Leading,
    Trailing,
    Detached,
    Prologue,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Cfg {
    Flag(String),
    Opt { key: String, value: String },
    Not(Box<Cfg>),
    Any(Vec<Cfg>),
    All(Vec<Cfg>),
}

impl Cfg {
    pub fn render(&self) -> String {
        crate::backend::codegen::cfg_to_string(self)
    }

    pub fn feature_names(&self, out: &mut BTreeSet<String>) {
        match self {
            Cfg::Opt { key, value } if key == "feature" => {
                out.insert(value.clone());
            }
            Cfg::Opt { .. } | Cfg::Flag(_) => {}
            Cfg::Not(inner) => inner.feature_names(out),
            Cfg::Any(items) | Cfg::All(items) => {
                for item in items {
                    item.feature_names(out);
                }
            }
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct StructDef {
    pub attrs: Vec<Attr>,
    pub vis: Visibility,
    pub field_vis: Visibility,
    pub generics: Vec<GenericParam>,
    pub name: String,
    pub fields: StructFields,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum StructFields {
    Tuple(Vec<Type>),
    Named(Vec<StructField>),
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct StructField {
    pub attrs: Vec<Attr>,
    pub name: String,
    pub ty: Type,
}

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Visibility {
    #[default]
    Private,
    Pub,
}

impl Visibility {
    pub fn keyword(self) -> Option<&'static str> {
        match self {
            Visibility::Private => None,
            Visibility::Pub => Some("pub"),
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum CrateAttr {
    Allow(Vec<Lint>),
    Deny(Vec<Lint>),
    Feature(Feature),
    NoMain,
    NoStd,
    NoBuiltins,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Lint {
    DeadCode,
    Unused,
    NonCamelCaseTypes,
    NonSnakeCase,
    NonUpperCaseGlobals,
    ArithmeticOverflow,
    UnconditionalPanic,
    SuspiciousRuntimeSymbolDefinitions,
    DerefNullptr,
    NamedAsmLabels,
    UnpredictableFunctionPointerComparisons,
    UnusedComparisons,
    RustdocAll,
    LongRunningConstEval,
}

impl Lint {
    pub fn spelling(&self) -> &'static str {
        match self {
            Lint::DeadCode => "dead_code",
            Lint::Unused => "unused",
            Lint::NonCamelCaseTypes => "non_camel_case_types",
            Lint::NonSnakeCase => "non_snake_case",
            Lint::NonUpperCaseGlobals => "non_upper_case_globals",
            Lint::ArithmeticOverflow => "arithmetic_overflow",
            Lint::UnconditionalPanic => "unconditional_panic",
            Lint::SuspiciousRuntimeSymbolDefinitions => "suspicious_runtime_symbol_definitions",
            Lint::DerefNullptr => "deref_nullptr",
            Lint::NamedAsmLabels => "named_asm_labels",
            Lint::UnpredictableFunctionPointerComparisons => {
                "unpredictable_function_pointer_comparisons"
            }
            Lint::UnusedComparisons => "unused_comparisons",
            Lint::RustdocAll => "rustdoc::all",
            Lint::LongRunningConstEval => "long_running_const_eval",
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Feature {
    Aarch64UnstableTargetFeature,
    AbiVectorcall,
    AbiX86Interrupt,
    AtomicVolatile,
    ArmTargetFeature,
    AsmGotoWithOutputs,
    AsmUnwind,
    Avx10TargetFeature,
    Breakpoint,
    ClflushoptTargetFeature,
    CVariadic,
    F16,
    F128,
    Faminmax,
    StdarchX86Avx512Bf16,
    StdarchX86Avx512F16,
    StdarchX86Avx512VlU32ToF32Conversions,
    StdarchX86Avx512vp2intersect,
    StdarchX86Rtm,
    Fma4TargetFeature,
    Linkage,
    LinkLlvmIntrinsics,
    Movdir64bTargetFeature,
    MovdiriTargetFeature,
    MovrsTargetFeature,
    PortableSimd,
    RtmTargetFeature,
    SimdFfi,
    SimdX86Clflushopt,
    StdarchAarch32Crc32,
    StdarchAarch64Rand,
    StdarchAarch64Sve,
    StdarchArmDsp,
    StdarchArmHints,
    StdarchArmSat,
    StdarchArmNeonIntrinsics,
    StdarchNeonF16,
    StdarchNeonFcma,
    StdarchNeonFeatLrcpc3,
    StdarchNeonFeatLut,
    StdarchNeonFp8,
    StdarchNeonFtts,
    StdarchNeonI8mm,
    StdarchNeonSm4,
    ThreadLocal,
    UsedWithArg,
    X86AmxIntrinsics,
    XopTargetFeature,
}

impl Feature {
    pub fn spelling(self) -> &'static str {
        match self {
            Feature::Aarch64UnstableTargetFeature => "aarch64_unstable_target_feature",
            Feature::AbiVectorcall => "abi_vectorcall",
            Feature::AbiX86Interrupt => "abi_x86_interrupt",
            Feature::AtomicVolatile => "atomic_volatile",
            Feature::ArmTargetFeature => "arm_target_feature",
            Feature::AsmGotoWithOutputs => "asm_goto_with_outputs",
            Feature::AsmUnwind => "asm_unwind",
            Feature::Avx10TargetFeature => "avx10_target_feature",
            Feature::Breakpoint => "breakpoint",
            Feature::ClflushoptTargetFeature => "clflushopt_target_feature",
            Feature::CVariadic => "c_variadic",
            Feature::F16 => "f16",
            Feature::F128 => "f128",
            Feature::Faminmax => "faminmax",
            Feature::StdarchX86Avx512Bf16 => "stdarch_x86_avx512_bf16",
            Feature::StdarchX86Avx512F16 => "stdarch_x86_avx512_f16",
            Feature::StdarchX86Avx512VlU32ToF32Conversions => {
                "stdarch_x86_avx512_vl_u32_to_f32_conversions"
            }
            Feature::StdarchX86Avx512vp2intersect => "stdarch_x86_avx512vp2intersect",
            Feature::StdarchX86Rtm => "stdarch_x86_rtm",
            Feature::Fma4TargetFeature => "fma4_target_feature",
            Feature::Linkage => "linkage",
            Feature::LinkLlvmIntrinsics => "link_llvm_intrinsics",
            Feature::Movdir64bTargetFeature => "movdir64b_target_feature",
            Feature::MovdiriTargetFeature => "movdiri_target_feature",
            Feature::MovrsTargetFeature => "movrs_target_feature",
            Feature::PortableSimd => "portable_simd",
            Feature::RtmTargetFeature => "rtm_target_feature",
            Feature::SimdFfi => "simd_ffi",
            Feature::SimdX86Clflushopt => "simd_x86_clflushopt",
            Feature::StdarchAarch32Crc32 => "stdarch_aarch32_crc32",
            Feature::StdarchAarch64Rand => "stdarch_aarch64_rand",
            Feature::StdarchAarch64Sve => "stdarch_aarch64_sve",
            Feature::StdarchArmDsp => "stdarch_arm_dsp",
            Feature::StdarchArmHints => "stdarch_arm_hints",
            Feature::StdarchArmSat => "stdarch_arm_sat",
            Feature::StdarchArmNeonIntrinsics => "stdarch_arm_neon_intrinsics",
            Feature::StdarchNeonF16 => "stdarch_neon_f16",
            Feature::StdarchNeonFcma => "stdarch_neon_fcma",
            Feature::StdarchNeonFeatLrcpc3 => "stdarch_neon_feat_lrcpc3",
            Feature::StdarchNeonFeatLut => "stdarch_neon_feat_lut",
            Feature::StdarchNeonFp8 => "stdarch_neon_fp8",
            Feature::StdarchNeonFtts => "stdarch_neon_ftts",
            Feature::StdarchNeonI8mm => "stdarch_neon_i8mm",
            Feature::StdarchNeonSm4 => "stdarch_neon_sm4",
            Feature::ThreadLocal => "thread_local",
            Feature::UsedWithArg => "used_with_arg",
            Feature::X86AmxIntrinsics => "x86_amx_intrinsics",
            Feature::XopTargetFeature => "xop_target_feature",
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Attr {
    Call { path: Path, args: Vec<AttrArg> },
    Allow(Vec<Lint>),
    Repr(Vec<Repr>),
    Derive(Vec<Derive>),
    NoMangle,
    Naked,
    ExportName(String),
    LinkName(String),
    ThreadLocal,
    WeakLinkage,
    ExternWeakLinkage,
    LinkSection(String),
    CfgAttr(Cfg, Box<Attr>),
    Used(UsedKind),
    Deprecated(Option<String>),
    TargetFeature(String),
    Cold,
    MustUse,
    Inline(InlineHint),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum InlineHint {
    Always,
    Never,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum AttrArg {
    Type(Type),
    UInt(u64),
    Bool(bool),
    Named(String, Box<AttrArg>),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum UsedKind {
    Compiler,
    Linker,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Abi {
    C,
    CUnwind,
    Win64Unwind,
    SysV64Unwind,
    StdcallUnwind,
    FastcallUnwind,
    ThiscallUnwind,
    VectorcallUnwind,
    AapcsUnwind,
    X86Interrupt,
    Rust,
}

impl Abi {
    pub fn spelling(self) -> &'static str {
        match self {
            Abi::C => "C",
            Abi::CUnwind => "C-unwind",
            Abi::Win64Unwind => "win64-unwind",
            Abi::SysV64Unwind => "sysv64-unwind",
            Abi::StdcallUnwind => "stdcall-unwind",
            Abi::FastcallUnwind => "fastcall-unwind",
            Abi::ThiscallUnwind => "thiscall-unwind",
            Abi::VectorcallUnwind => "vectorcall-unwind",
            Abi::AapcsUnwind => "aapcs-unwind",
            Abi::X86Interrupt => "x86-interrupt",
            Abi::Rust => "Rust",
        }
    }

    pub fn foreign_block(self) -> &'static str {
        match self {
            Abi::C | Abi::CUnwind | Abi::Rust => "C",
            Abi::Win64Unwind => "win64",
            Abi::SysV64Unwind => "sysv64",
            Abi::StdcallUnwind => "stdcall",
            Abi::FastcallUnwind => "fastcall",
            Abi::ThiscallUnwind => "thiscall",
            Abi::VectorcallUnwind => "vectorcall",
            Abi::AapcsUnwind => "aapcs",
            Abi::X86Interrupt => "x86-interrupt",
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Repr {
    C,
    Transparent,
    Align(u32),
    Packed(u32),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Derive {
    Clone,
    Copy,
    PartialEq,
    PartialOrd,
    Eq,
    Debug,
    Hash,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct GenericParam {
    pub name: String,
    pub bounds: Vec<TraitBound>,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct TraitBound {
    pub trait_: StdTrait,
    pub assoc: Vec<(String, Type)>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum StdTrait {
    Add,
    Sub,
    Mul,
    Div,
    AddAssign,
    SubAssign,
    MulAssign,
    DivAssign,
    RemAssign,
    BitAnd,
    BitOr,
    BitXor,
    Shl,
    Shr,
    BitAndAssign,
    BitOrAssign,
    BitXorAssign,
    ShlAssign,
    ShrAssign,
    Rem,
    PartialEq,
    PartialOrd,
    Not,
    Neg,
    Deref,
    DerefMut,
}

impl StdTrait {
    pub fn path(self) -> &'static str {
        match self {
            StdTrait::Add => "core::ops::Add",
            StdTrait::Sub => "core::ops::Sub",
            StdTrait::Mul => "core::ops::Mul",
            StdTrait::Div => "core::ops::Div",
            StdTrait::AddAssign => "core::ops::AddAssign",
            StdTrait::SubAssign => "core::ops::SubAssign",
            StdTrait::MulAssign => "core::ops::MulAssign",
            StdTrait::DivAssign => "core::ops::DivAssign",
            StdTrait::RemAssign => "core::ops::RemAssign",
            StdTrait::BitAnd => "core::ops::BitAnd",
            StdTrait::BitOr => "core::ops::BitOr",
            StdTrait::BitXor => "core::ops::BitXor",
            StdTrait::Shl => "core::ops::Shl",
            StdTrait::Shr => "core::ops::Shr",
            StdTrait::BitAndAssign => "core::ops::BitAndAssign",
            StdTrait::BitOrAssign => "core::ops::BitOrAssign",
            StdTrait::BitXorAssign => "core::ops::BitXorAssign",
            StdTrait::ShlAssign => "core::ops::ShlAssign",
            StdTrait::ShrAssign => "core::ops::ShrAssign",
            StdTrait::Rem => "core::ops::Rem",
            StdTrait::PartialEq => "core::cmp::PartialEq",
            StdTrait::PartialOrd => "core::cmp::PartialOrd",
            StdTrait::Not => "core::ops::Not",
            StdTrait::Neg => "core::ops::Neg",
            StdTrait::Deref => "core::ops::Deref",
            StdTrait::DerefMut => "core::ops::DerefMut",
        }
    }

    pub fn method(self) -> &'static str {
        match self {
            StdTrait::Add => "add",
            StdTrait::Sub => "sub",
            StdTrait::Mul => "mul",
            StdTrait::Div => "div",
            StdTrait::AddAssign => "add_assign",
            StdTrait::SubAssign => "sub_assign",
            StdTrait::MulAssign => "mul_assign",
            StdTrait::DivAssign => "div_assign",
            StdTrait::RemAssign => "rem_assign",
            StdTrait::BitAnd => "bitand",
            StdTrait::BitOr => "bitor",
            StdTrait::BitXor => "bitxor",
            StdTrait::Shl => "shl",
            StdTrait::Shr => "shr",
            StdTrait::BitAndAssign => "bitand_assign",
            StdTrait::BitOrAssign => "bitor_assign",
            StdTrait::BitXorAssign => "bitxor_assign",
            StdTrait::ShlAssign => "shl_assign",
            StdTrait::ShrAssign => "shr_assign",
            StdTrait::Rem => "rem",
            StdTrait::PartialEq => "eq",
            StdTrait::PartialOrd => "partial_cmp",
            StdTrait::Not => "not",
            StdTrait::Neg => "neg",
            StdTrait::Deref => "deref",
            StdTrait::DerefMut => "deref_mut",
        }
    }
}

pub const SYNC_WRAPPER: &str = "__SlateConst";

pub fn is_storage_wrapper(name: &str) -> bool {
    name.starts_with("__SlateAlign") || name == SYNC_WRAPPER
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct ImplBlock {
    pub generics: Vec<GenericParam>,
    pub trait_: Option<TraitRef>,
    pub self_ty: Type,
    pub items: Vec<ImplItem>,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum TraitRef {
    Std(StdTrait),
    From(Type),
    Sync,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum ImplItem {
    AssocType { name: String, ty: Type },
    Method(Method),
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct Method {
    pub vis: Visibility,
    pub name: String,
    pub is_const: bool,
    pub self_kind: SelfKind,
    pub params: Vec<FnParam>,
    pub ret: Option<Type>,
    pub body: Expr,
}

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum SelfKind {
    #[default]
    None,
    Value,
    Ref,
    RefMut,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct EnumConst {
    pub comments: Vec<Comment>,
    pub name: String,
    pub value: i64,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct EnumDef {
    pub comments: Vec<Comment>,
    pub attrs: Vec<Attr>,
    pub vis: Visibility,
    pub name: String,
    pub variants: Vec<EnumConst>,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct RecordField {
    pub cfg: Option<Cfg>,
    pub comments: Vec<Comment>,
    pub name: Ident,
    pub ty: Type,
    pub spelling: Spelling,
    pub zero: Option<Expr>,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct RecordDef {
    pub comments: Vec<Comment>,
    pub trailing_comments: Vec<Comment>,
    pub vis: Visibility,
    pub field_vis: Visibility,
    pub is_union: bool,
    pub name: String,
    pub fields: Vec<RecordField>,
    pub packed: Option<u32>,
    pub align: Option<u32>,
    pub opaque: bool,
    pub emit_zero: bool,
}

impl RecordDef {
    pub fn has_zero(&self) -> bool {
        !self.opaque
            && if self.is_union {
                self.fields
                    .iter()
                    .filter(|field| field.zero.is_some())
                    .count()
                    == 1
            } else {
                self.fields.iter().all(|field| field.zero.is_some())
            }
    }
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum ExternDecl {
    Fn(ExternFnDecl),
    Static {
        attrs: Vec<Attr>,
        mutable: bool,
        name: String,
        ty: Type,
    },
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct ExternFnDecl {
    pub attrs: Vec<Attr>,
    pub name: String,
    pub identity: FunctionIdentity,
    pub declared_type: Option<String>,
    pub trusted_headers: BTreeSet<String>,
    pub params: Vec<FnParam>,
    pub variadic: bool,
    pub ret: Option<Type>,
    pub noreturn: bool,
    pub safe: bool,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct FnDef {
    pub comments: Vec<Comment>,
    pub attrs: Vec<Attr>,
    pub vis: Visibility,
    pub unsafe_: bool,
    pub abi: Option<Abi>,
    pub name: String,
    pub params: Vec<FnParam>,
    pub ret: Option<Type>,
    pub ret_spelling: Spelling,
    pub noreturn: bool,
    pub body: Vec<Stmt>,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct FnParam {
    pub comments: Vec<Comment>,
    pub name: String,
    pub mutable: bool,
    pub ty: Type,
    pub spelling: Spelling,
}

#[derive(Debug, Clone, Default)]
pub struct Spelling(pub Option<Type>);

impl Spelling {
    pub fn holes<'t>(&'t self, ty: &'t Type) -> Option<Vec<(&'t str, &'t Type)>> {
        fn zip<'t>(spelled: &'t Type, ty: &'t Type, out: &mut Vec<(&'t str, &'t Type)>) -> bool {
            match (spelled, ty) {
                (Type::Custom(name), _) if spelled != ty => {
                    out.push((name, ty));
                    true
                }
                (
                    Type::Ptr { mutable, inner },
                    Type::Ptr {
                        mutable: other,
                        inner: actual,
                    },
                ) if mutable == other => zip(inner, actual, out),
                (
                    Type::Array { elem, len },
                    Type::Array {
                        elem: actual,
                        len: other,
                    },
                ) if len == other => zip(elem, actual, out),
                _ => spelled == ty,
            }
        }
        let mut holes = Vec::new();
        (zip(self.0.as_ref()?, ty, &mut holes) && !holes.is_empty()).then_some(holes)
    }
}

impl PartialEq for Spelling {
    fn eq(&self, _: &Self) -> bool {
        true
    }
}

impl Eq for Spelling {}

impl PartialOrd for Spelling {
    fn partial_cmp(&self, other: &Self) -> Option<std::cmp::Ordering> {
        Some(self.cmp(other))
    }
}

impl Ord for Spelling {
    fn cmp(&self, _: &Self) -> std::cmp::Ordering {
        std::cmp::Ordering::Equal
    }
}

impl std::hash::Hash for Spelling {
    fn hash<H: std::hash::Hasher>(&self, _: &mut H) {}
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct MatchArm {
    pub pattern: Pattern,
    pub body: Vec<Stmt>,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct ExprMatchArm {
    pub pattern: Pattern,
    pub value: Expr,
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Pattern {
    Wildcard,
    Binding(Ident),
    Const(Ident),
    I64(i64),
    Int(PatternInt),
    InclusiveRange { start: PatternInt, end: PatternInt },
    TupleStruct { name: Ident, fields: Vec<Pattern> },
    Guarded { bind: Ident, cond: Box<Expr> },
    Or(Vec<Pattern>),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct PatternInt {
    pub negative: bool,
    pub magnitude: u128,
    pub radix: Option<IntRadix>,
}

impl PatternInt {
    pub fn signed(value: i128) -> Self {
        Self {
            negative: value < 0,
            magnitude: value.unsigned_abs(),
            radix: None,
        }
    }

    pub fn unsigned(magnitude: u128) -> Self {
        Self {
            negative: false,
            magnitude,
            radix: None,
        }
    }

    pub fn compare(self, other: Self) -> std::cmp::Ordering {
        match (self.negative, other.negative) {
            (false, false) => self.magnitude.cmp(&other.magnitude),
            (true, true) => other.magnitude.cmp(&self.magnitude),
            (negative, _) => other.negative.cmp(&negative),
        }
    }

    pub fn precedes(self, next: Self) -> bool {
        match (self.negative, next.negative) {
            (false, false) => self.magnitude.checked_add(1) == Some(next.magnitude),
            (true, true) => next.magnitude.checked_add(1) == Some(self.magnitude),
            (true, false) => self.magnitude == 1 && next.magnitude == 0,
            (false, true) => false,
        }
    }

    pub fn to_i64(self) -> Option<i64> {
        let magnitude = i128::try_from(self.magnitude).ok()?;
        i64::try_from(if self.negative { -magnitude } else { magnitude }).ok()
    }

    pub fn spell(self) -> String {
        let sign = if self.negative { "-" } else { "" };
        match self.radix {
            Some(radix) => format!("{sign}{}", radix.spell(self.magnitude)),
            None => format!("{sign}{}", self.magnitude),
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum AtomicPlace {
    Ptr(Box<Expr>),
    Local(Ident),
}

impl AtomicPlace {
    pub fn ptr_expr(&self) -> Option<&Expr> {
        match self {
            AtomicPlace::Ptr(ptr) => Some(ptr),
            AtomicPlace::Local(_) => None,
        }
    }

    pub fn ptr_expr_mut(&mut self) -> Option<&mut Expr> {
        match self {
            AtomicPlace::Ptr(ptr) => Some(ptr),
            AtomicPlace::Local(_) => None,
        }
    }

    pub fn local(&self) -> Option<&Ident> {
        match self {
            AtomicPlace::Ptr(_) => None,
            AtomicPlace::Local(name) => Some(name),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum AtomicType {
    I8,
    U8,
    I16,
    U16,
    I32,
    U32,
    I64,
    U64,
    Isize,
    Usize,
    Bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum AtomicOrdering {
    Relaxed,
    Acquire,
    Release,
    AcqRel,
    SeqCst,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum AtomicRmwOp {
    Add,
    Sub,
    And,
    Xor,
    Or,
    Nand,
    Max,
    Min,
}

#[derive(Debug, Clone, Default, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct Block {
    pub stmts: Vec<Stmt>,
    pub tail: Option<Box<Expr>>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum AsmOption {
    Pure,
    NoMem,
    ReadOnly,
    NoStack,
    PreservesFlags,
    MayUnwind,
    AttSyntax,
}

impl AsmOption {
    pub fn spelling(self) -> &'static str {
        match self {
            Self::Pure => "pure",
            Self::NoMem => "nomem",
            Self::ReadOnly => "readonly",
            Self::NoStack => "nostack",
            Self::PreservesFlags => "preserves_flags",
            Self::MayUnwind => "may_unwind",
            Self::AttSyntax => "att_syntax",
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum AsmReg {
    Class(String),
    Explicit(String),
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum AsmOperand {
    In {
        reg: AsmReg,
        value: Expr,
    },
    Out {
        reg: AsmReg,
        late: bool,
        value: Expr,
    },
    InOut {
        reg: AsmReg,
        late: bool,
        input: Expr,
        output: Expr,
    },
    Const(Expr),
    Sym(Expr),
    Label {
        state: Expr,
        value: Expr,
    },
}

impl AsmOperand {
    pub fn visit_exprs(&self, f: &mut impl FnMut(&Expr)) {
        match self {
            Self::In { value, .. }
            | Self::Out { value, .. }
            | Self::Const(value)
            | Self::Sym(value) => f(value),
            Self::InOut { input, output, .. } => {
                f(input);
                f(output);
            }
            Self::Label { state, value, .. } => {
                f(state);
                f(value);
            }
        }
    }

    pub fn visit_exprs_mut(&mut self, f: &mut impl FnMut(&mut Expr)) {
        match self {
            Self::In { value, .. }
            | Self::Out { value, .. }
            | Self::Const(value)
            | Self::Sym(value) => f(value),
            Self::InOut { input, output, .. } => {
                f(input);
                f(output);
            }
            Self::Label { state, value, .. } => {
                f(state);
                f(value);
            }
        }
    }
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct InlineAsm {
    pub template: crate::backend::asm::AsmTemplate,
    pub operands: Vec<AsmOperand>,
    pub options: Vec<AsmOption>,
    pub kind: AsmKind,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum AsmKind {
    Statement,
    Naked,
    Global,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum LocalOrigin {
    Synthetic,
    Source,
    SourceUninitialized,
}

#[expect(
    clippy::large_enum_variant,
    reason = "statement payloads vary by kind; boxed variants would add indirection on the hot lowering path"
)]
#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Stmt {
    Comment(Comment),
    Let {
        origin: LocalOrigin,
        name: String,
        mutable: bool,
        ty: Option<Type>,
        spelling: Spelling,
        init: Option<Expr>,
    },
    LetElse {
        pattern: Pattern,
        init: Expr,
        else_body: Vec<Stmt>,
    },
    LetIf {
        name: String,
        mutable: bool,
        ty: Option<Type>,
        cond: Expr,
        then_body: Vec<Stmt>,
        then_value: Expr,
        else_body: Vec<Stmt>,
        else_value: Expr,
    },
    Assign {
        target: Expr,
        value: Expr,
    },
    CompoundAssign {
        target: Expr,
        op: BinOp,
        value: Expr,
    },
    InlineAsm(InlineAsm),
    Expr(Expr),
    Return(Option<Expr>),
    Unsafe {
        body: Block,
    },
    If {
        cond: Expr,
        then_body: Vec<Stmt>,
        else_body: Vec<Stmt>,
    },
    Loop {
        label: Option<Label>,
        body: Vec<Stmt>,
    },
    For {
        label: Option<Label>,
        pat: String,
        iter: Expr,
        body: Vec<Stmt>,
    },
    Scope {
        body: Vec<Stmt>,
    },
    LabeledBlock {
        label: Label,
        body: Vec<Stmt>,
    },
    Match {
        expr: Expr,
        arms: Vec<MatchArm>,
    },
    Break(Option<Label>),
    Continue(Option<Label>),
    While {
        label: Option<Label>,
        cond: Expr,
        body: Block,
    },
    Block(Block),
    Cfg {
        cfg: Cfg,
        body: Vec<Stmt>,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum RustValue {
    I64(i64),
    Usize(usize),
    I128(i128),
    U128(u128),
    Radix(u128, IntRadix),
    Byte(u8),
    TypedInt(i128, Prim),
    TypedUInt(u128, Prim),
    Float(OrderedFloat<f64>),
    Bool(bool),
    None,
    NullPtr,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum IntRadix {
    Hex { digits: usize },
    Octal { digits: usize },
    Binary { digits: usize },
}

impl IntRadix {
    pub fn spell(self, value: u128) -> String {
        match self {
            Self::Hex { digits } => format!("{value:#0width$x}", width = digits + 2),
            Self::Octal { digits } => format!("{value:#0width$o}", width = digits + 2),
            Self::Binary { digits } => format!("{value:#0width$b}", width = digits + 2),
        }
    }
}

impl From<i64> for RustValue {
    fn from(value: i64) -> Self {
        Self::I64(value)
    }
}

impl From<usize> for RustValue {
    fn from(value: usize) -> Self {
        Self::Usize(value)
    }
}

impl From<i128> for RustValue {
    fn from(value: i128) -> Self {
        Self::I128(value)
    }
}

impl From<u128> for RustValue {
    fn from(value: u128) -> Self {
        Self::U128(value)
    }
}

impl From<f64> for RustValue {
    fn from(value: f64) -> Self {
        Self::Float(OrderedFloat::from(value))
    }
}

impl From<bool> for RustValue {
    fn from(value: bool) -> Self {
        Self::Bool(value)
    }
}

mod ident_intern {
    use foldhash::{HashSet, HashSetExt};
    use std::sync::{Mutex, OnceLock};

    #[derive(Debug, Clone, Copy, Eq)]
    pub(super) struct Symbol(&'static str);

    impl Symbol {
        pub(super) fn as_str(self) -> &'static str {
            self.0
        }
    }

    impl PartialEq for Symbol {
        fn eq(&self, other: &Self) -> bool {
            std::ptr::eq(self.0, other.0)
        }
    }

    impl std::hash::Hash for Symbol {
        fn hash<H: std::hash::Hasher>(&self, state: &mut H) {
            self.0.as_ptr().hash(state);
        }
    }

    fn table() -> &'static Mutex<HashSet<&'static str>> {
        static TABLE: OnceLock<Mutex<HashSet<&'static str>>> = OnceLock::new();
        TABLE.get_or_init(|| Mutex::new(HashSet::new()))
    }

    pub(super) fn intern(s: &str) -> Symbol {
        let mut t = table().lock().unwrap();
        if let Some(&existing) = t.get(s) {
            return Symbol(existing);
        }
        let leaked: &'static str = Box::leak(s.to_owned().into_boxed_str());
        t.insert(leaked);
        Symbol(leaked)
    }
}

#[derive(Debug, Clone, Copy, Eq)]
pub struct Ident(ident_intern::Symbol);

impl Ident {
    pub fn new(s: impl Into<String>) -> Self {
        Self(ident_intern::intern(&s.into()))
    }

    pub fn as_str(&self) -> &str {
        self.0.as_str()
    }

    pub fn into_string(self) -> String {
        self.as_str().to_string()
    }
}

impl PartialEq for Ident {
    fn eq(&self, other: &Self) -> bool {
        self.0 == other.0
    }
}

impl std::hash::Hash for Ident {
    fn hash<H: std::hash::Hasher>(&self, state: &mut H) {
        self.0.hash(state);
    }
}

impl PartialOrd for Ident {
    fn partial_cmp(&self, other: &Self) -> Option<std::cmp::Ordering> {
        Some(self.cmp(other))
    }
}

impl Ord for Ident {
    fn cmp(&self, other: &Self) -> std::cmp::Ordering {
        self.as_str().cmp(other.as_str())
    }
}

impl From<String> for Ident {
    fn from(s: String) -> Self {
        Self::new(s)
    }
}

impl From<&str> for Ident {
    fn from(s: &str) -> Self {
        Self::new(s)
    }
}

impl std::fmt::Display for Ident {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.write_str(self.as_str())
    }
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct Path {
    pub segments: Vec<Ident>,
}

impl Path {
    pub fn new(segments: impl IntoIterator<Item = Ident>) -> Self {
        Self {
            segments: segments.into_iter().collect(),
        }
    }
}

#[derive(Debug, Clone, Default)]
pub enum CastOrigin {
    #[default]
    Written,
    Implicit {
        operand: Type,
        conversion: ImplicitConversion,
    },
}

#[derive(Debug, Clone, Copy)]
pub enum ImplicitConversion {
    DataPointer,
    Integer {
        from: IntegerWidth,
        to: IntegerWidth,
        pointer_bits: u32,
    },
}

#[derive(Debug, Clone, Copy)]
pub struct IntegerWidth {
    pub bits: u32,
    pub signed: bool,
}

impl IntegerWidth {
    pub fn of_prim(prim: Prim, pointer_bits: u32) -> Option<IntegerWidth> {
        let (bits, signed) = match prim.resolved() {
            Prim::I8 => (8, true),
            Prim::I16 => (16, true),
            Prim::I32 => (32, true),
            Prim::I64 => (64, true),
            Prim::I128 => (128, true),
            Prim::Isize => (pointer_bits, true),
            Prim::U8 => (8, false),
            Prim::U16 => (16, false),
            Prim::U32 => (32, false),
            Prim::U64 => (64, false),
            Prim::U128 => (128, false),
            Prim::Usize => (pointer_bits, false),
            Prim::Bool | Prim::F16 | Prim::F32 | Prim::F64 | Prim::F128 => return None,
            Prim::Named(_) => unreachable!("resolved prims are never named"),
        };
        Some(IntegerWidth { bits, signed })
    }

    fn holds(self, from: IntegerWidth) -> bool {
        match (from.signed, self.signed) {
            (false, true) => self.bits > from.bits,
            (true, false) => false,
            _ => self.bits >= from.bits,
        }
    }
}

impl PartialEq for CastOrigin {
    fn eq(&self, _: &Self) -> bool {
        true
    }
}

impl Eq for CastOrigin {}

impl PartialOrd for CastOrigin {
    fn partial_cmp(&self, other: &Self) -> Option<std::cmp::Ordering> {
        Some(self.cmp(other))
    }
}

impl Ord for CastOrigin {
    fn cmp(&self, _: &Self) -> std::cmp::Ordering {
        std::cmp::Ordering::Equal
    }
}

impl std::hash::Hash for CastOrigin {
    fn hash<H: std::hash::Hasher>(&self, _: &mut H) {}
}

impl ImplicitConversion {
    fn composes_with(self, target: &Type) -> bool {
        match self {
            ImplicitConversion::DataPointer => matches!(
                target,
                Type::Ptr { inner, .. } if !matches!(
                    **inner,
                    Type::Slice(_) | Type::Str | Type::VaList | Type::Variadic
                )
            ),
            ImplicitConversion::Integer {
                from,
                to,
                pointer_bits,
            } => {
                let Type::Prim(prim) = target else {
                    return false;
                };
                IntegerWidth::of_prim(*prim, pointer_bits)
                    .is_some_and(|target| to.holds(from) || target.bits <= to.bits)
            }
        }
    }

    fn then(self, later: ImplicitConversion) -> ImplicitConversion {
        match (self, later) {
            (
                ImplicitConversion::Integer {
                    from, pointer_bits, ..
                },
                ImplicitConversion::Integer { to, .. },
            ) => ImplicitConversion::Integer {
                from,
                to,
                pointer_bits,
            },
            (_, later) => later,
        }
    }
}

struct Retargeted {
    operand: Expr,
    operand_ty: Type,
    conversion: ImplicitConversion,
}

fn restore_literal(expr: Expr, ty: &Type) -> Expr {
    let inner = match expr {
        Expr::Unary {
            op: UnaryOp::Neg,
            expr,
        } => match *expr {
            Expr::Value(RustValue::I64(n)) => Expr::Value(RustValue::I128(-i128::from(n))),
            Expr::Value(RustValue::U128(n)) if n <= i128::MAX.unsigned_abs() + 1 => {
                Expr::Value(RustValue::I128(0i128.wrapping_sub(n as i128)))
            }
            other => Expr::Unary {
                op: UnaryOp::Neg,
                expr: Box::new(other),
            },
        },
        other => other,
    };
    Expr::Cast {
        expr: Box::new(inner),
        ty: ty.clone(),
        origin: CastOrigin::Written,
        spelling: Spelling::default(),
    }
}

fn retarget(expr: Expr, ty: &Type) -> Result<Retargeted, Expr> {
    match expr {
        Expr::Cast {
            expr: inner,
            origin:
                CastOrigin::Implicit {
                    operand,
                    conversion,
                },
            ..
        } if conversion.composes_with(ty) => {
            let inner = if crate::backend::engine::is_bare(&inner) {
                restore_literal(*inner, &operand)
            } else {
                *inner
            };
            Ok(Retargeted {
                operand: inner,
                operand_ty: operand,
                conversion,
            })
        }
        expr => Err(expr),
    }
}

impl Expr {
    pub fn cast(expr: Expr, ty: Type) -> Expr {
        let expr = match retarget(expr, &ty) {
            Ok(retargeted) if retargeted.operand_ty == ty => return retargeted.operand,
            Ok(retargeted) => retargeted.operand,
            Err(expr) => expr,
        };
        Expr::Cast {
            expr: Box::new(expr),
            ty,
            origin: CastOrigin::Written,
            spelling: Spelling::default(),
        }
    }

    pub fn implicit_cast(
        expr: Expr,
        ty: Type,
        operand: Type,
        conversion: ImplicitConversion,
    ) -> Expr {
        let (expr, operand, conversion, retargeted) = match retarget(expr, &ty) {
            Ok(earlier) => (
                earlier.operand,
                earlier.operand_ty,
                earlier.conversion.then(conversion),
                true,
            ),
            Err(expr) => (expr, operand, conversion, false),
        };
        if operand == ty {
            return expr;
        }
        let expr = if retargeted {
            crate::backend::engine::untyped_literal(expr, &ty)
        } else {
            expr
        };
        Expr::Cast {
            expr: Box::new(expr),
            ty,
            origin: CastOrigin::Implicit {
                operand,
                conversion,
            },
            spelling: Spelling::default(),
        }
    }

    pub fn var(name: Ident) -> Expr {
        Expr::Var {
            name,
            unsafe_: Unsafe(false),
        }
    }

    pub fn typed_null(mutable: bool, pointee: Type) -> Expr {
        let function = if mutable { "null_mut" } else { "null" };
        Expr::Call {
            func: Box::new(Expr::GenericPath {
                path: Path::new(["core", "ptr", function].map(Ident::from)),
                type_args: vec![pointee],
            }),
            args: Vec::new(),
            binding: CallBinding::Generated,
            unsafe_: Unsafe(false),
        }
    }

    pub fn is_typed_null(&self) -> bool {
        let Expr::Call { func, args, .. } = self else {
            return false;
        };
        let Expr::GenericPath { path, .. } = &**func else {
            return false;
        };
        args.is_empty()
            && matches!(
                path.segments.iter().map(Ident::as_str).collect::<Vec<_>>()[..],
                ["core", "ptr", "null" | "null_mut"]
            )
    }
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct Label(Ident);

impl Label {
    pub fn new(name: impl Into<Ident>) -> Self {
        Self(name.into())
    }

    pub fn as_str(&self) -> &str {
        self.0.as_str()
    }

    pub fn ident_mut(&mut self) -> &mut Ident {
        &mut self.0
    }
}

impl From<String> for Label {
    fn from(s: String) -> Self {
        Self::new(s)
    }
}

impl From<&str> for Label {
    fn from(s: &str) -> Self {
        Self::new(s)
    }
}

#[derive(Debug, Clone, Copy, Default)]
pub struct Unsafe(pub bool);

impl PartialEq for Unsafe {
    fn eq(&self, _: &Self) -> bool {
        true
    }
}

impl Eq for Unsafe {}

impl PartialOrd for Unsafe {
    fn partial_cmp(&self, other: &Self) -> Option<std::cmp::Ordering> {
        Some(self.cmp(other))
    }
}

impl Ord for Unsafe {
    fn cmp(&self, _: &Self) -> std::cmp::Ordering {
        std::cmp::Ordering::Equal
    }
}

impl std::hash::Hash for Unsafe {
    fn hash<H: std::hash::Hasher>(&self, _: &mut H) {}
}

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct UnsafeCmp(pub bool);

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Expr {
    Value(RustValue),
    Str(String),
    HexFloat(String),
    ByteStr(Vec<u8>),
    CStr(Vec<u8>),
    Var {
        name: Ident,
        unsafe_: Unsafe,
    },
    Unary {
        op: UnaryOp,
        expr: Box<Expr>,
    },
    Binary {
        op: BinOp,
        lhs: Box<Expr>,
        rhs: Box<Expr>,
    },
    Range {
        start: Box<Expr>,
        end: Box<Expr>,
    },
    Let {
        pattern: Pattern,
        expr: Box<Expr>,
    },
    Call {
        func: Box<Expr>,
        args: Vec<Expr>,
        binding: CallBinding,
        unsafe_: Unsafe,
    },
    MethodCall {
        recv: Box<Expr>,
        method: String,
        args: Vec<Expr>,
        unsafe_: Unsafe,
    },
    MethodCallGeneric {
        recv: Box<Expr>,
        method: String,
        type_args: Vec<Type>,
        args: Vec<Expr>,
        unsafe_: Unsafe,
    },
    Field {
        base: Box<Expr>,
        field: String,
        union: UnsafeCmp,
    },
    MacroName(String),
    MacroType(Type),
    TupleField {
        base: Box<Expr>,
        index: usize,
    },
    ArrayPtr {
        array: Box<Expr>,
        mutable: bool,
    },
    Index {
        base: Box<Expr>,
        index: Box<Expr>,
    },
    StructLit {
        name: String,
        fields: Vec<(String, Expr)>,
        base: Option<Box<Expr>>,
    },
    TupleStructLit {
        name: String,
        fields: Vec<Expr>,
    },
    ArrayLit(Vec<Expr>),
    ArrayRepeat {
        elem: Box<Expr>,
        len: usize,
    },
    VecLit(Vec<Expr>),
    VecRepeat {
        elem: Box<Expr>,
        len: Box<Expr>,
    },
    Macro {
        name: String,
        args: Vec<Expr>,
    },
    Closure {
        params: Vec<Ident>,
        body: Box<Expr>,
    },
    Match {
        expr: Box<Expr>,
        arms: Vec<ExprMatchArm>,
    },
    If {
        cond: Box<Expr>,
        then_expr: Box<Expr>,
        else_expr: Box<Expr>,
    },
    Block(Box<Block>),
    Unsafe(Box<Block>),
    ConstBlock(Box<Expr>),
    Cast {
        expr: Box<Expr>,
        ty: Type,
        origin: CastOrigin,
        spelling: Spelling,
    },
    Ref {
        mutable: bool,
        expr: Box<Expr>,
    },
    AddrOf {
        mutable: bool,
        expr: Box<Expr>,
    },
    AtomicRef {
        ty: AtomicType,
        place: AtomicPlace,
    },
    AtomicLoad {
        ty: AtomicType,
        place: AtomicPlace,
        ordering: AtomicOrdering,
    },
    AtomicStore {
        ty: AtomicType,
        place: AtomicPlace,
        value: Box<Expr>,
        ordering: AtomicOrdering,
    },
    AtomicFetch {
        ty: AtomicType,
        op: AtomicRmwOp,
        place: AtomicPlace,
        value: Box<Expr>,
        ordering: AtomicOrdering,
    },
    AtomicSwap {
        ty: AtomicType,
        place: AtomicPlace,
        value: Box<Expr>,
        ordering: AtomicOrdering,
    },
    AtomicCompareExchange {
        ty: AtomicType,
        place: AtomicPlace,
        expected: Box<Expr>,
        desired: Box<Expr>,
        success: AtomicOrdering,
        failure: AtomicOrdering,
    },
    AtomicNew {
        ty: AtomicType,
        value: Box<Expr>,
    },
    AtomicFence {
        ordering: AtomicOrdering,
    },
    Transmute {
        from: Type,
        to: Type,
        expr: Box<Expr>,
    },
    From {
        to: Type,
        expr: Box<Expr>,
    },
    CopyNonoverlapping {
        src: Box<Expr>,
        dst: Box<Expr>,
        count: usize,
    },
    PtrCopy {
        src: Box<Expr>,
        dst: Box<Expr>,
        count: Box<Expr>,
        overlapping: bool,
    },
    WriteBytes {
        dst: Box<Expr>,
        val: Box<Expr>,
        count: Box<Expr>,
    },
    Todo(String),
    ZeroOf(Type),
    Path(Path),
    GenericPath {
        path: Path,
        type_args: Vec<Type>,
    },
    LayoutQuery {
        query: LayoutQuery,
        amount: TargetAmount,
    },
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum LayoutQuery {
    SizeOf(Type),
    AlignOf(Type),
    OffsetOf { ty: Type, fields: Vec<String> },
}

#[derive(Debug, Clone, Copy)]
pub struct TargetAmount(pub u64);

impl PartialEq for TargetAmount {
    fn eq(&self, _: &Self) -> bool {
        true
    }
}

impl Eq for TargetAmount {}

impl PartialOrd for TargetAmount {
    fn partial_cmp(&self, other: &Self) -> Option<std::cmp::Ordering> {
        Some(self.cmp(other))
    }
}

impl Ord for TargetAmount {
    fn cmp(&self, _: &Self) -> std::cmp::Ordering {
        std::cmp::Ordering::Equal
    }
}

impl std::hash::Hash for TargetAmount {
    fn hash<H: std::hash::Hasher>(&self, _: &mut H) {}
}

#[derive(Debug, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Type {
    Prim(Prim),
    Custom(String),
    String,
    LongDouble,
    TyVar(Ident),
    CLib(CLibType),
    Complex(Box<Type>),
    Generic {
        name: String,
        args: Vec<Type>,
    },
    VaList,
    Str,
    Ref {
        mutable: bool,
        inner: Box<Type>,
    },
    Slice(Box<Type>),
    Ptr {
        mutable: bool,
        inner: Box<Type>,
    },
    Array {
        elem: Box<Type>,
        len: u64,
    },
    FnPtr {
        abi: Abi,
        params: Vec<Type>,
        ret: Box<Type>,
    },
    Unit,
    Variadic,
    Never,
    Option(Box<Type>),
    BFloat16,
    ConstArg(Box<Expr>),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum CLibInitializer {
    ScalarZero,
    Zeroed,
    Fields(&'static [&'static str]),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct CLibType {
    c_name: &'static str,
    rust_path: &'static str,
    alignment: u32,
    initializer: CLibInitializer,
}

impl CLibType {
    pub const VOID: Self = Self::new("void", "core::ffi::c_void", 1, CLibInitializer::ScalarZero);
    pub const CHAR: Self = Self::new("char", "core::ffi::c_char", 1, CLibInitializer::ScalarZero);
    pub const FILE: Self = Self::new(
        "FILE",
        "slate_support::FILE",
        8,
        CLibInitializer::ScalarZero,
    );

    pub const fn new(
        c_name: &'static str,
        rust_path: &'static str,
        alignment: u32,
        initializer: CLibInitializer,
    ) -> Self {
        Self {
            c_name,
            rust_path,
            alignment,
            initializer,
        }
    }

    pub fn c_name(self) -> &'static str {
        self.c_name
    }

    pub fn path(self) -> &'static str {
        self.rust_path
    }

    pub fn alignment(self) -> u32 {
        self.alignment
    }

    pub fn initializer(self) -> CLibInitializer {
        self.initializer
    }
}

pub struct CLibRecord {
    pub rust_path: &'static str,
    pub aliases: &'static [CLibAliases],
}

pub struct CLibAliases {
    pub names: &'static [&'static str],
    pub targets: &'static [&'static str],
}

include!("clib_records_table.rs");

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Prim {
    Bool,
    I8,
    I16,
    I32,
    I64,
    I128,
    Isize,
    U8,
    U16,
    U32,
    U64,
    U128,
    Usize,
    F16,
    F32,
    F64,
    F128,
    Named(NamedPrim),
}

#[derive(Debug, Clone, Copy)]
pub struct NamedPrim {
    pub name: &'static str,
    pub width: u8,
    pub signed: bool,
}

impl PartialEq for NamedPrim {
    fn eq(&self, other: &Self) -> bool {
        self.name == other.name
    }
}

impl Eq for NamedPrim {}

impl PartialOrd for NamedPrim {
    fn partial_cmp(&self, other: &Self) -> Option<std::cmp::Ordering> {
        Some(self.cmp(other))
    }
}

impl Ord for NamedPrim {
    fn cmp(&self, other: &Self) -> std::cmp::Ordering {
        self.name.cmp(other.name)
    }
}

impl std::hash::Hash for NamedPrim {
    fn hash<H: std::hash::Hasher>(&self, state: &mut H) {
        self.name.hash(state);
    }
}

impl Prim {
    pub fn spelling(self) -> &'static str {
        match self {
            Prim::Named(named) => named.name,
            Prim::Bool => "bool",
            Prim::I8 => "i8",
            Prim::I16 => "i16",
            Prim::I32 => "i32",
            Prim::I64 => "i64",
            Prim::I128 => "i128",
            Prim::Isize => "isize",
            Prim::U8 => "u8",
            Prim::U16 => "u16",
            Prim::U32 => "u32",
            Prim::U64 => "u64",
            Prim::U128 => "u128",
            Prim::Usize => "usize",
            Prim::F16 => "f16",
            Prim::F32 => "f32",
            Prim::F64 => "f64",
            Prim::F128 => "f128",
        }
    }

    pub fn resolved(self) -> Prim {
        match self {
            Prim::Named(named) => match (named.width, named.signed) {
                (8, true) => Prim::I8,
                (16, true) => Prim::I16,
                (32, true) => Prim::I32,
                (8, false) => Prim::U8,
                (16, false) => Prim::U16,
                (32, false) => Prim::U32,
                (_, true) => Prim::I64,
                (_, false) => Prim::U64,
            },
            prim => prim,
        }
    }

    pub fn parse(s: &str) -> Option<Prim> {
        Some(match s {
            "bool" => Prim::Bool,
            "i8" => Prim::I8,
            "i16" => Prim::I16,
            "i32" => Prim::I32,
            "i64" => Prim::I64,
            "i128" => Prim::I128,
            "isize" => Prim::Isize,
            "u8" => Prim::U8,
            "u16" => Prim::U16,
            "u32" => Prim::U32,
            "u64" => Prim::U64,
            "u128" => Prim::U128,
            "usize" => Prim::Usize,
            "f16" => Prim::F16,
            "f32" => Prim::F32,
            "f64" => Prim::F64,
            "f128" => Prim::F128,
            _ => return None,
        })
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum BinOp {
    Add,
    Sub,
    Mul,
    Div,
    Rem,
    BitAnd,
    BitOr,
    BitXor,
    Shl,
    Shr,
    Eq,
    Ne,
    Lt,
    Le,
    Gt,
    Ge,
    And,
    Or,
}

impl BinOp {
    pub fn spelling(self) -> &'static str {
        match self {
            BinOp::Add => "+",
            BinOp::Sub => "-",
            BinOp::Mul => "*",
            BinOp::Div => "/",
            BinOp::Rem => "%",
            BinOp::BitAnd => "&",
            BinOp::BitOr => "|",
            BinOp::BitXor => "^",
            BinOp::Shl => "<<",
            BinOp::Shr => ">>",
            BinOp::Eq => "==",
            BinOp::Ne => "!=",
            BinOp::Lt => "<",
            BinOp::Le => "<=",
            BinOp::Gt => ">",
            BinOp::Ge => ">=",
            BinOp::And => "&&",
            BinOp::Or => "||",
        }
    }

    pub fn precedence(self) -> Precedence {
        match self {
            BinOp::Or => Precedence::Or,
            BinOp::And => Precedence::And,
            BinOp::Eq | BinOp::Ne | BinOp::Lt | BinOp::Gt | BinOp::Le | BinOp::Ge => {
                Precedence::Compare
            }
            BinOp::BitOr => Precedence::BitOr,
            BinOp::BitXor => Precedence::BitXor,
            BinOp::BitAnd => Precedence::BitAnd,
            BinOp::Shl | BinOp::Shr => Precedence::Shift,
            BinOp::Add | BinOp::Sub => Precedence::Add,
            BinOp::Mul | BinOp::Div | BinOp::Rem => Precedence::Mul,
        }
    }

    pub fn is_comparison(self) -> bool {
        self.precedence() == Precedence::Compare
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
#[repr(u8)]
pub enum Precedence {
    Range = 2,
    Or = 3,
    And = 4,
    Cast = 5,
    Compare = 6,
    BitOr = 7,
    BitXor = 8,
    BitAnd = 9,
    Shift = 10,
    Add = 11,
    Mul = 12,
    CastOperand = 13,
    Prefix = 14,
    Call = 15,
    Atom = 16,
}

impl Precedence {
    pub fn level(self) -> u8 {
        self as u8
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum UnaryOp {
    Neg,
    Not,
    Deref(Pointee),
    Raw(Raw),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Pointee {
    Ref,
    Raw,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Raw {
    Const,
    Mut,
}

impl UnaryOp {
    pub fn spelling(self) -> &'static str {
        match self {
            UnaryOp::Neg => "-",
            UnaryOp::Not => "!",
            UnaryOp::Deref(_) => "*",
            UnaryOp::Raw(Raw::Const) => "&raw const ",
            UnaryOp::Raw(Raw::Mut) => "&raw mut ",
        }
    }
}

impl Program {
    pub fn emit(&self) -> String {
        crate::backend::codegen::program_to_string(self)
    }
}

impl Stmt {
    pub fn local(
        origin: LocalOrigin,
        name: impl Into<String>,
        mutable: bool,
        ty: Option<Type>,
        init: Option<Expr>,
    ) -> Self {
        Self::Let {
            origin,
            name: name.into(),
            mutable,
            ty,
            spelling: Spelling::default(),
            init,
        }
    }

    pub fn with_spelling(mut self, spelling: Spelling) -> Self {
        if let Self::Let { spelling: slot, .. } = &mut self {
            *slot = spelling;
        }
        self
    }

    pub fn render(&self) -> String {
        crate::backend::codegen::stmt_to_string(self)
    }

    pub fn substitute_var(&mut self, name: &str, replacement: &Expr) -> bool {
        stmt_substitute_var(self, name, replacement)
    }

    pub fn child_bodies_mut(&mut self) -> Vec<&mut Vec<Stmt>> {
        match self {
            Stmt::Cfg { body, .. } => vec![body],
            Stmt::Comment(_) => Vec::new(),
            Stmt::LetIf {
                then_body,
                else_body,
                ..
            }
            | Stmt::If {
                then_body,
                else_body,
                ..
            } => vec![then_body, else_body],
            Stmt::Loop { body, .. }
            | Stmt::For { body, .. }
            | Stmt::Scope { body, .. }
            | Stmt::LabeledBlock { body, .. }
            | Stmt::LetElse {
                else_body: body, ..
            } => vec![body],
            Stmt::Unsafe { body } | Stmt::While { body, .. } | Stmt::Block(body) => {
                vec![&mut body.stmts]
            }
            Stmt::Match { arms, .. } => arms.iter_mut().map(|arm| &mut arm.body).collect(),
            Stmt::Let { .. }
            | Stmt::Assign { .. }
            | Stmt::CompoundAssign { .. }
            | Stmt::InlineAsm(_)
            | Stmt::Expr(_)
            | Stmt::Return(_)
            | Stmt::Break(_)
            | Stmt::Continue(_) => Vec::new(),
        }
    }

    pub fn declared_name_mut(&mut self) -> Option<&mut String> {
        match self {
            Stmt::Let { name, .. } | Stmt::LetIf { name, .. } => Some(name),
            Stmt::For { pat, .. } => Some(pat),
            _ => None,
        }
    }

    pub fn collect_vars(&self, out: &mut Vec<Ident>) {
        stmt_collect_vars(self, out)
    }

    pub fn collect_calls<'a>(&'a self, out: &mut Vec<(&'a Ident, &'a [Expr])>) {
        stmt_collect_calls(self, out)
    }

    pub fn collect_offset_calls<'a>(&'a self, out: &mut Vec<(&'a Ident, &'a str, &'a Expr)>) {
        stmt_collect_offset_calls(self, out)
    }

    pub fn reads_var(&self, name: &str) -> bool {
        stmt_reads_var(self, name)
    }
}

impl Expr {
    pub fn aligned_inner(&self) -> Option<&Expr> {
        match self {
            Expr::TupleStructLit { name, fields }
                if name == "aligned::Aligned" && fields.len() == 1 =>
            {
                fields.first()
            }
            _ => None,
        }
    }

    pub fn peel_aligned(&self) -> &Expr {
        self.aligned_inner().unwrap_or(self)
    }

    pub fn render(&self) -> String {
        crate::backend::codegen::expr_to_string(self)
    }

    pub fn reads_var(&self, name: &str) -> bool {
        match self {
            Expr::Var { name: v, .. } => v.as_str() == name,
            Expr::Path(path) => name.strip_prefix("slate_support::").is_some_and(|item| {
                matches!(
                    path.segments.as_slice(),
                    [support, segment]
                        if support.as_str() == "slate_support" && segment.as_str() == item
                )
            }),
            Expr::Value(_)
            | Expr::Str(_)
            | Expr::MacroName(_)
            | Expr::MacroType(_)
            | Expr::HexFloat(_)
            | Expr::ByteStr(_)
            | Expr::ConstBlock(_)
            | Expr::CStr(_)
            | Expr::LayoutQuery { .. }
            | Expr::ZeroOf(_)
            | Expr::GenericPath { .. }
            | Expr::AtomicFence { .. }
            | Expr::Todo(_) => false,
            Expr::Unary { expr, .. }
            | Expr::Cast { expr, .. }
            | Expr::Ref { expr, .. }
            | Expr::AddrOf { expr, .. }
            | Expr::Transmute { expr, .. }
            | Expr::From { expr, .. } => expr.reads_var(name),
            Expr::Block(block) | Expr::Unsafe(block) => {
                block.stmts.iter().any(|stmt| stmt_reads_var(stmt, name))
                    || block.tail.as_ref().is_some_and(|tail| tail.reads_var(name))
            }
            Expr::CopyNonoverlapping { src, dst, .. } => src.reads_var(name) || dst.reads_var(name),
            Expr::PtrCopy {
                src, dst, count, ..
            } => src.reads_var(name) || dst.reads_var(name) || count.reads_var(name),
            Expr::WriteBytes { dst, val, count } => {
                dst.reads_var(name) || val.reads_var(name) || count.reads_var(name)
            }
            Expr::AtomicRef { place, .. } | Expr::AtomicLoad { place, .. } => {
                place.ptr_expr().is_some_and(|ptr| ptr.reads_var(name))
            }
            Expr::AtomicStore { place, value, .. }
            | Expr::AtomicFetch { place, value, .. }
            | Expr::AtomicSwap { place, value, .. } => {
                place.ptr_expr().is_some_and(|ptr| ptr.reads_var(name)) || value.reads_var(name)
            }
            Expr::AtomicNew { value, .. } => value.reads_var(name),
            Expr::AtomicCompareExchange {
                place,
                expected,
                desired,
                ..
            } => {
                place.ptr_expr().is_some_and(|ptr| ptr.reads_var(name))
                    || expected.reads_var(name)
                    || desired.reads_var(name)
            }
            Expr::Binary { lhs, rhs, .. } => lhs.reads_var(name) || rhs.reads_var(name),
            Expr::Range { start, end } => start.reads_var(name) || end.reads_var(name),
            Expr::Let { expr, .. } => expr.reads_var(name),
            Expr::Call { func, args, .. } => {
                func.reads_var(name) || args.iter().any(|arg| arg.reads_var(name))
            }
            Expr::MethodCall { recv, args, .. } | Expr::MethodCallGeneric { recv, args, .. } => {
                recv.reads_var(name) || args.iter().any(|arg| arg.reads_var(name))
            }
            Expr::Field { base, .. } | Expr::TupleField { base, .. } => base.reads_var(name),
            Expr::ArrayPtr { array, .. } => array.reads_var(name),
            Expr::Index { base, index } => base.reads_var(name) || index.reads_var(name),
            Expr::StructLit { fields, base, .. } => {
                fields.iter().any(|(_, value)| value.reads_var(name))
                    || base.as_ref().is_some_and(|base| base.reads_var(name))
            }
            Expr::TupleStructLit { fields, .. } | Expr::ArrayLit(fields) | Expr::VecLit(fields) => {
                fields.iter().any(|elem| elem.reads_var(name))
            }
            Expr::ArrayRepeat { elem, .. } => elem.reads_var(name),
            Expr::VecRepeat { elem, len } => elem.reads_var(name) || len.reads_var(name),
            Expr::Closure { params, body } => {
                !params.iter().any(|p| p.as_str() == name) && body.reads_var(name)
            }
            Expr::Macro { args, .. } => args.iter().any(|arg| arg.reads_var(name)),
            Expr::Match { expr, arms } => {
                expr.reads_var(name) || arms.iter().any(|arm| arm.value.reads_var(name))
            }
            Expr::If {
                cond,
                then_expr,
                else_expr,
            } => cond.reads_var(name) || then_expr.reads_var(name) || else_expr.reads_var(name),
        }
    }

    pub fn collect_vars(&self, out: &mut Vec<Ident>) {
        match self {
            Expr::Var { name: v, .. } => out.push(*v),
            Expr::Value(_)
            | Expr::Str(_)
            | Expr::MacroName(_)
            | Expr::MacroType(_)
            | Expr::HexFloat(_)
            | Expr::ByteStr(_)
            | Expr::ConstBlock(_)
            | Expr::CStr(_)
            | Expr::Path(_)
            | Expr::LayoutQuery { .. }
            | Expr::ZeroOf(_)
            | Expr::GenericPath { .. }
            | Expr::AtomicFence { .. }
            | Expr::Todo(_) => {}
            Expr::Unary { expr, .. }
            | Expr::Cast { expr, .. }
            | Expr::Ref { expr, .. }
            | Expr::AddrOf { expr, .. }
            | Expr::Transmute { expr, .. }
            | Expr::From { expr, .. } => expr.collect_vars(out),
            Expr::Block(block) | Expr::Unsafe(block) => {
                for stmt in &block.stmts {
                    stmt_collect_vars(stmt, out);
                }
                if let Some(tail) = &block.tail {
                    tail.collect_vars(out);
                }
            }
            Expr::CopyNonoverlapping { src, dst, .. } => {
                src.collect_vars(out);
                dst.collect_vars(out);
            }
            Expr::PtrCopy {
                src, dst, count, ..
            } => {
                src.collect_vars(out);
                dst.collect_vars(out);
                count.collect_vars(out);
            }
            Expr::WriteBytes { dst, val, count } => {
                dst.collect_vars(out);
                val.collect_vars(out);
                count.collect_vars(out);
            }
            Expr::AtomicRef { place, .. } | Expr::AtomicLoad { place, .. } => {
                if let Some(ptr) = place.ptr_expr() {
                    ptr.collect_vars(out);
                }
            }
            Expr::AtomicStore { place, value, .. }
            | Expr::AtomicFetch { place, value, .. }
            | Expr::AtomicSwap { place, value, .. } => {
                if let Some(ptr) = place.ptr_expr() {
                    ptr.collect_vars(out);
                }
                value.collect_vars(out);
            }
            Expr::AtomicNew { value, .. } => value.collect_vars(out),
            Expr::AtomicCompareExchange {
                place,
                expected,
                desired,
                ..
            } => {
                if let Some(ptr) = place.ptr_expr() {
                    ptr.collect_vars(out);
                }
                expected.collect_vars(out);
                desired.collect_vars(out);
            }
            Expr::Binary { lhs, rhs, .. } => {
                lhs.collect_vars(out);
                rhs.collect_vars(out);
            }
            Expr::Range { start, end } => {
                start.collect_vars(out);
                end.collect_vars(out);
            }
            Expr::Let { expr, .. } => expr.collect_vars(out),
            Expr::Call { func, args, .. } => {
                func.collect_vars(out);
                for arg in args {
                    arg.collect_vars(out);
                }
            }
            Expr::MethodCall { recv, args, .. } | Expr::MethodCallGeneric { recv, args, .. } => {
                recv.collect_vars(out);
                for arg in args {
                    arg.collect_vars(out);
                }
            }
            Expr::Field { base, .. } | Expr::TupleField { base, .. } => base.collect_vars(out),
            Expr::ArrayPtr { array, .. } => array.collect_vars(out),
            Expr::Index { base, index } => {
                base.collect_vars(out);
                index.collect_vars(out);
            }
            Expr::StructLit { fields, base, .. } => {
                for (_, value) in fields {
                    value.collect_vars(out);
                }
                if let Some(base) = base {
                    base.collect_vars(out);
                }
            }
            Expr::TupleStructLit { fields, .. } | Expr::ArrayLit(fields) | Expr::VecLit(fields) => {
                for elem in fields {
                    elem.collect_vars(out);
                }
            }
            Expr::ArrayRepeat { elem, .. } => elem.collect_vars(out),
            Expr::VecRepeat { elem, len } => {
                elem.collect_vars(out);
                len.collect_vars(out);
            }
            Expr::Closure { params, body } => {
                let mut inner = Vec::new();
                body.collect_vars(&mut inner);
                out.extend(
                    inner
                        .into_iter()
                        .filter(|v| !params.iter().any(|p| p.as_str() == v.as_str())),
                );
            }
            Expr::Macro { args, .. } => {
                for arg in args {
                    arg.collect_vars(out);
                }
            }
            Expr::Match { expr, arms } => {
                expr.collect_vars(out);
                for arm in arms {
                    arm.value.collect_vars(out);
                }
            }
            Expr::If {
                cond,
                then_expr,
                else_expr,
            } => {
                cond.collect_vars(out);
                then_expr.collect_vars(out);
                else_expr.collect_vars(out);
            }
        }
    }

    pub fn collect_offset_calls<'a>(&'a self, out: &mut Vec<(&'a Ident, &'a str, &'a Expr)>) {
        if let Expr::MethodCall {
            recv, method, args, ..
        } = self
            && let Expr::Var {
                name: recv_name, ..
            } = &**recv
            && matches!(method.as_str(), "offset" | "add" | "wrapping_add")
            && let [index] = args.as_slice()
        {
            out.push((recv_name, method.as_str(), index));
        }
        match self {
            Expr::Var { .. }
            | Expr::Value(_)
            | Expr::Str(_)
            | Expr::MacroName(_)
            | Expr::MacroType(_)
            | Expr::HexFloat(_)
            | Expr::ByteStr(_)
            | Expr::ConstBlock(_)
            | Expr::CStr(_)
            | Expr::Path(_)
            | Expr::LayoutQuery { .. }
            | Expr::ZeroOf(_)
            | Expr::GenericPath { .. }
            | Expr::AtomicFence { .. }
            | Expr::Todo(_) => {}
            Expr::Unary { expr, .. }
            | Expr::Cast { expr, .. }
            | Expr::Ref { expr, .. }
            | Expr::AddrOf { expr, .. }
            | Expr::Transmute { expr, .. }
            | Expr::From { expr, .. } => expr.collect_offset_calls(out),
            Expr::Block(block) | Expr::Unsafe(block) => {
                for stmt in &block.stmts {
                    stmt_collect_offset_calls(stmt, out);
                }
                if let Some(tail) = &block.tail {
                    tail.collect_offset_calls(out);
                }
            }
            Expr::CopyNonoverlapping { src, dst, .. } => {
                src.collect_offset_calls(out);
                dst.collect_offset_calls(out);
            }
            Expr::PtrCopy {
                src, dst, count, ..
            } => {
                src.collect_offset_calls(out);
                dst.collect_offset_calls(out);
                count.collect_offset_calls(out);
            }
            Expr::WriteBytes { dst, val, count } => {
                dst.collect_offset_calls(out);
                val.collect_offset_calls(out);
                count.collect_offset_calls(out);
            }
            Expr::AtomicRef { place, .. } | Expr::AtomicLoad { place, .. } => {
                if let Some(ptr) = place.ptr_expr() {
                    ptr.collect_offset_calls(out);
                }
            }
            Expr::AtomicStore { place, value, .. }
            | Expr::AtomicFetch { place, value, .. }
            | Expr::AtomicSwap { place, value, .. } => {
                if let Some(ptr) = place.ptr_expr() {
                    ptr.collect_offset_calls(out);
                }
                value.collect_offset_calls(out);
            }
            Expr::AtomicNew { value, .. } => value.collect_offset_calls(out),
            Expr::AtomicCompareExchange {
                place,
                expected,
                desired,
                ..
            } => {
                if let Some(ptr) = place.ptr_expr() {
                    ptr.collect_offset_calls(out);
                }
                expected.collect_offset_calls(out);
                desired.collect_offset_calls(out);
            }
            Expr::Binary { lhs, rhs, .. } => {
                lhs.collect_offset_calls(out);
                rhs.collect_offset_calls(out);
            }
            Expr::Range { start, end } => {
                start.collect_offset_calls(out);
                end.collect_offset_calls(out);
            }
            Expr::Let { expr, .. } => expr.collect_offset_calls(out),
            Expr::Call { func, args, .. } => {
                func.collect_offset_calls(out);
                for arg in args {
                    arg.collect_offset_calls(out);
                }
            }
            Expr::MethodCall { recv, args, .. } | Expr::MethodCallGeneric { recv, args, .. } => {
                recv.collect_offset_calls(out);
                for arg in args {
                    arg.collect_offset_calls(out);
                }
            }
            Expr::Field { base, .. } | Expr::TupleField { base, .. } => {
                base.collect_offset_calls(out)
            }
            Expr::ArrayPtr { array, .. } => array.collect_offset_calls(out),
            Expr::Index { base, index } => {
                base.collect_offset_calls(out);
                index.collect_offset_calls(out);
            }
            Expr::StructLit { fields, base, .. } => {
                for (_, value) in fields {
                    value.collect_offset_calls(out);
                }
                if let Some(base) = base {
                    base.collect_offset_calls(out);
                }
            }
            Expr::TupleStructLit { fields, .. } | Expr::ArrayLit(fields) | Expr::VecLit(fields) => {
                for elem in fields {
                    elem.collect_offset_calls(out);
                }
            }
            Expr::ArrayRepeat { elem, .. } => elem.collect_offset_calls(out),
            Expr::VecRepeat { elem, len } => {
                elem.collect_offset_calls(out);
                len.collect_offset_calls(out);
            }
            Expr::Closure { body, .. } => body.collect_offset_calls(out),
            Expr::Macro { args, .. } => {
                for arg in args {
                    arg.collect_offset_calls(out);
                }
            }
            Expr::Match { expr, arms } => {
                expr.collect_offset_calls(out);
                for arm in arms {
                    arm.value.collect_offset_calls(out);
                }
            }
            Expr::If {
                cond,
                then_expr,
                else_expr,
            } => {
                cond.collect_offset_calls(out);
                then_expr.collect_offset_calls(out);
                else_expr.collect_offset_calls(out);
            }
        }
    }

    pub fn collect_calls<'a>(&'a self, out: &mut Vec<(&'a Ident, &'a [Expr])>) {
        if let Expr::Call { func, args, .. } = self
            && let Expr::Var { name: callee, .. } = &**func
        {
            out.push((callee, args));
        }
        match self {
            Expr::Var { .. }
            | Expr::Value(_)
            | Expr::Str(_)
            | Expr::MacroName(_)
            | Expr::MacroType(_)
            | Expr::HexFloat(_)
            | Expr::ByteStr(_)
            | Expr::ConstBlock(_)
            | Expr::CStr(_)
            | Expr::Path(_)
            | Expr::LayoutQuery { .. }
            | Expr::ZeroOf(_)
            | Expr::GenericPath { .. }
            | Expr::AtomicFence { .. }
            | Expr::Todo(_) => {}
            Expr::Unary { expr, .. }
            | Expr::Cast { expr, .. }
            | Expr::Ref { expr, .. }
            | Expr::AddrOf { expr, .. }
            | Expr::Transmute { expr, .. }
            | Expr::From { expr, .. } => expr.collect_calls(out),
            Expr::Block(block) | Expr::Unsafe(block) => {
                for stmt in &block.stmts {
                    stmt_collect_calls(stmt, out);
                }
                if let Some(tail) = &block.tail {
                    tail.collect_calls(out);
                }
            }
            Expr::CopyNonoverlapping { src, dst, .. } => {
                src.collect_calls(out);
                dst.collect_calls(out);
            }
            Expr::PtrCopy {
                src, dst, count, ..
            } => {
                src.collect_calls(out);
                dst.collect_calls(out);
                count.collect_calls(out);
            }
            Expr::WriteBytes { dst, val, count } => {
                dst.collect_calls(out);
                val.collect_calls(out);
                count.collect_calls(out);
            }
            Expr::AtomicRef { place, .. } | Expr::AtomicLoad { place, .. } => {
                if let Some(ptr) = place.ptr_expr() {
                    ptr.collect_calls(out);
                }
            }
            Expr::AtomicStore { place, value, .. }
            | Expr::AtomicFetch { place, value, .. }
            | Expr::AtomicSwap { place, value, .. } => {
                if let Some(ptr) = place.ptr_expr() {
                    ptr.collect_calls(out);
                }
                value.collect_calls(out);
            }
            Expr::AtomicNew { value, .. } => value.collect_calls(out),
            Expr::AtomicCompareExchange {
                place,
                expected,
                desired,
                ..
            } => {
                if let Some(ptr) = place.ptr_expr() {
                    ptr.collect_calls(out);
                }
                expected.collect_calls(out);
                desired.collect_calls(out);
            }
            Expr::Binary { lhs, rhs, .. } => {
                lhs.collect_calls(out);
                rhs.collect_calls(out);
            }
            Expr::Range { start, end } => {
                start.collect_calls(out);
                end.collect_calls(out);
            }
            Expr::Let { expr, .. } => expr.collect_calls(out),
            Expr::Call { func, args, .. } => {
                func.collect_calls(out);
                for arg in args {
                    arg.collect_calls(out);
                }
            }
            Expr::MethodCall { recv, args, .. } | Expr::MethodCallGeneric { recv, args, .. } => {
                recv.collect_calls(out);
                for arg in args {
                    arg.collect_calls(out);
                }
            }
            Expr::Field { base, .. } | Expr::TupleField { base, .. } => base.collect_calls(out),
            Expr::ArrayPtr { array, .. } => array.collect_calls(out),
            Expr::Index { base, index } => {
                base.collect_calls(out);
                index.collect_calls(out);
            }
            Expr::StructLit { fields, base, .. } => {
                for (_, value) in fields {
                    value.collect_calls(out);
                }
                if let Some(base) = base {
                    base.collect_calls(out);
                }
            }
            Expr::TupleStructLit { fields, .. } | Expr::ArrayLit(fields) | Expr::VecLit(fields) => {
                for elem in fields {
                    elem.collect_calls(out);
                }
            }
            Expr::ArrayRepeat { elem, .. } => elem.collect_calls(out),
            Expr::VecRepeat { elem, len } => {
                elem.collect_calls(out);
                len.collect_calls(out);
            }
            Expr::Closure { body, .. } => body.collect_calls(out),
            Expr::Macro { args, .. } => {
                for arg in args {
                    arg.collect_calls(out);
                }
            }
            Expr::Match { expr, arms } => {
                expr.collect_calls(out);
                for arm in arms {
                    arm.value.collect_calls(out);
                }
            }
            Expr::If {
                cond,
                then_expr,
                else_expr,
            } => {
                cond.collect_calls(out);
                then_expr.collect_calls(out);
                else_expr.collect_calls(out);
            }
        }
    }

    pub fn substitute_var(&mut self, name: &str, replacement: &Expr) -> bool {
        match self {
            Expr::Var { name: v, .. } if v.as_str() == name => {
                *self = replacement.clone();
                true
            }
            Expr::Value(_)
            | Expr::Str(_)
            | Expr::MacroName(_)
            | Expr::MacroType(_)
            | Expr::HexFloat(_)
            | Expr::ByteStr(_)
            | Expr::ConstBlock(_)
            | Expr::CStr(_)
            | Expr::Var { .. }
            | Expr::Path(_)
            | Expr::LayoutQuery { .. }
            | Expr::ZeroOf(_)
            | Expr::GenericPath { .. } => false,
            Expr::Unary { expr, .. }
            | Expr::Cast { expr, .. }
            | Expr::Ref { expr, .. }
            | Expr::AddrOf { expr, .. }
            | Expr::Transmute { expr, .. }
            | Expr::From { expr, .. } => expr.substitute_var(name, replacement),
            Expr::Block(block) | Expr::Unsafe(block) => {
                let mut changed = false;
                for stmt in &mut block.stmts {
                    changed |= stmt_substitute_var(stmt, name, replacement);
                }
                if let Some(tail) = &mut block.tail {
                    changed |= tail.substitute_var(name, replacement);
                }
                changed
            }
            Expr::CopyNonoverlapping { src, dst, .. } => {
                let s = src.substitute_var(name, replacement);
                let d = dst.substitute_var(name, replacement);
                s || d
            }
            Expr::PtrCopy {
                src, dst, count, ..
            } => {
                let s = src.substitute_var(name, replacement);
                let d = dst.substitute_var(name, replacement);
                let c = count.substitute_var(name, replacement);
                s || d || c
            }
            Expr::WriteBytes { dst, val, count } => {
                let d = dst.substitute_var(name, replacement);
                let v = val.substitute_var(name, replacement);
                let c = count.substitute_var(name, replacement);
                d || v || c
            }
            Expr::AtomicFence { .. } | Expr::Todo(_) => false,
            Expr::AtomicRef { place, .. } | Expr::AtomicLoad { place, .. } => place
                .ptr_expr_mut()
                .is_some_and(|ptr| ptr.substitute_var(name, replacement)),
            Expr::AtomicStore { place, value, .. }
            | Expr::AtomicFetch { place, value, .. }
            | Expr::AtomicSwap { place, value, .. } => {
                let p = place
                    .ptr_expr_mut()
                    .is_some_and(|ptr| ptr.substitute_var(name, replacement));
                let v = value.substitute_var(name, replacement);
                p || v
            }
            Expr::AtomicNew { value, .. } => value.substitute_var(name, replacement),
            Expr::AtomicCompareExchange {
                place,
                expected,
                desired,
                ..
            } => {
                let p = place
                    .ptr_expr_mut()
                    .is_some_and(|ptr| ptr.substitute_var(name, replacement));
                let e = expected.substitute_var(name, replacement);
                let d = desired.substitute_var(name, replacement);
                p || e || d
            }
            Expr::Binary { lhs, rhs, .. } => {
                let l = lhs.substitute_var(name, replacement);
                let r = rhs.substitute_var(name, replacement);
                l || r
            }
            Expr::Range { start, end } => {
                let s = start.substitute_var(name, replacement);
                let e = end.substitute_var(name, replacement);
                s || e
            }
            Expr::Let { expr, .. } => expr.substitute_var(name, replacement),
            Expr::Call { func, args, .. } => {
                let mut changed = func.substitute_var(name, replacement);
                for arg in args {
                    changed |= arg.substitute_var(name, replacement);
                }
                changed
            }
            Expr::MethodCall { recv, args, .. } => {
                let mut changed = recv.substitute_var(name, replacement);
                for arg in args {
                    changed |= arg.substitute_var(name, replacement);
                }
                changed
            }
            Expr::MethodCallGeneric { recv, args, .. } => {
                let mut changed = recv.substitute_var(name, replacement);
                for arg in args {
                    changed |= arg.substitute_var(name, replacement);
                }
                changed
            }
            Expr::Field { base, .. } | Expr::TupleField { base, .. } => {
                base.substitute_var(name, replacement)
            }
            Expr::ArrayPtr { array, .. } => array.substitute_var(name, replacement),
            Expr::Index { base, index } => {
                let b = base.substitute_var(name, replacement);
                let i = index.substitute_var(name, replacement);
                b || i
            }
            Expr::StructLit { fields, base, .. } => {
                let mut changed = false;
                for (_, value) in fields {
                    changed |= value.substitute_var(name, replacement);
                }
                if let Some(base) = base {
                    changed |= base.substitute_var(name, replacement);
                }
                changed
            }
            Expr::TupleStructLit { fields, .. } => {
                let mut changed = false;
                for value in fields {
                    changed |= value.substitute_var(name, replacement);
                }
                changed
            }
            Expr::ArrayLit(elems) => {
                let mut changed = false;
                for elem in elems {
                    changed |= elem.substitute_var(name, replacement);
                }
                changed
            }
            Expr::ArrayRepeat { elem, .. } => elem.substitute_var(name, replacement),
            Expr::VecLit(elems) => {
                let mut changed = false;
                for elem in elems {
                    changed |= elem.substitute_var(name, replacement);
                }
                changed
            }
            Expr::VecRepeat { elem, len } => {
                let e = elem.substitute_var(name, replacement);
                let l = len.substitute_var(name, replacement);
                e || l
            }
            Expr::Closure { params, body } => {
                if params.iter().any(|p| p.as_str() == name) {
                    false
                } else {
                    body.substitute_var(name, replacement)
                }
            }
            Expr::Macro { args, .. } => {
                let mut changed = false;
                for arg in args {
                    changed |= arg.substitute_var(name, replacement);
                }
                changed
            }
            Expr::Match { expr, arms } => {
                let mut changed = expr.substitute_var(name, replacement);
                for arm in arms {
                    changed |= arm.value.substitute_var(name, replacement);
                }
                changed
            }
            Expr::If {
                cond,
                then_expr,
                else_expr,
            } => {
                let c = cond.substitute_var(name, replacement);
                let t = !cond.let_binds(name) && then_expr.substitute_var(name, replacement);
                let e = else_expr.substitute_var(name, replacement);
                c || t || e
            }
        }
    }

    pub fn is_let_condition(&self) -> bool {
        match self {
            Expr::Let { .. } => true,
            Expr::Binary {
                op: BinOp::And,
                lhs,
                rhs,
            } => lhs.is_let_condition() || rhs.is_let_condition(),
            _ => false,
        }
    }

    pub fn let_binds(&self, name: &str) -> bool {
        match self {
            Expr::Let { pattern, .. } => pattern.binds(name),
            Expr::Binary {
                op: BinOp::And,
                lhs,
                rhs,
            } => lhs.let_binds(name) || rhs.let_binds(name),
            _ => false,
        }
    }
}

impl Pattern {
    pub fn binds(&self, name: &str) -> bool {
        match self {
            Pattern::Binding(bound) | Pattern::Guarded { bind: bound, .. } => {
                bound.as_str() == name
            }
            Pattern::TupleStruct { fields, .. } | Pattern::Or(fields) => {
                fields.iter().any(|field| field.binds(name))
            }
            Pattern::Wildcard
            | Pattern::Const(_)
            | Pattern::I64(_)
            | Pattern::Int(_)
            | Pattern::InclusiveRange { .. } => false,
        }
    }

    pub fn bound_name(&self) -> Option<Ident> {
        match self {
            Pattern::Binding(bound) => Some(*bound),
            Pattern::TupleStruct { fields, .. } => match fields.as_slice() {
                [field] => field.bound_name(),
                _ => None,
            },
            _ => None,
        }
    }
}

fn stmt_reads_var(stmt: &Stmt, name: &str) -> bool {
    match stmt {
        Stmt::Cfg { .. } => unreachable!("only the project merge gates statements"),
        Stmt::Comment(_) => false,
        Stmt::Let {
            init: Some(expr), ..
        } => expr.reads_var(name),
        Stmt::Let { init: None, .. } => false,
        Stmt::LetElse {
            init, else_body, ..
        } => init.reads_var(name) || else_body.iter().any(|stmt| stmt_reads_var(stmt, name)),
        Stmt::LetIf {
            cond,
            then_body,
            then_value,
            else_body,
            else_value,
            ..
        } => {
            cond.reads_var(name)
                || then_body.iter().any(|stmt| stmt_reads_var(stmt, name))
                || then_value.reads_var(name)
                || else_body.iter().any(|stmt| stmt_reads_var(stmt, name))
                || else_value.reads_var(name)
        }
        Stmt::Assign { target, value } | Stmt::CompoundAssign { target, value, .. } => {
            target.reads_var(name) || value.reads_var(name)
        }
        Stmt::InlineAsm(asm) => {
            let mut found = false;
            for operand in &asm.operands {
                operand.visit_exprs(&mut |expr| {
                    found |= expr.reads_var(name);
                });
            }
            found
        }
        Stmt::Expr(expr) | Stmt::Return(Some(expr)) => expr.reads_var(name),
        Stmt::Return(None) | Stmt::Break(_) | Stmt::Continue(_) => false,
        Stmt::For {
            iter, body, pat, ..
        } => {
            (pat != name && iter.reads_var(name))
                || (pat != name && body.iter().any(|stmt| stmt_reads_var(stmt, name)))
        }
        Stmt::Scope { body, .. } | Stmt::LabeledBlock { body, .. } | Stmt::Loop { body, .. } => {
            body.iter().any(|stmt| stmt_reads_var(stmt, name))
        }
        Stmt::Unsafe { body } => {
            body.stmts.iter().any(|stmt| stmt_reads_var(stmt, name))
                || body.tail.as_ref().is_some_and(|tail| tail.reads_var(name))
        }
        Stmt::If {
            cond,
            then_body,
            else_body,
        } => {
            cond.reads_var(name)
                || then_body
                    .iter()
                    .chain(else_body.iter())
                    .any(|stmt| stmt_reads_var(stmt, name))
        }
        Stmt::Match { expr, arms } => {
            expr.reads_var(name)
                || arms.iter().any(|arm| {
                    matches!(&arm.pattern, Pattern::Guarded { cond, .. } if cond.reads_var(name))
                        || arm.body.iter().any(|stmt| stmt_reads_var(stmt, name))
                })
        }
        Stmt::While { cond, body, .. } => {
            cond.reads_var(name)
                || body.stmts.iter().any(|stmt| stmt_reads_var(stmt, name))
                || body.tail.as_ref().is_some_and(|tail| tail.reads_var(name))
        }
        Stmt::Block(body) => {
            body.stmts.iter().any(|stmt| stmt_reads_var(stmt, name))
                || body.tail.as_ref().is_some_and(|tail| tail.reads_var(name))
        }
    }
}

fn stmt_collect_offset_calls<'a>(stmt: &'a Stmt, out: &mut Vec<(&'a Ident, &'a str, &'a Expr)>) {
    match stmt {
        Stmt::Cfg { .. } => unreachable!("only the project merge gates statements"),
        Stmt::Comment(_) => {}
        Stmt::Let {
            init: Some(expr), ..
        } => expr.collect_offset_calls(out),
        Stmt::Let { init: None, .. } => {}
        Stmt::LetElse {
            init, else_body, ..
        } => {
            init.collect_offset_calls(out);
            for stmt in else_body {
                stmt_collect_offset_calls(stmt, out);
            }
        }
        Stmt::LetIf {
            cond,
            then_body,
            then_value,
            else_body,
            else_value,
            ..
        } => {
            cond.collect_offset_calls(out);
            for stmt in then_body {
                stmt_collect_offset_calls(stmt, out);
            }
            then_value.collect_offset_calls(out);
            for stmt in else_body {
                stmt_collect_offset_calls(stmt, out);
            }
            else_value.collect_offset_calls(out);
        }
        Stmt::Assign { target, value } | Stmt::CompoundAssign { target, value, .. } => {
            target.collect_offset_calls(out);
            value.collect_offset_calls(out);
        }
        Stmt::InlineAsm(_) => {}
        Stmt::Expr(expr) | Stmt::Return(Some(expr)) => expr.collect_offset_calls(out),
        Stmt::Return(None) | Stmt::Break(_) | Stmt::Continue(_) => {}
        Stmt::For { iter, body, .. } => {
            iter.collect_offset_calls(out);
            for stmt in body {
                stmt_collect_offset_calls(stmt, out);
            }
        }
        Stmt::Scope { body, .. } | Stmt::LabeledBlock { body, .. } | Stmt::Loop { body, .. } => {
            for stmt in body {
                stmt_collect_offset_calls(stmt, out);
            }
        }
        Stmt::Unsafe { body } => {
            for stmt in &body.stmts {
                stmt_collect_offset_calls(stmt, out);
            }
            if let Some(tail) = &body.tail {
                tail.collect_offset_calls(out);
            }
        }
        Stmt::If {
            cond,
            then_body,
            else_body,
        } => {
            cond.collect_offset_calls(out);
            for stmt in then_body.iter().chain(else_body.iter()) {
                stmt_collect_offset_calls(stmt, out);
            }
        }
        Stmt::Match { expr, arms } => {
            expr.collect_offset_calls(out);
            for arm in arms {
                if let Pattern::Guarded { cond, .. } = &arm.pattern {
                    cond.collect_offset_calls(out);
                }
                for stmt in &arm.body {
                    stmt_collect_offset_calls(stmt, out);
                }
            }
        }
        Stmt::While { cond, body, .. } => {
            cond.collect_offset_calls(out);
            for stmt in &body.stmts {
                stmt_collect_offset_calls(stmt, out);
            }
            if let Some(tail) = &body.tail {
                tail.collect_offset_calls(out);
            }
        }
        Stmt::Block(body) => {
            for stmt in &body.stmts {
                stmt_collect_offset_calls(stmt, out);
            }
            if let Some(tail) = &body.tail {
                tail.collect_offset_calls(out);
            }
        }
    }
}

fn stmt_collect_calls<'a>(stmt: &'a Stmt, out: &mut Vec<(&'a Ident, &'a [Expr])>) {
    match stmt {
        Stmt::Cfg { .. } => unreachable!("only the project merge gates statements"),
        Stmt::Comment(_) => {}
        Stmt::Let {
            init: Some(expr), ..
        } => expr.collect_calls(out),
        Stmt::Let { init: None, .. } => {}
        Stmt::LetElse {
            init, else_body, ..
        } => {
            init.collect_calls(out);
            for stmt in else_body {
                stmt_collect_calls(stmt, out);
            }
        }
        Stmt::LetIf {
            cond,
            then_body,
            then_value,
            else_body,
            else_value,
            ..
        } => {
            cond.collect_calls(out);
            for stmt in then_body {
                stmt_collect_calls(stmt, out);
            }
            then_value.collect_calls(out);
            for stmt in else_body {
                stmt_collect_calls(stmt, out);
            }
            else_value.collect_calls(out);
        }
        Stmt::Assign { target, value } | Stmt::CompoundAssign { target, value, .. } => {
            target.collect_calls(out);
            value.collect_calls(out);
        }
        Stmt::InlineAsm(_) => {}
        Stmt::Expr(expr) | Stmt::Return(Some(expr)) => expr.collect_calls(out),
        Stmt::Return(None) | Stmt::Break(_) | Stmt::Continue(_) => {}
        Stmt::For { iter, body, .. } => {
            iter.collect_calls(out);
            for stmt in body {
                stmt_collect_calls(stmt, out);
            }
        }
        Stmt::Scope { body, .. } | Stmt::LabeledBlock { body, .. } | Stmt::Loop { body, .. } => {
            for stmt in body {
                stmt_collect_calls(stmt, out);
            }
        }
        Stmt::Unsafe { body } => {
            for stmt in &body.stmts {
                stmt_collect_calls(stmt, out);
            }
            if let Some(tail) = &body.tail {
                tail.collect_calls(out);
            }
        }
        Stmt::If {
            cond,
            then_body,
            else_body,
        } => {
            cond.collect_calls(out);
            for stmt in then_body.iter().chain(else_body.iter()) {
                stmt_collect_calls(stmt, out);
            }
        }
        Stmt::Match { expr, arms } => {
            expr.collect_calls(out);
            for arm in arms {
                if let Pattern::Guarded { cond, .. } = &arm.pattern {
                    cond.collect_calls(out);
                }
                for stmt in &arm.body {
                    stmt_collect_calls(stmt, out);
                }
            }
        }
        Stmt::While { cond, body, .. } => {
            cond.collect_calls(out);
            for stmt in &body.stmts {
                stmt_collect_calls(stmt, out);
            }
            if let Some(tail) = &body.tail {
                tail.collect_calls(out);
            }
        }
        Stmt::Block(body) => {
            for stmt in &body.stmts {
                stmt_collect_calls(stmt, out);
            }
            if let Some(tail) = &body.tail {
                tail.collect_calls(out);
            }
        }
    }
}

fn stmt_collect_vars(stmt: &Stmt, out: &mut Vec<Ident>) {
    match stmt {
        Stmt::Cfg { .. } => unreachable!("only the project merge gates statements"),
        Stmt::Comment(_) => {}
        Stmt::Let {
            init: Some(expr), ..
        } => expr.collect_vars(out),
        Stmt::Let { init: None, .. } => {}
        Stmt::LetElse {
            init, else_body, ..
        } => {
            init.collect_vars(out);
            for stmt in else_body {
                stmt_collect_vars(stmt, out);
            }
        }
        Stmt::LetIf {
            cond,
            then_body,
            then_value,
            else_body,
            else_value,
            ..
        } => {
            cond.collect_vars(out);
            for stmt in then_body {
                stmt_collect_vars(stmt, out);
            }
            then_value.collect_vars(out);
            for stmt in else_body {
                stmt_collect_vars(stmt, out);
            }
            else_value.collect_vars(out);
        }
        Stmt::Assign { target, value } | Stmt::CompoundAssign { target, value, .. } => {
            target.collect_vars(out);
            value.collect_vars(out);
        }
        Stmt::InlineAsm(asm) => {
            for operand in &asm.operands {
                operand.visit_exprs(&mut |expr| expr.collect_vars(out));
            }
        }
        Stmt::Expr(expr) | Stmt::Return(Some(expr)) => expr.collect_vars(out),
        Stmt::Return(None) | Stmt::Break(_) | Stmt::Continue(_) => {}
        Stmt::For {
            iter, body, pat, ..
        } => {
            iter.collect_vars(out);
            let mut inner = Vec::new();
            for stmt in body {
                stmt_collect_vars(stmt, &mut inner);
            }
            out.extend(inner.into_iter().filter(|v| v.as_str() != pat.as_str()));
        }
        Stmt::Scope { body, .. } | Stmt::LabeledBlock { body, .. } | Stmt::Loop { body, .. } => {
            for stmt in body {
                stmt_collect_vars(stmt, out);
            }
        }
        Stmt::Unsafe { body } => {
            for stmt in &body.stmts {
                stmt_collect_vars(stmt, out);
            }
            if let Some(tail) = &body.tail {
                tail.collect_vars(out);
            }
        }
        Stmt::If {
            cond,
            then_body,
            else_body,
        } => {
            cond.collect_vars(out);
            for stmt in then_body.iter().chain(else_body.iter()) {
                stmt_collect_vars(stmt, out);
            }
        }
        Stmt::Match { expr, arms } => {
            expr.collect_vars(out);
            for arm in arms {
                if let Pattern::Guarded { cond, .. } = &arm.pattern {
                    cond.collect_vars(out);
                }
                for stmt in &arm.body {
                    stmt_collect_vars(stmt, out);
                }
            }
        }
        Stmt::While { cond, body, .. } => {
            cond.collect_vars(out);
            for stmt in &body.stmts {
                stmt_collect_vars(stmt, out);
            }
            if let Some(tail) = &body.tail {
                tail.collect_vars(out);
            }
        }
        Stmt::Block(body) => {
            for stmt in &body.stmts {
                stmt_collect_vars(stmt, out);
            }
            if let Some(tail) = &body.tail {
                tail.collect_vars(out);
            }
        }
    }
}

fn stmt_substitute_var(stmt: &mut Stmt, name: &str, replacement: &Expr) -> bool {
    match stmt {
        Stmt::Cfg { .. } => unreachable!("only the project merge gates statements"),
        Stmt::Comment(_) => false,
        Stmt::Let {
            init: Some(expr), ..
        } => expr.substitute_var(name, replacement),
        Stmt::Let { init: None, .. } => false,
        Stmt::LetElse {
            init, else_body, ..
        } => {
            let mut changed = init.substitute_var(name, replacement);
            for stmt in else_body {
                changed |= stmt_substitute_var(stmt, name, replacement);
            }
            changed
        }
        Stmt::LetIf {
            cond,
            then_body,
            then_value,
            else_body,
            else_value,
            ..
        } => {
            let mut changed = cond.substitute_var(name, replacement);
            for stmt in then_body.iter_mut().chain(else_body.iter_mut()) {
                changed |= stmt_substitute_var(stmt, name, replacement);
            }
            changed |= then_value.substitute_var(name, replacement);
            changed |= else_value.substitute_var(name, replacement);
            changed
        }
        Stmt::Assign { target, value } | Stmt::CompoundAssign { target, value, .. } => {
            let t = target.substitute_var(name, replacement);
            let v = value.substitute_var(name, replacement);
            t || v
        }
        Stmt::InlineAsm(asm) => {
            let mut changed = false;
            for operand in &mut asm.operands {
                operand.visit_exprs_mut(&mut |expr| {
                    changed |= expr.substitute_var(name, replacement);
                });
            }
            changed
        }
        Stmt::Expr(expr) | Stmt::Return(Some(expr)) => expr.substitute_var(name, replacement),
        Stmt::Return(None) | Stmt::Break(_) | Stmt::Continue(_) => false,
        Stmt::For {
            iter, body, pat, ..
        } => {
            let mut changed = if pat == name {
                false
            } else {
                iter.substitute_var(name, replacement)
            };
            if pat != name {
                for stmt in body {
                    changed |= stmt_substitute_var(stmt, name, replacement);
                }
            }
            changed
        }
        Stmt::Scope { body, .. } | Stmt::LabeledBlock { body, .. } => {
            let mut changed = false;
            for stmt in body {
                changed |= stmt_substitute_var(stmt, name, replacement);
            }
            changed
        }
        Stmt::Unsafe { body } => {
            let mut changed = false;
            for stmt in &mut body.stmts {
                changed |= stmt_substitute_var(stmt, name, replacement);
            }
            if let Some(tail) = &mut body.tail {
                changed |= tail.substitute_var(name, replacement);
            }
            changed
        }
        Stmt::If {
            cond,
            then_body,
            else_body,
        } => {
            let mut changed = cond.substitute_var(name, replacement);
            let shadowed = cond.let_binds(name);
            for stmt in then_body
                .iter_mut()
                .filter(|_| !shadowed)
                .chain(else_body.iter_mut())
            {
                changed |= stmt_substitute_var(stmt, name, replacement);
            }
            changed
        }
        Stmt::Loop { body, .. } => {
            let mut changed = false;
            for stmt in body {
                changed |= stmt_substitute_var(stmt, name, replacement);
            }
            changed
        }
        Stmt::Match { expr, arms } => {
            let mut changed = expr.substitute_var(name, replacement);
            for arm in arms {
                for stmt in &mut arm.body {
                    changed |= stmt_substitute_var(stmt, name, replacement);
                }
            }
            changed
        }
        Stmt::While { cond, body, .. } => {
            let mut changed = cond.substitute_var(name, replacement);
            for stmt in &mut body.stmts {
                changed |= stmt_substitute_var(stmt, name, replacement);
            }
            if let Some(tail) = &mut body.tail {
                changed |= tail.substitute_var(name, replacement);
            }
            changed
        }
        Stmt::Block(body) => {
            let mut changed = false;
            for stmt in &mut body.stmts {
                changed |= stmt_substitute_var(stmt, name, replacement);
            }
            if let Some(tail) = &mut body.tail {
                changed |= tail.substitute_var(name, replacement);
            }
            changed
        }
    }
}

impl Type {
    pub fn is_unit(&self) -> bool {
        matches!(self, Type::Unit)
    }

    pub fn aligned_inner(&self) -> Option<&Type> {
        match self {
            Type::Generic { name, args } if name == "aligned::Aligned" && args.len() == 2 => {
                args.get(1)
            }
            _ => None,
        }
    }

    pub fn peel_aligned(&self) -> &Type {
        self.aligned_inner().unwrap_or(self)
    }

    pub fn same_resolved(&self, other: &Type) -> bool {
        match (self, other) {
            (Type::Prim(left), Type::Prim(right)) => left.resolved() == right.resolved(),
            (
                Type::Ptr { mutable, inner },
                Type::Ptr {
                    mutable: other_mutable,
                    inner: other_inner,
                },
            ) => mutable == other_mutable && inner.same_resolved(other_inner),
            (
                Type::Array { elem, len },
                Type::Array {
                    elem: other_elem,
                    len: other_len,
                },
            ) => len == other_len && elem.same_resolved(other_elem),
            _ => self == other,
        }
    }

    pub fn render(&self) -> String {
        crate::backend::codegen::type_to_string(self)
    }

    pub fn parse(s: &str) -> Type {
        let s = s.trim();
        if let Some(rest) = s.strip_prefix("*mut ") {
            return Type::Ptr {
                mutable: true,
                inner: Box::new(Type::parse(rest)),
            };
        }
        if let Some(rest) = s.strip_prefix("*const ") {
            return Type::Ptr {
                mutable: false,
                inner: Box::new(Type::parse(rest)),
            };
        }
        if let Some(rest) = s.strip_prefix("&mut ") {
            return Type::Ref {
                mutable: true,
                inner: Box::new(Type::parse(rest)),
            };
        }
        if let Some(rest) = s.strip_prefix('&') {
            return Type::Ref {
                mutable: false,
                inner: Box::new(Type::parse(rest)),
            };
        }
        if let Some(rest) = s.strip_prefix('[').and_then(|s| s.strip_suffix(']'))
            && let Some((elem, len)) = rest.rsplit_once(';')
            && let Ok(len) = len.trim().parse()
        {
            return Type::Array {
                elem: Box::new(Type::parse(elem.trim())),
                len,
            };
        }
        if let Some(rest) = s.strip_prefix('[').and_then(|s| s.strip_suffix(']')) {
            return Type::Slice(Box::new(Type::parse(rest)));
        }
        if s == "()" {
            return Type::Unit;
        }
        if matches!(s, "core::ffi::VaList<'_>" | "core::ffi::VaList<'static>") {
            return Type::VaList;
        }
        if s == "str" {
            return Type::Str;
        }
        match Prim::parse(s) {
            Some(p) => Type::Prim(p),
            None => Type::Custom(s.to_string()),
        }
    }
}
