use super::ctype::convert::ConversionContext;
use super::ctype::{CTypeKind, FloatKind, IntRank, IntegerKind, QualType, Qualifiers};
use super::numeric::ResolveError;
use super::types::{Elaborator, TypeResolver};
use crate::ast::{Expr, ExprKind};
use crate::compiler_args::{CompilerFlavor, LanguageStandard};
use crate::diagnostics::Warning;
use crate::dialect::Dialect;
use crate::ir::{
    ArithOp, BindingId, CompareOp, FloatClassTest, Linkage, MemoryEffects, PointerSpace,
    SehIntrinsic,
};
use crate::target_info::{TargetFamily, TargetInfo};

pub(super) fn is_foldable_builtin(name: &str) -> bool {
    FOLDABLE_BUILTINS.binary_search(&name).is_ok()
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum BitBuiltin {
    Clz,
    Ctz,
    Popcount,
    Parity,
    Ffs,
    Clrsb,
    Bswap,
    Bitreverse,
    RotateLeft,
    RotateRight,
    Stdc(StdcBit),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum StdcBit {
    LeadingZeros,
    LeadingOnes,
    TrailingZeros,
    TrailingOnes,
    FirstLeadingZero,
    FirstLeadingOne,
    FirstTrailingZero,
    FirstTrailingOne,
    CountZeros,
    CountOnes,
    HasSingleBit,
    BitWidth,
    BitFloor,
    BitCeil,
}

impl StdcBit {
    fn of_name(name: &str) -> Option<Self> {
        Some(match name.strip_prefix("__builtin_stdc_")? {
            "leading_zeros" => Self::LeadingZeros,
            "leading_ones" => Self::LeadingOnes,
            "trailing_zeros" => Self::TrailingZeros,
            "trailing_ones" => Self::TrailingOnes,
            "first_leading_zero" => Self::FirstLeadingZero,
            "first_leading_one" => Self::FirstLeadingOne,
            "first_trailing_zero" => Self::FirstTrailingZero,
            "first_trailing_one" => Self::FirstTrailingOne,
            "count_zeros" => Self::CountZeros,
            "count_ones" => Self::CountOnes,
            "has_single_bit" => Self::HasSingleBit,
            "bit_width" => Self::BitWidth,
            "bit_floor" => Self::BitFloor,
            "bit_ceil" => Self::BitCeil,
            _ => return None,
        })
    }

    fn of_record(record: &str) -> Option<Self> {
        Some(match record {
            "StdcLeadingZeros" => Self::LeadingZeros,
            "StdcLeadingOnes" => Self::LeadingOnes,
            "StdcTrailingZeros" => Self::TrailingZeros,
            "StdcTrailingOnes" => Self::TrailingOnes,
            "StdcFirstLeadingZero" => Self::FirstLeadingZero,
            "StdcFirstLeadingOne" => Self::FirstLeadingOne,
            "StdcFirstTrailingZero" => Self::FirstTrailingZero,
            "StdcFirstTrailingOne" => Self::FirstTrailingOne,
            "StdcCountZeros" => Self::CountZeros,
            "StdcCountOnes" => Self::CountOnes,
            "StdcHasSingleBit" => Self::HasSingleBit,
            "StdcBitWidth" => Self::BitWidth,
            "StdcBitFloor" => Self::BitFloor,
            "StdcBitCeil" => Self::BitCeil,
            _ => return None,
        })
    }
}

impl BitBuiltin {
    pub(super) fn of_call<'e>(callee: &Expr, arguments: &'e [Expr]) -> Option<(Self, &'e [Expr])> {
        let ExprKind::Identifier(name) = &callee.value else {
            return None;
        };
        let builtin = match name.as_str() {
            "__builtin_clz" | "__builtin_clzl" | "__builtin_clzll" | "__builtin_clzs"
            | "__builtin_clzg" => Self::Clz,
            "__builtin_ctz" | "__builtin_ctzl" | "__builtin_ctzll" | "__builtin_ctzs"
            | "__builtin_ctzg" => Self::Ctz,
            "__builtin_popcount"
            | "__builtin_popcountl"
            | "__builtin_popcountll"
            | "__builtin_popcountg" => Self::Popcount,
            "__builtin_parity" | "__builtin_parityl" | "__builtin_parityll"
            | "__builtin_parityg" => Self::Parity,
            "__builtin_ffs" | "__builtin_ffsl" | "__builtin_ffsll" => Self::Ffs,
            "__builtin_clrsb" | "__builtin_clrsbl" | "__builtin_clrsbll" | "__builtin_clrsbg" => {
                Self::Clrsb
            }
            "__builtin_bswap16" | "__builtin_bswap32" | "__builtin_bswap64" => Self::Bswap,
            "__builtin_bitreverse8"
            | "__builtin_bitreverse16"
            | "__builtin_bitreverse32"
            | "__builtin_bitreverse64" => Self::Bitreverse,
            "__builtin_stdc_rotate_left" => Self::RotateLeft,
            "__builtin_stdc_rotate_right" => Self::RotateRight,
            _ => Self::Stdc(StdcBit::of_name(name)?),
        };
        let generic = name.ends_with('g');
        if matches!(builtin, Self::RotateLeft | Self::RotateRight) {
            return (arguments.len() == 2).then_some((builtin, arguments));
        }
        match arguments.len() {
            1 => Some((builtin, arguments)),
            2 if generic && matches!(builtin, Self::Clz | Self::Ctz) => Some((builtin, arguments)),
            _ => None,
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ConstantBuiltin {
    Abs,
    ElementwiseBitreverse,
    Expect,
    Strlen,
    Strcmp,
    Memcmp,
    Fabs,
    Copysign,
    Fmax,
    Fmin,
}

pub(super) fn narrow_literal(argument: &Expr) -> Option<&crate::const_expr::StringLiteral> {
    use crate::const_expr::Encoding;
    match &super::openmp::unparenthesized(argument).value {
        ExprKind::StringLiteral(literal)
            if matches!(literal.encoding, Encoding::Plain | Encoding::Utf8) =>
        {
            Some(literal)
        }
        _ => None,
    }
}

impl ConstantBuiltin {
    pub(super) fn of_call<'e>(callee: &Expr, arguments: &'e [Expr]) -> Option<(Self, &'e [Expr])> {
        let ExprKind::Identifier(name) = &callee.value else {
            return None;
        };
        Self::of_name(name)
            .filter(|&(_, arity)| arguments.len() == arity)
            .map(|(builtin, _)| (builtin, arguments))
    }

    fn of_name(name: &str) -> Option<(Self, usize)> {
        Some(match name {
            "__builtin_abs" | "__builtin_labs" | "__builtin_llabs" => (Self::Abs, 1),
            "__builtin_elementwise_bitreverse" => (Self::ElementwiseBitreverse, 1),
            "__builtin_expect" => (Self::Expect, 2),
            "__builtin_expect_with_probability" => (Self::Expect, 3),
            "__builtin_strlen" => (Self::Strlen, 1),
            "__builtin_strcmp" => (Self::Strcmp, 2),
            "__builtin_memcmp" => (Self::Memcmp, 3),
            "__builtin_fabs" | "__builtin_fabsf" | "__builtin_fabsl" => (Self::Fabs, 1),
            "__builtin_copysign" | "__builtin_copysignf" | "__builtin_copysignl" => {
                (Self::Copysign, 2)
            }
            "__builtin_fmax" | "__builtin_fmaxf" | "__builtin_fmaxl" => (Self::Fmax, 2),
            "__builtin_fmin" | "__builtin_fminf" | "__builtin_fminl" => (Self::Fmin, 2),
            _ => return None,
        })
    }

    pub(super) fn strings(self) -> bool {
        matches!(self, Self::Strlen | Self::Strcmp | Self::Memcmp)
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum ClangBuiltinKind {
    Builtin,
    Atomic,
    Language,
    Library,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u32)]
pub(super) enum BuiltinAttribute {
    Callback = 0,
    Const = 1,
    ConstIgnoringErrnoAndExceptions = 2,
    ConstIgnoringExceptions = 3,
    Consteval = 4,
    Constexpr = 5,
    CustomTypeChecking = 6,
    FunctionWithBuiltinPrefix = 7,
    FunctionWithoutBuiltinPrefix = 8,
    IgnoreSignature = 9,
    NoReturn = 10,
    NoThrow = 11,
    NonNull = 12,
    PrintfFormat = 13,
    Pure = 14,
    RequireDeclaration = 15,
    RequiredVectorWidth = 16,
    ReturnsTwice = 17,
    RuntimeLibraryFunction = 18,
    ScanfFormat = 19,
    UnevaluatedArguments = 20,
    VPrintfFormat = 21,
    VScanfFormat = 22,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) struct BuiltinAttributes(pub u32);

impl BuiltinAttributes {
    pub const NONE: Self = Self(0);

    pub const fn has(self, attr: BuiltinAttribute) -> bool {
        (self.0 & (1 << (attr as u32))) != 0
    }
}

macro_rules! attrs {
    () => {
        BuiltinAttributes::NONE
    };
    ($($attr:ident),+ $(,)?) => {
        BuiltinAttributes(0 $(| (1 << (BuiltinAttribute::$attr as u32)))+)
    };
}

macro_rules! builtin {
    ($name:literal, $record:literal, $proto:expr, $kind:ident, $attrs:expr, $lang:expr, $header:expr, $features:expr) => {
        ClangBuiltin {
            name: $name,
            record: $record,
            prototype: $proto,
            kind: ClangBuiltinKind::$kind,
            attributes: $attrs,
            languages: $lang,
            header: $header,
            features: $features,
        }
    };
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum BuiltinLanguage {
    AllLanguages,
    AllGnuLanguages,
    AllMsLanguages,
    AllOclLanguages,
    C23Lang,
    C2yLang,
    CorLang,
    CudaLang,
    CxxLang,
    GccC11,
    GccC23,
    GccC2y,
    GccC94,
    GccC99,
    GccGnu,
    HlslLang,
    ObjcLang,
    OclDse,
    OclGas,
    OclPipe,
}

#[derive(Clone, Copy, Debug)]
pub(super) struct ClangBuiltin {
    pub name: &'static str,
    pub record: &'static str,
    pub prototype: Option<&'static str>,
    pub kind: ClangBuiltinKind,
    pub attributes: BuiltinAttributes,
    pub languages: Option<BuiltinLanguage>,
    pub header: Option<&'static str>,
    pub features: Option<&'static str>,
}

impl ClangBuiltin {
    pub(super) fn library_arity_mismatch(&self, argument_count: usize) -> Option<usize> {
        let prototype = self.prototype?;
        let (expected, variadic) = prototype_arity(prototype)?;
        (self.kind == ClangBuiltinKind::Library
            && !self.has(BuiltinAttribute::CustomTypeChecking)
            && (argument_count < expected || (!variadic && argument_count > expected)))
            .then_some(expected)
    }

    pub fn has(&self, attribute: BuiltinAttribute) -> bool {
        self.attributes.has(attribute)
    }

    fn is_microsoft_only(&self) -> bool {
        self.languages == Some(BuiltinLanguage::AllMsLanguages)
    }

    fn names_header_type(&self) -> bool {
        self.prototype.is_some_and(prototype_names_header_type)
    }

    pub fn declaration_metadata(&self) -> Vec<(String, String)> {
        let kind = match self.kind {
            ClangBuiltinKind::Builtin => "builtin",
            ClangBuiltinKind::Atomic => "atomic",
            ClangBuiltinKind::Language => "language",
            ClangBuiltinKind::Library => "library",
        };
        let mut metadata = vec![
            ("c_builtin".into(), self.name.into()),
            ("c_builtin_kind".into(), kind.into()),
        ];
        metadata.extend(
            self.header
                .map(|header| ("c_builtin_header".into(), header.into())),
        );
        metadata.extend(
            self.features
                .filter(|_| self.is_clang_entry())
                .map(|features| ("c_builtin_features".into(), features.into())),
        );
        metadata.extend(
            self.name
                .strip_prefix("__builtin_")
                .and_then(|library| {
                    registered_builtin(CLANG_BUILTINS, library)
                        .or_else(|| registered_builtin(GCC_BUILTINS, library))
                })
                .filter(|library| library.kind == ClangBuiltinKind::Library)
                .map(|library| ("c_builtin_library".into(), library.name.into())),
        );
        metadata
    }

    fn is_clang_entry(&self) -> bool {
        [
            CLANG_BUILTINS,
            CLANG_X86_BUILTINS,
            CLANG_X86_64_BUILTINS,
            CLANG_AARCH64_BUILTINS,
            CLANG_NEON_BUILTINS,
        ]
        .iter()
        .any(|table| table.as_ptr_range().contains(&std::ptr::from_ref(self)))
    }

    // cl.exe gives a bare `exit` or `toupper` declaration no builtin semantics.
    fn declaration_semantics(&self, flavor: CompilerFlavor) -> bool {
        !flavor.is_msvc() || self.kind != ClangBuiltinKind::Library
    }

    pub fn noreturn(&self, flavor: CompilerFlavor) -> bool {
        self.declaration_semantics(flavor) && self.has(BuiltinAttribute::NoReturn)
    }

    pub fn memory_effects(&self, flavor: CompilerFlavor) -> Option<MemoryEffects> {
        if !self.declaration_semantics(flavor) {
            None
        } else if self.has(BuiltinAttribute::Const) {
            Some(MemoryEffects::None)
        } else if self.has(BuiltinAttribute::Pure) {
            Some(MemoryEffects::Read)
        } else {
            None
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum CustomBuiltin {
    Overflow(ArithOp),
    OverflowDiscard(ArithOp),
    FloatClass(FloatClassTest),
    QuietCompare(CompareOp),
    LessGreater,
    Unordered,
    InfSign,
    Complex,
    AddressOf,
    ClassifyType,
    ClearPadding,
    FloatClassify,
    GccShuffle,
    Seh(SehIntrinsic),
    MsVaStart,
    Noop,
    Align(AlignBuiltin),
    NontemporalLoad,
    NontemporalStore,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum AlignBuiltin {
    Up,
    Down,
    IsAligned,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum FactBuiltin {
    CfString,
    ObjectSize { dynamic: bool },
    CountedByRef,
    Shuffle,
}

pub(super) fn fact_builtin(builtin: &ClangBuiltin) -> Option<FactBuiltin> {
    Some(match builtin.record {
        "BuiltinCFStringMakeConstantString" => FactBuiltin::CfString,
        "ObjectSize" => FactBuiltin::ObjectSize { dynamic: false },
        "DynamicObjectSize" => FactBuiltin::ObjectSize { dynamic: true },
        "CountedByRef" => FactBuiltin::CountedByRef,
        "ShuffleVector" => FactBuiltin::Shuffle,
        _ => return None,
    })
}

pub(super) fn custom_builtin(builtin: &ClangBuiltin) -> Option<CustomBuiltin> {
    Some(match builtin.record {
        "AddOverflow" => CustomBuiltin::Overflow(ArithOp::Add),
        "SubOverflow" => CustomBuiltin::Overflow(ArithOp::Sub),
        "MulOverflow" => CustomBuiltin::Overflow(ArithOp::Mul),
        "BUILT_IN_ADD_OVERFLOW_P" => CustomBuiltin::OverflowDiscard(ArithOp::Add),
        "BUILT_IN_SUB_OVERFLOW_P" => CustomBuiltin::OverflowDiscard(ArithOp::Sub),
        "BUILT_IN_MUL_OVERFLOW_P" => CustomBuiltin::OverflowDiscard(ArithOp::Mul),
        "IsNan" => CustomBuiltin::FloatClass(FloatClassTest::Nan),
        "IsInf" => CustomBuiltin::FloatClass(FloatClassTest::Infinite),
        "IsFinite" => CustomBuiltin::FloatClass(FloatClassTest::Finite),
        "IsNormal" => CustomBuiltin::FloatClass(FloatClassTest::Normal),
        "IsSubnormal" => CustomBuiltin::FloatClass(FloatClassTest::Subnormal),
        "IsZero" => CustomBuiltin::FloatClass(FloatClassTest::Zero),
        "IsSignaling" => CustomBuiltin::FloatClass(FloatClassTest::Signaling),
        "Signbit" | "SignbitF" | "SignbitL" => CustomBuiltin::FloatClass(FloatClassTest::SignBit),
        "IsGreater" => CustomBuiltin::QuietCompare(CompareOp::Gt),
        "IsGreaterEqual" => CustomBuiltin::QuietCompare(CompareOp::Ge),
        "IsLess" => CustomBuiltin::QuietCompare(CompareOp::Lt),
        "IsLessEqual" => CustomBuiltin::QuietCompare(CompareOp::Le),
        "IsLessGreater" => CustomBuiltin::LessGreater,
        "IsUnordered" => CustomBuiltin::Unordered,
        "IsInfSign" => CustomBuiltin::InfSign,
        "BuiltinComplex" => CustomBuiltin::Complex,
        "FPClassify" => CustomBuiltin::FloatClassify,
        "RID_BUILTIN_SHUFFLE" => CustomBuiltin::GccShuffle,
        "BuiltinAddressof" => CustomBuiltin::AddressOf,
        "BuiltinClassifyType" => CustomBuiltin::ClassifyType,
        "ClearPadding" => CustomBuiltin::ClearPadding,
        "ExceptionCode" => CustomBuiltin::Seh(SehIntrinsic::ExceptionCode),
        "ExceptionInfo" => CustomBuiltin::Seh(SehIntrinsic::ExceptionInfo),
        "AbnormalTermination" => CustomBuiltin::Seh(SehIntrinsic::AbnormalTermination),
        "MSva_start" => CustomBuiltin::MsVaStart,
        "Noop" => CustomBuiltin::Noop,
        "AlignUp" => CustomBuiltin::Align(AlignBuiltin::Up),
        "AlignDown" => CustomBuiltin::Align(AlignBuiltin::Down),
        "IsAligned" => CustomBuiltin::Align(AlignBuiltin::IsAligned),
        "NontemporalLoad" => CustomBuiltin::NontemporalLoad,
        "NontemporalStore" => CustomBuiltin::NontemporalStore,
        _ => return None,
    })
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum Expansion {
    Overflow(ArithOp),
    Reduce(Reduction),
    Popcount,
    Max,
    Min,
    Fma,
    Intrinsic(&'static str),
    Zero,
    Identity,
    Unhardened,
    XopRotate,
    XopCompare {
        unsigned: bool,
    },
    NeonSplat {
        quad: bool,
    },
    NeonBFloatMultiply(&'static str),
    Ms {
        intrinsic: MsIntrinsic,
        ordering: MsOrdering,
    },
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum MaskOp {
    And,
    AndNot,
    Or,
    Xor,
    Xnor,
    Not,
    Move,
    Add,
    Unpack,
    ShiftLeft,
    ShiftRight,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum MaskTest {
    OrAllOnes,
    OrZero,
    AndNotZero,
    AndZero,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum Reduction {
    Add,
    Mul,
    And,
    Or,
    Xor,
    Max,
    Min,
    Maximum,
    Minimum,
}

pub(super) fn expansion(builtin: &ClangBuiltin) -> Option<Expansion> {
    record_expansion(builtin.record)
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum MaskRegister {
    Logic(MaskOp),
    Test(MaskTest),
}

pub(super) fn mask_register_builtin(name: &str) -> Option<(MaskRegister, &str)> {
    let record = name.strip_prefix("__builtin_ia32_")?;
    let op = match record {
        "kandqi" | "kandhi" | "kandsi" | "kanddi" => MaskRegister::Logic(MaskOp::And),
        "kandnqi" | "kandnhi" | "kandnsi" | "kandndi" => MaskRegister::Logic(MaskOp::AndNot),
        "korqi" | "korhi" | "korsi" | "kordi" => MaskRegister::Logic(MaskOp::Or),
        "kxorqi" | "kxorhi" | "kxorsi" | "kxordi" => MaskRegister::Logic(MaskOp::Xor),
        "kxnorqi" | "kxnorhi" | "kxnorsi" | "kxnordi" => MaskRegister::Logic(MaskOp::Xnor),
        "knotqi" | "knothi" | "knotsi" | "knotdi" => MaskRegister::Logic(MaskOp::Not),
        "kmovb" | "kmovw" | "kmovd" | "kmovq" => MaskRegister::Logic(MaskOp::Move),
        "kortestcqi" | "kortestchi" | "kortestcsi" | "kortestcdi" => {
            MaskRegister::Test(MaskTest::OrAllOnes)
        }
        "kortestzqi" | "kortestzhi" | "kortestzsi" | "kortestzdi" => {
            MaskRegister::Test(MaskTest::OrZero)
        }
        "ktestcqi" | "ktestchi" | "ktestcsi" | "ktestcdi" => {
            MaskRegister::Test(MaskTest::AndNotZero)
        }
        "ktestzqi" | "ktestzhi" | "ktestzsi" | "ktestzdi" => MaskRegister::Test(MaskTest::AndZero),
        "kaddqi" | "kaddhi" | "kaddsi" | "kadddi" => MaskRegister::Logic(MaskOp::Add),
        "kunpckhi" | "kunpcksi" | "kunpckdi" => MaskRegister::Logic(MaskOp::Unpack),
        "kshiftliqi" | "kshiftlihi" | "kshiftlisi" | "kshiftlidi" => {
            MaskRegister::Logic(MaskOp::ShiftLeft)
        }
        "kshiftriqi" | "kshiftrihi" | "kshiftrisi" | "kshiftridi" => {
            MaskRegister::Logic(MaskOp::ShiftRight)
        }
        _ => return None,
    };
    Some((op, record))
}

fn record_expansion(record: &str) -> Option<Expansion> {
    Some(match record {
        "SaddOverflow" | "UaddOverflow" => Expansion::Overflow(ArithOp::Add),
        "SsubOverflow" | "UsubOverflow" => Expansion::Overflow(ArithOp::Sub),
        "SmulOverflow" | "UmulOverflow" => Expansion::Overflow(ArithOp::Mul),
        "ReduceAdd" => Expansion::Reduce(Reduction::Add),
        "ReduceMul" => Expansion::Reduce(Reduction::Mul),
        "ReduceAnd" => Expansion::Reduce(Reduction::And),
        "ReduceOr" => Expansion::Reduce(Reduction::Or),
        "ReduceXor" => Expansion::Reduce(Reduction::Xor),
        "ReduceMax" => Expansion::Reduce(Reduction::Max),
        "ReduceMin" => Expansion::Reduce(Reduction::Min),
        "ReduceMaximum" => Expansion::Reduce(Reduction::Maximum),
        "ReduceMinimum" => Expansion::Reduce(Reduction::Minimum),
        "ElementwisePopcount" => Expansion::Popcount,
        "ElementwiseMax" => Expansion::Max,
        "ElementwiseMin" => Expansion::Min,
        "ElementwiseFma" => Expansion::Fma,
        "__rdtsc" => Expansion::Intrinsic("llvm.x86.rdtsc"),
        "ElementwiseSqrt" => Expansion::Intrinsic("llvm.sqrt"),
        "ElementwiseFshl" => Expansion::Intrinsic("llvm.fshl"),
        "ElementwiseFshr" => Expansion::Intrinsic("llvm.fshr"),
        "ElementwiseMinimum" => Expansion::Intrinsic("llvm.minimum"),
        "ElementwiseMaximum" => Expansion::Intrinsic("llvm.maximum"),
        "ElementwiseMinimumNum" => Expansion::Intrinsic("llvm.minimumnum"),
        "ElementwiseMaximumNum" => Expansion::Intrinsic("llvm.maximumnum"),
        "NondetermenisticValue" | "undef128" | "undef256" | "undef512" => Expansion::Zero,
        "BUILT_IN_ASSOC_BARRIER" => Expansion::Identity,
        "BUILT_IN_SPECULATION_SAFE_VALUE_N"
        | "BUILT_IN_SPECULATION_SAFE_VALUE_1"
        | "BUILT_IN_SPECULATION_SAFE_VALUE_2"
        | "BUILT_IN_SPECULATION_SAFE_VALUE_4"
        | "BUILT_IN_SPECULATION_SAFE_VALUE_8"
        | "BUILT_IN_SPECULATION_SAFE_VALUE_16" => Expansion::Unhardened,
        "roundps" => Expansion::Intrinsic("llvm.x86.sse41.round.ps"),
        "roundpd" => Expansion::Intrinsic("llvm.x86.sse41.round.pd"),
        "roundss" => Expansion::Intrinsic("llvm.x86.sse41.round.ss"),
        "roundsd" => Expansion::Intrinsic("llvm.x86.sse41.round.sd"),
        "roundps256" => Expansion::Intrinsic("llvm.x86.avx.round.ps.256"),
        "roundpd256" => Expansion::Intrinsic("llvm.x86.avx.round.pd.256"),
        "vcvtph2ps512_mask" => Expansion::Intrinsic("llvm.x86.avx512.mask.vcvtph2ps.512"),
        "reduce_fmax_ps512" | "reduce_fmax_pd512" | "reduce_fmax_ph128" | "reduce_fmax_ph256"
        | "reduce_fmax_ph512" => Expansion::Intrinsic("llvm.vector.reduce.fmax"),
        "reduce_fmin_ps512" | "reduce_fmin_pd512" | "reduce_fmin_ph128" | "reduce_fmin_ph256"
        | "reduce_fmin_ph512" => Expansion::Intrinsic("llvm.vector.reduce.fmin"),
        "gathersiv16si" => Expansion::Intrinsic("llvm.x86.avx512.gather.dpi.512"),
        "gathersiv16sf" => Expansion::Intrinsic("llvm.x86.avx512.gather.dps.512"),
        "gathersiv8df" => Expansion::Intrinsic("llvm.x86.avx512.gather.dpd.512"),
        "gathersiv8di" => Expansion::Intrinsic("llvm.x86.avx512.gather.dpq.512"),
        "gatherdiv16si" => Expansion::Intrinsic("llvm.x86.avx512.gather.qpi.512"),
        "gatherdiv16sf" => Expansion::Intrinsic("llvm.x86.avx512.gather.qps.512"),
        "gatherdiv8df" => Expansion::Intrinsic("llvm.x86.avx512.gather.qpd.512"),
        "gatherdiv8di" => Expansion::Intrinsic("llvm.x86.avx512.gather.qpq.512"),
        "scattersiv16si" => Expansion::Intrinsic("llvm.x86.avx512.scatter.dpi.512"),
        "scattersiv16sf" => Expansion::Intrinsic("llvm.x86.avx512.scatter.dps.512"),
        "scattersiv8df" => Expansion::Intrinsic("llvm.x86.avx512.scatter.dpd.512"),
        "scattersiv8di" => Expansion::Intrinsic("llvm.x86.avx512.scatter.dpq.512"),
        "scatterdiv16si" => Expansion::Intrinsic("llvm.x86.avx512.scatter.qpi.512"),
        "scatterdiv16sf" => Expansion::Intrinsic("llvm.x86.avx512.scatter.qps.512"),
        "scatterdiv8df" => Expansion::Intrinsic("llvm.x86.avx512.scatter.qpd.512"),
        "scatterdiv8di" => Expansion::Intrinsic("llvm.x86.avx512.scatter.qpq.512"),
        "gather3siv2df" => Expansion::Intrinsic("llvm.x86.avx512.gather3siv2.df"),
        "gather3siv2di" => Expansion::Intrinsic("llvm.x86.avx512.gather3siv2.di"),
        "gather3siv4df" => Expansion::Intrinsic("llvm.x86.avx512.gather3siv4.df"),
        "gather3siv4di" => Expansion::Intrinsic("llvm.x86.avx512.gather3siv4.di"),
        "gather3siv4sf" => Expansion::Intrinsic("llvm.x86.avx512.gather3siv4.sf"),
        "gather3siv4si" => Expansion::Intrinsic("llvm.x86.avx512.gather3siv4.si"),
        "gather3siv8sf" => Expansion::Intrinsic("llvm.x86.avx512.gather3siv8.sf"),
        "gather3siv8si" => Expansion::Intrinsic("llvm.x86.avx512.gather3siv8.si"),
        "gather3div2df" => Expansion::Intrinsic("llvm.x86.avx512.gather3div2.df"),
        "gather3div2di" => Expansion::Intrinsic("llvm.x86.avx512.gather3div2.di"),
        "gather3div4df" => Expansion::Intrinsic("llvm.x86.avx512.gather3div4.df"),
        "gather3div4di" => Expansion::Intrinsic("llvm.x86.avx512.gather3div4.di"),
        "gather3div4sf" => Expansion::Intrinsic("llvm.x86.avx512.gather3div4.sf"),
        "gather3div4si" => Expansion::Intrinsic("llvm.x86.avx512.gather3div4.si"),
        "gather3div8sf" => Expansion::Intrinsic("llvm.x86.avx512.gather3div8.sf"),
        "gather3div8si" => Expansion::Intrinsic("llvm.x86.avx512.gather3div8.si"),
        "scattersiv2df" => Expansion::Intrinsic("llvm.x86.avx512.scattersiv2.df"),
        "scattersiv2di" => Expansion::Intrinsic("llvm.x86.avx512.scattersiv2.di"),
        "scattersiv4df" => Expansion::Intrinsic("llvm.x86.avx512.scattersiv4.df"),
        "scattersiv4di" => Expansion::Intrinsic("llvm.x86.avx512.scattersiv4.di"),
        "scattersiv4sf" => Expansion::Intrinsic("llvm.x86.avx512.scattersiv4.sf"),
        "scattersiv4si" => Expansion::Intrinsic("llvm.x86.avx512.scattersiv4.si"),
        "scattersiv8sf" => Expansion::Intrinsic("llvm.x86.avx512.scattersiv8.sf"),
        "scattersiv8si" => Expansion::Intrinsic("llvm.x86.avx512.scattersiv8.si"),
        "scatterdiv2df" => Expansion::Intrinsic("llvm.x86.avx512.scatterdiv2.df"),
        "scatterdiv2di" => Expansion::Intrinsic("llvm.x86.avx512.scatterdiv2.di"),
        "scatterdiv4df" => Expansion::Intrinsic("llvm.x86.avx512.scatterdiv4.df"),
        "scatterdiv4di" => Expansion::Intrinsic("llvm.x86.avx512.scatterdiv4.di"),
        "scatterdiv4sf" => Expansion::Intrinsic("llvm.x86.avx512.scatterdiv4.sf"),
        "scatterdiv4si" => Expansion::Intrinsic("llvm.x86.avx512.scatterdiv4.si"),
        "scatterdiv8sf" => Expansion::Intrinsic("llvm.x86.avx512.scatterdiv8.sf"),
        "scatterdiv8si" => Expansion::Intrinsic("llvm.x86.avx512.scatterdiv8.si"),
        "vprotbi" | "vprotwi" | "vprotdi" | "vprotqi" => Expansion::XopRotate,
        "vpcomb" | "vpcomw" | "vpcomd" | "vpcomq" => Expansion::XopCompare { unsigned: false },
        "vpcomub" | "vpcomuw" | "vpcomud" | "vpcomuq" => Expansion::XopCompare { unsigned: true },
        "__builtin_neon_splat_lane_v" | "__builtin_neon_splat_laneq_v" => {
            Expansion::NeonSplat { quad: false }
        }
        "__builtin_neon_splatq_lane_v" | "__builtin_neon_splatq_laneq_v" => {
            Expansion::NeonSplat { quad: true }
        }
        "__builtin_neon_vbfdot_f32" | "__builtin_neon_vbfdotq_f32" => {
            Expansion::NeonBFloatMultiply("llvm.aarch64.neon.bfdot")
        }
        "__builtin_neon_vbfmlalbq_f32" => {
            Expansion::NeonBFloatMultiply("llvm.aarch64.neon.bfmlalb")
        }
        "__builtin_neon_vbfmlaltq_f32" => {
            Expansion::NeonBFloatMultiply("llvm.aarch64.neon.bfmlalt")
        }
        "__builtin_neon_vbfmmlaq_f32" => Expansion::NeonBFloatMultiply("llvm.aarch64.neon.bfmmla"),
        record => {
            return ms_expansion(record);
        }
    })
}

fn ms_expansion(record: &str) -> Option<Expansion> {
    let record = record.trim_start_matches('_');
    let (record, ordering) = match record.rsplit_once('_') {
        Some((record, "acq")) => (record, MsOrdering::Acquire),
        Some((record, "rel")) => (record, MsOrdering::Release),
        Some((record, "nf")) => (record, MsOrdering::Relaxed),
        _ => (record, MsOrdering::SeqCst),
    };
    let intrinsic = match record.trim_end_matches(|c: char| c.is_ascii_digit()) {
        _ if record == "InterlockedCompareExchange128" => MsIntrinsic::CompareExchange128,
        "InterlockedAdd" => MsIntrinsic::Add,
        "InterlockedAnd" => MsIntrinsic::Fetch(ArithOp::And),
        "InterlockedOr" => MsIntrinsic::Fetch(ArithOp::Or),
        "InterlockedXor" => MsIntrinsic::Fetch(ArithOp::Xor),
        "InterlockedExchangeAdd" => MsIntrinsic::Fetch(ArithOp::Add),
        "InterlockedExchangeSub" => MsIntrinsic::Fetch(ArithOp::Sub),
        "InterlockedIncrement" => MsIntrinsic::Increment,
        "InterlockedDecrement" => MsIntrinsic::Decrement,
        "InterlockedExchange" | "InterlockedExchangePointer" => MsIntrinsic::Exchange,
        "InterlockedCompareExchange" | "InterlockedCompareExchangePointer" => {
            MsIntrinsic::CompareExchange
        }
        "InterlockedBittestAndSet" => MsIntrinsic::BitTest(BitTest::Set),
        "InterlockedBittestAndReset" => MsIntrinsic::BitTest(BitTest::Reset),
        "Bittest" | "BittestAndSet" | "BittestAndReset" | "BittestAndComplement" => {
            let test = match record.trim_end_matches(|c: char| c.is_ascii_digit()) {
                "Bittest" => BitTest::Test,
                "BittestAndSet" => BitTest::Set,
                "BittestAndReset" => BitTest::Reset,
                _ => BitTest::Complement,
            };
            return Some(Expansion::Ms {
                intrinsic: MsIntrinsic::BitTest(test),
                ordering: MsOrdering::Plain,
            });
        }
        _ => return None,
    };
    Some(Expansion::Ms {
        intrinsic,
        ordering,
    })
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum MsIntrinsic {
    Fetch(ArithOp),
    Add,
    Increment,
    Decrement,
    Exchange,
    CompareExchange,
    CompareExchange128,
    BitTest(BitTest),
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum BitTest {
    Test,
    Set,
    Reset,
    Complement,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum MsOrdering {
    Plain,
    Relaxed,
    Acquire,
    Release,
    SeqCst,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum OperandClass {
    Integer,
    Floating,
    Arithmetic,
    Any,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub(super) enum DerivedSignature {
    Uniform {
        least: usize,
        most: usize,
        class: OperandClass,
    },
    Scaled,
    Rotate,
    Stdc(StdcBit),
    BitCount {
        fallback: bool,
    },
    Reduction(OperandClass),
    Declared,
}

pub(super) fn derived_signature(builtin: &ClangBuiltin) -> Option<DerivedSignature> {
    if let Some(operation) = builtin.record.strip_prefix("Elementwise") {
        return elementwise_signature(operation);
    }
    if let Some(operation) = StdcBit::of_record(builtin.record) {
        return Some(DerivedSignature::Stdc(operation));
    }
    Some(match builtin.record {
        "BuiltinAssumeAligned" => DerivedSignature::Declared,
        "NondetermenisticValue" => DerivedSignature::Uniform {
            least: 1,
            most: 1,
            class: OperandClass::Any,
        },
        "BUILT_IN_ASSOC_BARRIER" => DerivedSignature::Uniform {
            least: 1,
            most: 1,
            class: OperandClass::Arithmetic,
        },
        "BUILT_IN_SPECULATION_SAFE_VALUE_N" => DerivedSignature::Uniform {
            least: 1,
            most: 2,
            class: OperandClass::Any,
        },
        "Clzg" | "Ctzg" => DerivedSignature::BitCount { fallback: true },
        "Popcountg" | "BUILT_IN_PARITYG" | "BUILT_IN_CLRSBG" => {
            DerivedSignature::BitCount { fallback: false }
        }
        "StdcRotateLeft" | "StdcRotateRight" => DerivedSignature::Rotate,
        "ReduceAdd" | "ReduceMul" | "ReduceAnd" | "ReduceOr" | "ReduceXor" => {
            DerivedSignature::Reduction(OperandClass::Integer)
        }
        "ReduceMax" | "ReduceMin" => DerivedSignature::Reduction(OperandClass::Arithmetic),
        "ReduceMaximum" | "ReduceMinimum" => DerivedSignature::Reduction(OperandClass::Floating),
        _ => return None,
    })
}

fn elementwise_signature(operation: &str) -> Option<DerivedSignature> {
    let (operands, class) = match operation {
        "ACos" | "ASin" | "ATan" | "Canonicalize" | "Ceil" | "Cos" | "Cosh" | "Exp" | "Exp10"
        | "Exp2" | "Floor" | "Log" | "Log10" | "Log2" | "NearbyInt" | "Rint" | "Round"
        | "RoundEven" | "Sin" | "Sinh" | "Sqrt" | "Tan" | "Tanh" | "Trunc" => {
            (1..=1, OperandClass::Floating)
        }
        "Abs" => (1..=1, OperandClass::Arithmetic),
        "Bitreverse" | "Popcount" => (1..=1, OperandClass::Integer),
        "Ctlz" | "Cttz" => (1..=2, OperandClass::Integer),
        "ATan2" | "Copysign" | "Fmod" | "Maximum" | "MaximumNum" | "MaxNum" | "Minimum"
        | "MinimumNum" | "MinNum" | "Pow" => (2..=2, OperandClass::Floating),
        "Max" | "Min" => (2..=2, OperandClass::Arithmetic),
        "AddSat" | "SubSat" | "Clmul" | "Pdep" | "Pext" => (2..=2, OperandClass::Integer),
        "Fma" => (3..=3, OperandClass::Floating),
        "Fshl" | "Fshr" => (3..=3, OperandClass::Integer),
        "Ldexp" => return Some(DerivedSignature::Scaled),
        _ => return None,
    };
    Some(DerivedSignature::Uniform {
        least: *operands.start(),
        most: *operands.end(),
        class,
    })
}

pub(super) fn clang_builtin(name: &str, dialect: &Dialect) -> Option<&'static ClangBuiltin> {
    let flavor = dialect.flavor();
    let msvc = flavor.is_msvc();
    let ms_clang = flavor.is_clang() && dialect.features().microsoft_extensions;
    let library = &dialect.options().library_builtins;
    let clang = registered_builtin(CLANG_BUILTINS, name).filter(|builtin| {
        (msvc || ms_clang || !builtin.is_microsoft_only())
            && (builtin.kind != ClangBuiltinKind::Library || library.recognizes(name))
    });
    match flavor {
        CompilerFlavor::Gcc => match clang {
            Some(builtin) if !builtin.names_header_type() => Some(builtin),
            clang => gcc_builtin(name, dialect)
                .or(clang)
                .or_else(|| gcc_target_builtin(name, dialect.target().family)),
        },
        CompilerFlavor::Clang => clang.or_else(|| {
            target_builtin(name, dialect.target().family)
                .filter(|builtin| ms_clang || !builtin.is_microsoft_only())
        }),
        CompilerFlavor::Msvc => clang
            .or_else(|| {
                target_builtin(name, dialect.target().family).filter(|builtin| {
                    builtin.is_microsoft_only()
                        && (builtin.kind != ClangBuiltinKind::Library || library.recognizes(name))
                })
            })
            .or_else(|| {
                let table = match dialect.target().triple.as_str() {
                    "i686-pc-windows-msvc" => MSVC_X86_BUILTINS,
                    "x86_64-pc-windows-msvc" => MSVC_X64_BUILTINS,
                    "thumbv7a-pc-windows-msvc" => MSVC_ARM_BUILTINS,
                    "aarch64-pc-windows-msvc" => MSVC_ARM64_BUILTINS,
                    _ => return None,
                };
                registered_builtin(table, name)
            }),
    }
}

pub(super) fn library_function_builtin(
    name: &str,
    dialect: &Dialect,
) -> Option<&'static ClangBuiltin> {
    if !dialect.flavor().is_gcc() {
        return None;
    }
    clang_builtin(name, dialect)?;
    clang_builtin(name.strip_prefix("__builtin_")?, dialect)
        .filter(|library| library.kind == ClangBuiltinKind::Library)
}

fn gcc_builtin(name: &str, dialect: &Dialect) -> Option<&'static ClangBuiltin> {
    let library = &dialect.options().library_builtins;
    registered_builtin(GCC_BUILTINS, name)
        .filter(|builtin| {
            builtin.kind != ClangBuiltinKind::Library
                || (library.recognizes(name)
                    && gcc_library_enabled(builtin.languages, dialect.standard()))
        })
        .or_else(|| {
            let library = name.strip_prefix("__builtin_")?;
            let clang = registered_builtin(CLANG_BUILTINS, library).filter(|builtin| {
                builtin.kind == ClangBuiltinKind::Library && !builtin.is_microsoft_only()
            });
            clang
                .filter(|builtin| !builtin.names_header_type())
                .or_else(|| {
                    registered_builtin(GCC_BUILTINS, library)
                        .filter(|builtin| builtin.kind == ClangBuiltinKind::Library)
                })
                .or(clang)
        })
        .or_else(|| registered_builtin(GCC_KEYWORD_BUILTINS, name))
}

static GCC_KEYWORD_BUILTINS: &[ClangBuiltin] = &[
    ClangBuiltin {
        name: "__builtin_assoc_barrier",
        record: "BUILT_IN_ASSOC_BARRIER",
        prototype: Some("v(*)"),
        kind: ClangBuiltinKind::Builtin,
        attributes: attrs!(NoThrow, Const, CustomTypeChecking),
        languages: None,
        header: None,
        features: None,
    },
    ClangBuiltin {
        name: "__builtin_shuffle",
        record: "RID_BUILTIN_SHUFFLE",
        prototype: Some("v(*)"),
        kind: ClangBuiltinKind::Builtin,
        attributes: attrs!(NoThrow, Const, CustomTypeChecking),
        languages: None,
        header: None,
        features: None,
    },
];

static GCC_X86_EXTRA_BUILTINS: &[ClangBuiltin] = &[
    ClangBuiltin {
        name: "__builtin_nanq",
        record: "IX86_BUILTIN_NANQ",
        prototype: Some("fq(PCc)"),
        kind: ClangBuiltinKind::Builtin,
        attributes: attrs!(NoThrow, Const, NonNull),
        languages: None,
        header: None,
        features: None,
    },
    ClangBuiltin {
        name: "__builtin_nansq",
        record: "IX86_BUILTIN_NANSQ",
        prototype: Some("fq(PCc)"),
        kind: ClangBuiltinKind::Builtin,
        attributes: attrs!(NoThrow, Const, NonNull),
        languages: None,
        header: None,
        features: None,
    },
];

fn gcc_library_enabled(language: Option<BuiltinLanguage>, standard: LanguageStandard) -> bool {
    let since = match language {
        None => return true,
        Some(BuiltinLanguage::GccC94) => 199409,
        Some(BuiltinLanguage::GccC99) => 199901,
        Some(BuiltinLanguage::GccC11) => 201112,
        Some(BuiltinLanguage::GccC23) => 202311,
        Some(BuiltinLanguage::GccC2y) => 202400,
        Some(_) => i64::MAX,
    };
    standard.is_gnu()
        || standard
            .stdc_version()
            .is_some_and(|version| version >= since)
}

fn gcc_target_builtin(name: &str, family: TargetFamily) -> Option<&'static ClangBuiltin> {
    match family {
        TargetFamily::X86 => registered_builtin(GCC_X86_BUILTINS, name)
            .or_else(|| registered_builtin(GCC_X86_EXTRA_BUILTINS, name)),
        TargetFamily::X86_64 => registered_builtin(GCC_X86_BUILTINS, name)
            .or_else(|| registered_builtin(GCC_X86_64_BUILTINS, name))
            .or_else(|| registered_builtin(GCC_X86_EXTRA_BUILTINS, name)),
        TargetFamily::AArch64 => registered_builtin(GCC_AARCH64_BUILTINS, name),
        TargetFamily::Arm32 => registered_builtin(GCC_ARM_BUILTINS, name),
    }
}

fn gcc_target_types(family: TargetFamily) -> &'static [(&'static str, &'static str)] {
    match family {
        TargetFamily::AArch64 => GCC_AARCH64_TYPES,
        TargetFamily::Arm32 => GCC_ARM_TYPES,
        _ => &[],
    }
}

pub(crate) fn gcc_aarch64_tuple_declarations() -> String {
    let tuples = GCC_AARCH64_TUPLES.iter().map(|(name, element, count)| {
        format!("typedef struct {name} {{ {element} val[{count}]; }} {name};\n")
    });
    let enums = ["svpattern", "svprfop"].map(|tag| {
        let members = GCC_AARCH64_ENUMERATORS
            .iter()
            .filter(|(_, member_tag, _)| *member_tag == tag)
            .map(|(name, _, value)| format!("{name} = {value}"))
            .collect::<Vec<_>>()
            .join(", ");
        format!("enum {tag} {{ {members} }};\n")
    });
    tuples.chain(enums).collect()
}

pub(crate) fn is_gcc_aarch64_tuple_name(name: &str) -> bool {
    GCC_AARCH64_TUPLES
        .binary_search_by_key(&name, |(known, _, _)| known)
        .is_ok()
}

pub(crate) fn is_gcc_target_type_name(name: &str) -> bool {
    [GCC_AARCH64_TYPES, GCC_ARM_TYPES].iter().any(|types| {
        types
            .binary_search_by_key(&name, |(known, _)| known)
            .is_ok()
    })
}

fn is_clang_aarch64_type_name(name: &str) -> bool {
    name.starts_with("__SV")
        || name == "__mfp8"
        || name
            .strip_suffix("_t")
            .and_then(|vector| vector.rsplit_once('x'))
            .is_some_and(|(element, lanes)| {
                element.starts_with("__") && !element.starts_with("__builtin") && lanes != "1"
            })
}

fn target_builtin(name: &str, family: TargetFamily) -> Option<&'static ClangBuiltin> {
    match family {
        TargetFamily::X86 => registered_builtin(CLANG_X86_BUILTINS, name),
        TargetFamily::X86_64 => registered_builtin(CLANG_X86_BUILTINS, name)
            .or_else(|| registered_builtin(CLANG_X86_64_BUILTINS, name)),
        TargetFamily::AArch64 => registered_builtin(CLANG_AARCH64_BUILTINS, name)
            .or_else(|| registered_builtin(CLANG_NEON_BUILTINS, name)),
        TargetFamily::Arm32 => registered_builtin(CLANG_ARM_BUILTINS, name)
            .or_else(|| registered_builtin(CLANG_NEON_BUILTINS, name)),
    }
}

fn gcc_prototype(builtin: &ClangBuiltin, flavor: CompilerFlavor) -> Option<&'static str> {
    match (flavor, builtin.name) {
        (CompilerFlavor::Gcc, "__builtin_setjmp") => Some("ii(Pv)"),
        (CompilerFlavor::Gcc, "__builtin_longjmp") => Some("v(Pvii)"),
        _ => None,
    }
}

fn registered_builtin(table: &'static [ClangBuiltin], name: &str) -> Option<&'static ClangBuiltin> {
    table
        .binary_search_by_key(&name, |builtin| builtin.name)
        .ok()
        .map(|index| &table[index])
}

impl Elaborator<'_> {
    pub(super) fn constant_builtin_call<'e>(
        &mut self,
        callee: &Expr,
        arguments: &'e [Expr],
    ) -> Option<(ConstantBuiltin, &'e [Expr])> {
        if let Some(call) = ConstantBuiltin::of_call(callee, arguments) {
            return Some(call);
        }
        let (builtin, _) = self.builtin_callee(callee, arguments)?;
        if builtin.kind != ClangBuiltinKind::Library {
            return None;
        }
        ConstantBuiltin::of_name(&format!("__builtin_{}", builtin.name))
            .filter(|&(constant, arity)| constant.strings() && arguments.len() == arity)
            .map(|(constant, _)| (constant, arguments))
    }

    pub(super) fn builtin_callee(
        &mut self,
        callee: &Expr,
        arguments: &[Expr],
    ) -> Option<(&'static ClangBuiltin, Option<BindingId>)> {
        self.resolve_builtin_callee(callee, arguments, false)
    }

    // the typer recognizes a builtin's calls by name, so the name alone has no type
    pub(super) fn unbound_builtin_name(&self, e: &Expr) -> bool {
        let ExprKind::Identifier(name) = &e.value else {
            return false;
        };
        !self.references.contains_key(&e.id)
            && (clang_builtin(name, self.dialect()).is_some()
                || super::expression::specially_lowered(e, &[])
                || matches!(
                    name.as_str(),
                    "__builtin_constant_p" | "__builtin_choose_expr"
                ))
    }

    pub(super) fn resolve_builtin_callee(
        &mut self,
        callee: &Expr,
        arguments: &[Expr],
        diagnose: bool,
    ) -> Option<(&'static ClangBuiltin, Option<BindingId>)> {
        if super::expression::specially_lowered(callee, arguments) {
            return None;
        }
        let ExprKind::Identifier(name) = &callee.value else {
            return None;
        };
        let builtin = clang_builtin(name, self.dialect())?;
        let Some(&binding) = self.references.get(&callee.id) else {
            return Some((builtin, None));
        };
        if self.function_references.contains(&callee.id) {
            if self.entities.ty(&binding).is_none() || self.declares_builtin(binding, builtin) {
                if !self.unprototyped_mismatch(binding, builtin, callee, arguments, diagnose) {
                    return Some((builtin, Some(binding)));
                }
            } else if self.flavor().is_gcc()
                && builtin.kind == ClangBuiltinKind::Library
                && self.implicit_functions.contains(&binding)
                && self
                    .entities
                    .ty(&binding)
                    .and_then(|ty| self.ctypes.function_parts(ty))
                    .and_then(|(ret, _, _, prototyped)| (!prototyped).then_some(ret))
                    .is_some_and(|ret| ret == self.ctypes.int())
            {
                return Some((builtin, None));
            }
        }
        // A prefixed spelling (`__builtin_exit`) names the builtin even
        // when the `exit` in scope was declared with another type.
        (builtin.name != name).then_some((builtin, None))
    }

    pub(super) fn library_function_value(&mut self, e: &Expr) -> Option<QualType> {
        let ExprKind::Identifier(name) = &e.value else {
            return None;
        };
        let builtin = library_function_builtin(name, self.dialect())?;
        if let Some(binding) = self.references.get(&e.id)
            && self.entities.ty(binding).is_some()
        {
            return None;
        }
        self.builtin_signature(builtin)
    }

    fn unprototyped_mismatch(
        &mut self,
        binding: BindingId,
        builtin: &ClangBuiltin,
        callee: &Expr,
        arguments: &[Expr],
        diagnose: bool,
    ) -> bool {
        if !self.flavor().is_gcc()
            || !self
                .entities
                .ty(&binding)
                .and_then(|declared| self.ctypes.function_parts(declared))
                .is_some_and(|(.., prototyped)| !prototyped)
        {
            return false;
        }
        if let Some(expected) = builtin.library_arity_mismatch(arguments.len())
            && matches!(&callee.value, ExprKind::Identifier(name) if name == builtin.name)
        {
            if diagnose {
                let count = if arguments.len() < expected {
                    "few"
                } else {
                    "many"
                };
                let name = builtin.name;
                let message = format!(
                    "too {count} arguments to built-in function '{name}' expecting {expected}"
                );
                self.warn(Warning::BuiltinDeclarationMismatch, &message, callee);
            }
            return true;
        }
        let Some((_, parameters, ..)) = self
            .builtin_signature(builtin)
            .and_then(|signature| self.ctypes.function_parts(signature))
        else {
            return false;
        };
        let parameters = parameters.to_vec();
        arguments
            .iter()
            .zip(parameters)
            .any(|(argument, parameter)| {
                let null = self.null_pointer_constant(argument);
                let parameter = self.ctypes.adjust_parameter(parameter);
                self.operand_type(argument).is_ok_and(|from| {
                    self.ctypes
                        .classify_conversion(from, parameter, ConversionContext::Arg, null)
                        .is_err()
                })
            })
    }
}

impl TypeResolver {
    pub(super) fn declares_builtin(&mut self, binding: BindingId, builtin: &ClangBuiltin) -> bool {
        if !matches!(self.entities.linkage(binding), Some(Linkage::External)) {
            return false;
        }
        let Some(declared) = self.entities.ty(&binding) else {
            return false;
        };
        match self.builtin_signature(builtin) {
            Some(signature) => self.ctypes.compatible(declared, signature),
            None => builtin.kind != ClangBuiltinKind::Library,
        }
    }
}

impl Elaborator<'_> {
    pub(super) fn derived_signature(
        &mut self,
        builtin: &ClangBuiltin,
        derived: DerivedSignature,
        arity: usize,
        first: Option<QualType>,
        second: Option<QualType>,
    ) -> Result<QualType, ResolveError> {
        match (derived, first) {
            (DerivedSignature::Declared, _) => {
                let prototype = builtin
                    .prototype
                    .ok_or(ResolveError::Internal("builtin prototype"))?;
                self.declared_signature(prototype)
                    .ok_or(ResolveError::Internal("builtin prototype"))
            }
            (DerivedSignature::Uniform { least, most, class }, Some(first)) => {
                if arity < least || arity > most {
                    return Err(ResolveError::Rejected("elementwise builtin arity"));
                }
                let operand = self.classified_operand(first, class)?;
                Ok(self.function_type(operand, vec![operand; arity]))
            }
            (DerivedSignature::Scaled, Some(first)) if arity == 2 => {
                let operand = self.classified_operand(first, OperandClass::Floating)?;
                let exponent = self.ctypes.int();
                Ok(self.function_type(operand, vec![operand, exponent]))
            }
            (DerivedSignature::Rotate, Some(first)) if arity == 2 => {
                let second = second.ok_or(ResolveError::Internal("rotate count type"))?;
                if !self
                    .ctypes
                    .canonical_kind(first)
                    .integer()
                    .is_some_and(IntegerKind::is_explicitly_unsigned)
                    || !self.ctypes.is_integer(second)
                {
                    return Err(ResolveError::Rejected("rotate builtin operand type"));
                }
                Ok(self.function_type(first, vec![first, second]))
            }
            (DerivedSignature::Stdc(operation), Some(first)) if arity == 1 => {
                if !self
                    .ctypes
                    .canonical_kind(first)
                    .integer()
                    .is_some_and(IntegerKind::is_explicitly_unsigned)
                {
                    return Err(ResolveError::Rejected("stdc builtin operand type"));
                }
                let result = match operation {
                    StdcBit::BitFloor | StdcBit::BitCeil => first,
                    StdcBit::HasSingleBit => self.ctypes.qual(CTypeKind::Bool),
                    _ => self.ctypes.qual(CTypeKind::Int {
                        rank: IntRank::Int,
                        signed: false,
                    }),
                };
                Ok(self.function_type(result, vec![first]))
            }
            (DerivedSignature::BitCount { fallback }, Some(first))
                if arity <= 1 + usize::from(fallback) =>
            {
                let operand = self.classified_operand(first, OperandClass::Integer)?;
                let count = self.ctypes.int();
                let mut params = vec![operand];
                params.extend((1..arity).map(|_| count));
                Ok(self.function_type(count, params))
            }
            (DerivedSignature::Reduction(class), Some(first)) if arity == 1 => {
                const OPERAND: ResolveError =
                    ResolveError::Rejected("reduction builtin operand type");
                let CTypeKind::Vector {
                    element,
                    scalable: _,
                    ..
                } = *self.ctypes.canonical_kind(first)
                else {
                    return Err(OPERAND);
                };
                let operand = self.classified_operand(first, class).map_err(|_| OPERAND)?;
                Ok(self.function_type(element, vec![operand]))
            }
            (DerivedSignature::Reduction(_), _) => {
                Err(ResolveError::Rejected("reduction builtin arity"))
            }
            (DerivedSignature::Uniform { .. } | DerivedSignature::Scaled, _) => {
                Err(ResolveError::Rejected("elementwise builtin arity"))
            }
            (DerivedSignature::BitCount { .. }, _) => {
                Err(ResolveError::Rejected("bit-counting builtin arity"))
            }
            (DerivedSignature::Rotate, _) => Err(ResolveError::Rejected("rotate builtin arity")),
            (DerivedSignature::Stdc(_), _) => Err(ResolveError::Rejected("stdc builtin arity")),
        }
    }

    fn classified_operand(
        &self,
        operand: QualType,
        class: OperandClass,
    ) -> Result<QualType, ResolveError> {
        let component = match self.ctypes.canonical_kind(operand) {
            CTypeKind::Vector {
                element,
                scalable: _,
                ..
            } => *element,
            _ => operand,
        };
        let accepted = match class {
            OperandClass::Integer => self.ctypes.is_integer(component),
            OperandClass::Floating => self.ctypes.is_floating(component),
            OperandClass::Arithmetic => self.ctypes.is_arithmetic(component),
            OperandClass::Any => true,
        };
        if !accepted {
            return Err(ResolveError::Rejected("elementwise builtin operand type"));
        }
        Ok(operand)
    }

    fn function_type(&mut self, ret: QualType, params: Vec<QualType>) -> QualType {
        self.ctypes.qual(CTypeKind::Function {
            ret,
            params,
            variadic: false,
            prototyped: true,
            convention: crate::ir::CallConv::C,
        })
    }
}

impl TypeResolver {
    pub(super) fn builtin_signature(&mut self, builtin: &ClangBuiltin) -> Option<QualType> {
        let prototype = gcc_prototype(builtin, self.flavor()).or(builtin.prototype)?;
        if builtin.has(BuiltinAttribute::CustomTypeChecking) || prototype.ends_with("(*)") {
            return None;
        }
        self.declared_signature(prototype)
    }

    pub(super) fn declared_signature(&mut self, prototype: &'static str) -> Option<QualType> {
        let target = self.target_info().clone();
        let (ret, rest) = self.decode_param(prototype, &target)?;
        let rest = rest.strip_prefix('(')?;
        let (mut rest, variadic) = if let Some(prefix) = rest.strip_suffix("*)") {
            (prefix, true)
        } else {
            (rest.strip_suffix(')')?, false)
        };
        let mut params = Vec::new();
        while !rest.is_empty() {
            let (param, next) = self.decode_param(rest, &target)?;
            params.push(self.ctypes.adjust_parameter(param));
            rest = next;
        }
        Some(self.ctypes.qual(CTypeKind::Function {
            ret,
            params,
            variadic,
            prototyped: true,
            convention: crate::ir::CallConv::C,
        }))
    }

    pub(super) fn gcc_target_type(&mut self, name: &str) -> Option<QualType> {
        let target = self.target_info().clone();
        let predeclared = match self.dialect().flavor() {
            CompilerFlavor::Gcc => true,
            CompilerFlavor::Clang => {
                target.family == TargetFamily::AArch64 && is_clang_aarch64_type_name(name)
            }
            _ => false,
        };
        if !predeclared {
            return None;
        }
        let types = gcc_target_types(target.family);
        let index = types.binary_search_by_key(&name, |(known, _)| known).ok()?;
        let (ty, rest) = self.decode_param(types[index].1, &target)?;
        rest.is_empty().then_some(ty)
    }

    pub(super) fn builtin_return_type(&mut self, builtin: &ClangBuiltin) -> Option<QualType> {
        let target = self.target_info().clone();
        let prototype = builtin.prototype?;
        let (ret, _) = self.decode_param(prototype, &target)?;
        Some(ret)
    }

    fn decode_param(
        &mut self,
        mut input: &'static str,
        target: &TargetInfo,
    ) -> Option<(QualType, &'static str)> {
        let mut quals = Qualifiers::NONE;
        loop {
            match input.as_bytes().first()? {
                b'C' => quals.is_const = true,
                b'V' => quals.is_volatile = true,
                b'R' => quals.is_restrict = true,
                b'A' => quals.is_atomic = true,
                b'U' => quals.is_unaligned = true,
                _ => break,
            }
            input = &input[1..];
        }
        let (ty, rest) = self.decode_type(input, target)?;
        Some((ty.with(quals), rest))
    }

    fn decode_type(
        &mut self,
        input: &'static str,
        target: &TargetInfo,
    ) -> Option<(QualType, &'static str)> {
        let (&first, tail) = input.as_bytes().split_first()?;
        let (kind, rest) = match first {
            b'P' => {
                let (pointee, rest) = self.decode_param(tail_str(input, 1), target)?;
                (CTypeKind::Pointer(pointee, PointerSpace::Default), rest)
            }
            b'X' => {
                let (element, rest) = self.decode_type(tail_str(input, 1), target)?;
                (CTypeKind::Complex(element.ty), rest)
            }
            b'W' => {
                let (lanes_str, after) = tail_str(input, 1).split_once(':')?;
                let lanes: u32 = lanes_str.parse().ok()?;
                let (element, rest) = self.decode_param(after, target)?;
                let element = self.ctypes.canonical(element).local_unqualified();
                let element_bytes = self.storage(self.ir_type(element)).ok()?.size_bytes;
                (
                    CTypeKind::Vector {
                        element,
                        lanes,
                        bytes: u64::from(lanes) * element_bytes,
                        scalable: None,
                    },
                    rest,
                )
            }
            b'S' => {
                let (name, rest) = tail_str(input, 1).split_once(';')?;
                (CTypeKind::Sizeless(name), rest)
            }
            b'O' => {
                let (name, rest) = tail_str(input, 1).split_once(';')?;
                match name {
                    "msuint32_t" | "msint32_t" => (
                        CTypeKind::Int {
                            rank: if super::ctype::rank_width(IntRank::Long, target) == 32 {
                                IntRank::Long
                            } else {
                                IntRank::Int
                            },
                            signed: name == "msint32_t",
                        },
                        rest,
                    ),
                    "constant_CFString" => {
                        return Some((
                            self.alias(*self.builtin_typedefs.get("__NSConstantString")?)?,
                            rest,
                        ));
                    }
                    _ => {
                        return Some((self.alias(*self.builtin_typedefs.get(name)?)?, rest));
                    }
                }
            }
            b'v' => (CTypeKind::Void, tail_str(input, 1)),
            b'b' => (CTypeKind::Bool, tail_str(input, 1)),
            b'c' => (CTypeKind::Char, tail_str(input, 1)),
            b'z' => return Some((self.ctypes.size_type(target), tail_str(input, 1))),
            b'p' => return Some((self.ctypes.ptrdiff_type(target), tail_str(input, 1))),
            b'w' => (
                CTypeKind::Int {
                    rank: if target.wchar_width == target.short_width {
                        IntRank::Short
                    } else {
                        IntRank::Int
                    },
                    signed: target.wchar_signed,
                },
                tail_str(input, 1),
            ),
            b'f' if matches!(tail.first(), Some(b's' | b'u')) => {
                let signed = tail[0] == b's';
                let (bits_str, rest) = tail_str(input, 2).split_once(';')?;
                let bits: u32 = bits_str.parse().ok()?;
                (
                    CTypeKind::Int {
                        rank: fixed_rank(bits, target)?,
                        signed,
                    },
                    rest,
                )
            }
            _ => {
                let code = input.get(..2)?;
                let rest = tail_str(input, 2);
                let kind = match code {
                    "sc" => CTypeKind::SChar,
                    "uc" => CTypeKind::UChar,
                    "is" => CTypeKind::Int {
                        rank: IntRank::Short,
                        signed: true,
                    },
                    "ii" => CTypeKind::Int {
                        rank: IntRank::Int,
                        signed: true,
                    },
                    "il" => CTypeKind::Int {
                        rank: IntRank::Long,
                        signed: true,
                    },
                    "iq" => CTypeKind::Int {
                        rank: IntRank::LongLong,
                        signed: true,
                    },
                    "ix" => CTypeKind::Int {
                        rank: IntRank::Int128,
                        signed: true,
                    },
                    "us" => CTypeKind::Int {
                        rank: IntRank::Short,
                        signed: false,
                    },
                    "ui" => CTypeKind::Int {
                        rank: IntRank::Int,
                        signed: false,
                    },
                    "ul" => CTypeKind::Int {
                        rank: IntRank::Long,
                        signed: false,
                    },
                    "uq" => CTypeKind::Int {
                        rank: IntRank::LongLong,
                        signed: false,
                    },
                    "ux" => CTypeKind::Int {
                        rank: IntRank::Int128,
                        signed: false,
                    },
                    "fh" => CTypeKind::Float(FloatKind::Fp16),
                    "f1" => CTypeKind::Float(FloatKind::Float16),
                    "fb" => CTypeKind::Float(FloatKind::BFloat16),
                    "ff" => CTypeKind::Float(FloatKind::Float),
                    "fd" => CTypeKind::Float(FloatKind::Double),
                    "fl" => CTypeKind::Float(FloatKind::LongDouble),
                    "f3" => CTypeKind::Float(FloatKind::Float32),
                    "f6" => CTypeKind::Float(FloatKind::Float64),
                    "fx" => CTypeKind::Float(FloatKind::Float32x),
                    "fy" => CTypeKind::Float(FloatKind::Float64x),
                    "fq" => CTypeKind::Float(FloatKind::Float128),
                    "d3" => CTypeKind::Float(FloatKind::Decimal32),
                    "d6" => CTypeKind::Float(FloatKind::Decimal64),
                    "dx" => CTypeKind::Float(FloatKind::Decimal64x),
                    "dq" => CTypeKind::Float(FloatKind::Decimal128),
                    "al" => return Some((self.ctypes.va_list_type(target), rest)),
                    _ => return None,
                };
                (kind, rest)
            }
        };
        Some((self.ctypes.qual(kind), rest))
    }
}

fn tail_str(input: &'static str, offset: usize) -> &'static str {
    input.get(offset..).unwrap_or("")
}

fn skip_param(mut input: &str) -> Option<&str> {
    while matches!(
        input.as_bytes().first(),
        Some(b'C' | b'V' | b'R' | b'A' | b'U')
    ) {
        input = &input[1..];
    }
    let (&first, tail) = input.as_bytes().split_first()?;
    match first {
        b'P' | b'&' => skip_param(&input[1..]),
        b'X' => {
            let mut inner = &input[1..];
            while matches!(
                inner.as_bytes().first(),
                Some(b'C' | b'V' | b'R' | b'A' | b'U')
            ) {
                inner = &inner[1..];
            }
            skip_param(inner)
        }
        b'W' | b'E' => {
            let (_, after) = input[1..].split_once(':')?;
            skip_param(after)
        }
        b'S' | b'O' => input[1..].split_once(';').map(|(_, rest)| rest),
        b'v' | b'b' | b'c' | b'z' | b'p' | b'w' => Some(&input[1..]),
        b'f' if matches!(tail.first(), Some(b's' | b'u')) => {
            input[2..].split_once(';').map(|(_, rest)| rest)
        }
        _ => input.get(2..),
    }
}

fn param_names_header_type(mut input: &str) -> Option<(bool, &str)> {
    while matches!(
        input.as_bytes().first(),
        Some(b'C' | b'V' | b'R' | b'A' | b'U')
    ) {
        input = &input[1..];
    }
    let (&first, tail) = input.as_bytes().split_first()?;
    match first {
        b'P' | b'&' | b'X' => param_names_header_type(&input[1..]),
        b'W' | b'E' => {
            let (_, after) = input[1..].split_once(':')?;
            param_names_header_type(after)
        }
        b'O' => input[1..].split_once(';').map(|(_, rest)| (true, rest)),
        b'S' => input[1..].split_once(';').map(|(_, rest)| (false, rest)),
        b'v' | b'b' | b'c' | b'z' | b'p' | b'w' => Some((false, &input[1..])),
        b'f' if matches!(tail.first(), Some(b's' | b'u')) => {
            input[2..].split_once(';').map(|(_, rest)| (false, rest))
        }
        _ => input.get(2..).map(|rest| (false, rest)),
    }
}

fn prototype_arity(prototype: &str) -> Option<(usize, bool)> {
    let rest = skip_param(prototype)?.strip_prefix('(')?;
    let (mut rest, variadic) = if let Some(prefix) = rest.strip_suffix("*)") {
        (prefix, true)
    } else {
        (rest.strip_suffix(')')?, false)
    };
    let mut count = 0;
    while !rest.is_empty() {
        rest = skip_param(rest)?;
        count += 1;
    }
    Some((count, variadic))
}

fn prototype_names_header_type(prototype: &str) -> bool {
    let Some((ret_opaque, rest)) = param_names_header_type(prototype) else {
        return false;
    };
    if ret_opaque {
        return true;
    }
    let Some(rest) = rest.strip_prefix('(') else {
        return false;
    };
    let mut rest = rest
        .strip_suffix("*)")
        .or_else(|| rest.strip_suffix(')'))
        .unwrap_or("");
    while !rest.is_empty() {
        let Some((opaque, next)) = param_names_header_type(rest) else {
            return false;
        };
        if opaque {
            return true;
        }
        rest = next;
    }
    false
}

fn fixed_rank(bits: u32, target: &TargetInfo) -> Option<IntRank> {
    [
        IntRank::Short,
        IntRank::Int,
        IntRank::Long,
        IntRank::LongLong,
    ]
    .into_iter()
    .find(|rank| super::ctype::rank_width(*rank, target) == bits)
}

include!("clang_builtins.rs");
include!("clang_aarch64_builtins.rs");
include!("clang_arm_builtins.rs");
include!("msvc_builtins.rs");
include!("gcc_builtins.rs");
include!("gcc_x86_builtins.rs");
include!("gcc_arm_builtins.rs");

const FOLDABLE_BUILTINS: &[&str] = &[
    "__addressof",
    "__arithmetic_fence",
    "__assume",
    "__atomic_always_lock_free",
    "__atomic_is_lock_free",
    "__builtin_abs",
    "__builtin_add_overflow",
    "__builtin_addc",
    "__builtin_addcb",
    "__builtin_addcl",
    "__builtin_addcll",
    "__builtin_addcs",
    "__builtin_addressof",
    "__builtin_align_down",
    "__builtin_align_up",
    "__builtin_assume",
    "__builtin_assume_aligned",
    "__builtin_bcmp",
    "__builtin_bitreverse16",
    "__builtin_bitreverse32",
    "__builtin_bitreverse64",
    "__builtin_bitreverse8",
    "__builtin_bitreverseg",
    "__builtin_bswap16",
    "__builtin_bswap32",
    "__builtin_bswap64",
    "__builtin_bswapg",
    "__builtin_char_memchr",
    "__builtin_choose_expr",
    "__builtin_classify_type",
    "__builtin_clrsb",
    "__builtin_clrsbl",
    "__builtin_clrsbll",
    "__builtin_clz",
    "__builtin_clzg",
    "__builtin_clzl",
    "__builtin_clzll",
    "__builtin_clzs",
    "__builtin_complex",
    "__builtin_constant_p",
    "__builtin_copysign",
    "__builtin_copysignf",
    "__builtin_copysignf128",
    "__builtin_copysignl",
    "__builtin_ctz",
    "__builtin_ctzg",
    "__builtin_ctzl",
    "__builtin_ctzll",
    "__builtin_ctzs",
    "__builtin_dynamic_object_size",
    "__builtin_eh_return_data_regno",
    "__builtin_elementwise_abs",
    "__builtin_elementwise_add_sat",
    "__builtin_elementwise_bitreverse",
    "__builtin_elementwise_clmul",
    "__builtin_elementwise_clzg",
    "__builtin_elementwise_ctzg",
    "__builtin_elementwise_fma",
    "__builtin_elementwise_fshl",
    "__builtin_elementwise_fshr",
    "__builtin_elementwise_max",
    "__builtin_elementwise_min",
    "__builtin_elementwise_pdep",
    "__builtin_elementwise_pext",
    "__builtin_elementwise_popcount",
    "__builtin_elementwise_sub_sat",
    "__builtin_expect",
    "__builtin_expect_with_probability",
    "__builtin_fabs",
    "__builtin_fabsf",
    "__builtin_fabsf128",
    "__builtin_fabsl",
    "__builtin_ffs",
    "__builtin_ffsl",
    "__builtin_ffsll",
    "__builtin_fmax",
    "__builtin_fmaxf",
    "__builtin_fmaxf128",
    "__builtin_fmaxf16",
    "__builtin_fmaximum_num",
    "__builtin_fmaximum_numf",
    "__builtin_fmaximum_numf128",
    "__builtin_fmaximum_numf16",
    "__builtin_fmaximum_numl",
    "__builtin_fmaxl",
    "__builtin_fmin",
    "__builtin_fminf",
    "__builtin_fminf128",
    "__builtin_fminf16",
    "__builtin_fminimum_num",
    "__builtin_fminimum_numf",
    "__builtin_fminimum_numf128",
    "__builtin_fminimum_numf16",
    "__builtin_fminimum_numl",
    "__builtin_fminl",
    "__builtin_fpclassify",
    "__builtin_huge_val",
    "__builtin_huge_valf",
    "__builtin_huge_valf128",
    "__builtin_huge_valf16",
    "__builtin_huge_vall",
    "__builtin_ia32_alignd128",
    "__builtin_ia32_alignd256",
    "__builtin_ia32_alignd512",
    "__builtin_ia32_alignq128",
    "__builtin_ia32_alignq256",
    "__builtin_ia32_alignq512",
    "__builtin_ia32_blendpd",
    "__builtin_ia32_blendpd256",
    "__builtin_ia32_blendps",
    "__builtin_ia32_blendps256",
    "__builtin_ia32_blendvpd",
    "__builtin_ia32_blendvpd256",
    "__builtin_ia32_blendvps",
    "__builtin_ia32_blendvps256",
    "__builtin_ia32_compressdf128_mask",
    "__builtin_ia32_compressdf256_mask",
    "__builtin_ia32_compressdf512_mask",
    "__builtin_ia32_compressdi128_mask",
    "__builtin_ia32_compressdi256_mask",
    "__builtin_ia32_compressdi512_mask",
    "__builtin_ia32_compresshi128_mask",
    "__builtin_ia32_compresshi256_mask",
    "__builtin_ia32_compresshi512_mask",
    "__builtin_ia32_compressqi128_mask",
    "__builtin_ia32_compressqi256_mask",
    "__builtin_ia32_compressqi512_mask",
    "__builtin_ia32_compresssf128_mask",
    "__builtin_ia32_compresssf256_mask",
    "__builtin_ia32_compresssf512_mask",
    "__builtin_ia32_compresssi128_mask",
    "__builtin_ia32_compresssi256_mask",
    "__builtin_ia32_compresssi512_mask",
    "__builtin_ia32_crc32di",
    "__builtin_ia32_crc32hi",
    "__builtin_ia32_crc32qi",
    "__builtin_ia32_crc32si",
    "__builtin_ia32_cvtpd2dq",
    "__builtin_ia32_cvtpd2dq256",
    "__builtin_ia32_cvtpd2ps",
    "__builtin_ia32_cvtpd2ps256",
    "__builtin_ia32_cvtpd2ps512_mask",
    "__builtin_ia32_cvtpd2ps_mask",
    "__builtin_ia32_cvtps2dq",
    "__builtin_ia32_cvtps2dq256",
    "__builtin_ia32_cvtsd2si",
    "__builtin_ia32_cvtsd2si64",
    "__builtin_ia32_cvtsd2ss",
    "__builtin_ia32_cvtsd2ss_round_mask",
    "__builtin_ia32_cvtss2si",
    "__builtin_ia32_cvtss2si64",
    "__builtin_ia32_cvttpd2dq",
    "__builtin_ia32_cvttpd2dq256",
    "__builtin_ia32_cvttps2dq",
    "__builtin_ia32_cvttps2dq256",
    "__builtin_ia32_cvttsd2si",
    "__builtin_ia32_cvttsd2si64",
    "__builtin_ia32_cvttss2si",
    "__builtin_ia32_cvttss2si64",
    "__builtin_ia32_expanddf128_mask",
    "__builtin_ia32_expanddf256_mask",
    "__builtin_ia32_expanddf512_mask",
    "__builtin_ia32_expanddi128_mask",
    "__builtin_ia32_expanddi256_mask",
    "__builtin_ia32_expanddi512_mask",
    "__builtin_ia32_expandhi128_mask",
    "__builtin_ia32_expandhi256_mask",
    "__builtin_ia32_expandhi512_mask",
    "__builtin_ia32_expandqi128_mask",
    "__builtin_ia32_expandqi256_mask",
    "__builtin_ia32_expandqi512_mask",
    "__builtin_ia32_expandsf128_mask",
    "__builtin_ia32_expandsf256_mask",
    "__builtin_ia32_expandsf512_mask",
    "__builtin_ia32_expandsi128_mask",
    "__builtin_ia32_expandsi256_mask",
    "__builtin_ia32_expandsi512_mask",
    "__builtin_ia32_extract128i256",
    "__builtin_ia32_extractf32x4_256_mask",
    "__builtin_ia32_extractf32x4_mask",
    "__builtin_ia32_extractf32x8_mask",
    "__builtin_ia32_extractf64x2_256_mask",
    "__builtin_ia32_extractf64x2_512_mask",
    "__builtin_ia32_extractf64x4_mask",
    "__builtin_ia32_extracti32x4_256_mask",
    "__builtin_ia32_extracti32x4_mask",
    "__builtin_ia32_extracti32x8_mask",
    "__builtin_ia32_extracti64x2_256_mask",
    "__builtin_ia32_extracti64x2_512_mask",
    "__builtin_ia32_extracti64x4_mask",
    "__builtin_ia32_insert128i256",
    "__builtin_ia32_insertf32x4",
    "__builtin_ia32_insertf32x4_256",
    "__builtin_ia32_insertf32x8",
    "__builtin_ia32_insertf64x2_256",
    "__builtin_ia32_insertf64x2_512",
    "__builtin_ia32_insertf64x4",
    "__builtin_ia32_inserti32x4",
    "__builtin_ia32_inserti32x4_256",
    "__builtin_ia32_inserti32x8",
    "__builtin_ia32_inserti64x2_256",
    "__builtin_ia32_inserti64x2_512",
    "__builtin_ia32_inserti64x4",
    "__builtin_ia32_insertps128",
    "__builtin_ia32_kadddi",
    "__builtin_ia32_kaddhi",
    "__builtin_ia32_kaddqi",
    "__builtin_ia32_kaddsi",
    "__builtin_ia32_kanddi",
    "__builtin_ia32_kandhi",
    "__builtin_ia32_kandndi",
    "__builtin_ia32_kandnhi",
    "__builtin_ia32_kandnqi",
    "__builtin_ia32_kandnsi",
    "__builtin_ia32_kandqi",
    "__builtin_ia32_kandsi",
    "__builtin_ia32_kmovb",
    "__builtin_ia32_kmovd",
    "__builtin_ia32_kmovq",
    "__builtin_ia32_kmovw",
    "__builtin_ia32_knotdi",
    "__builtin_ia32_knothi",
    "__builtin_ia32_knotqi",
    "__builtin_ia32_knotsi",
    "__builtin_ia32_kordi",
    "__builtin_ia32_korhi",
    "__builtin_ia32_korqi",
    "__builtin_ia32_korsi",
    "__builtin_ia32_kortestcdi",
    "__builtin_ia32_kortestchi",
    "__builtin_ia32_kortestcqi",
    "__builtin_ia32_kortestcsi",
    "__builtin_ia32_kortestzdi",
    "__builtin_ia32_kortestzhi",
    "__builtin_ia32_kortestzqi",
    "__builtin_ia32_kortestzsi",
    "__builtin_ia32_kshiftlidi",
    "__builtin_ia32_kshiftlihi",
    "__builtin_ia32_kshiftliqi",
    "__builtin_ia32_kshiftlisi",
    "__builtin_ia32_kshiftridi",
    "__builtin_ia32_kshiftrihi",
    "__builtin_ia32_kshiftriqi",
    "__builtin_ia32_kshiftrisi",
    "__builtin_ia32_ktestcdi",
    "__builtin_ia32_ktestchi",
    "__builtin_ia32_ktestcqi",
    "__builtin_ia32_ktestcsi",
    "__builtin_ia32_ktestzdi",
    "__builtin_ia32_ktestzhi",
    "__builtin_ia32_ktestzqi",
    "__builtin_ia32_ktestzsi",
    "__builtin_ia32_kxnordi",
    "__builtin_ia32_kxnorhi",
    "__builtin_ia32_kxnorqi",
    "__builtin_ia32_kxnorsi",
    "__builtin_ia32_kxordi",
    "__builtin_ia32_kxorhi",
    "__builtin_ia32_kxorqi",
    "__builtin_ia32_kxorsi",
    "__builtin_ia32_packssdw128",
    "__builtin_ia32_packssdw256",
    "__builtin_ia32_packssdw512",
    "__builtin_ia32_packsswb128",
    "__builtin_ia32_packsswb256",
    "__builtin_ia32_packsswb512",
    "__builtin_ia32_packusdw128",
    "__builtin_ia32_packusdw256",
    "__builtin_ia32_packusdw512",
    "__builtin_ia32_packuswb128",
    "__builtin_ia32_packuswb256",
    "__builtin_ia32_packuswb512",
    "__builtin_ia32_palignr128",
    "__builtin_ia32_palignr256",
    "__builtin_ia32_palignr512",
    "__builtin_ia32_pblendd128",
    "__builtin_ia32_pblendd256",
    "__builtin_ia32_pblendvb128",
    "__builtin_ia32_pblendvb256",
    "__builtin_ia32_pblendw128",
    "__builtin_ia32_pblendw256",
    "__builtin_ia32_permdf256",
    "__builtin_ia32_permdi256",
    "__builtin_ia32_permti256",
    "__builtin_ia32_permvardf256",
    "__builtin_ia32_permvardf512",
    "__builtin_ia32_permvardi256",
    "__builtin_ia32_permvardi512",
    "__builtin_ia32_permvarhi128",
    "__builtin_ia32_permvarhi256",
    "__builtin_ia32_permvarhi512",
    "__builtin_ia32_permvarqi128",
    "__builtin_ia32_permvarqi256",
    "__builtin_ia32_permvarqi512",
    "__builtin_ia32_permvarsf256",
    "__builtin_ia32_permvarsf512",
    "__builtin_ia32_permvarsi256",
    "__builtin_ia32_permvarsi512",
    "__builtin_ia32_phminposuw128",
    "__builtin_ia32_pshufb128",
    "__builtin_ia32_pshufb256",
    "__builtin_ia32_pshufb512",
    "__builtin_ia32_pshufd",
    "__builtin_ia32_pshufd256",
    "__builtin_ia32_pshufd512",
    "__builtin_ia32_pshufhw",
    "__builtin_ia32_pshufhw256",
    "__builtin_ia32_pshufhw512",
    "__builtin_ia32_pshuflw",
    "__builtin_ia32_pshuflw256",
    "__builtin_ia32_pshuflw512",
    "__builtin_ia32_psignb128",
    "__builtin_ia32_psignb256",
    "__builtin_ia32_psignd128",
    "__builtin_ia32_psignd256",
    "__builtin_ia32_psignw128",
    "__builtin_ia32_psignw256",
    "__builtin_ia32_pslld128",
    "__builtin_ia32_pslld256",
    "__builtin_ia32_pslld512",
    "__builtin_ia32_pslldqi128_byteshift",
    "__builtin_ia32_pslldqi256_byteshift",
    "__builtin_ia32_pslldqi512_byteshift",
    "__builtin_ia32_psllq128",
    "__builtin_ia32_psllq256",
    "__builtin_ia32_psllq512",
    "__builtin_ia32_psllw128",
    "__builtin_ia32_psllw256",
    "__builtin_ia32_psllw512",
    "__builtin_ia32_psrad128",
    "__builtin_ia32_psrad256",
    "__builtin_ia32_psrad512",
    "__builtin_ia32_psraq128",
    "__builtin_ia32_psraq256",
    "__builtin_ia32_psraq512",
    "__builtin_ia32_psraw128",
    "__builtin_ia32_psraw256",
    "__builtin_ia32_psraw512",
    "__builtin_ia32_psrld128",
    "__builtin_ia32_psrld256",
    "__builtin_ia32_psrld512",
    "__builtin_ia32_psrldqi128_byteshift",
    "__builtin_ia32_psrldqi256_byteshift",
    "__builtin_ia32_psrldqi512_byteshift",
    "__builtin_ia32_psrlq128",
    "__builtin_ia32_psrlq256",
    "__builtin_ia32_psrlq512",
    "__builtin_ia32_psrlw128",
    "__builtin_ia32_psrlw256",
    "__builtin_ia32_psrlw512",
    "__builtin_ia32_pternlogd128_mask",
    "__builtin_ia32_pternlogd128_maskz",
    "__builtin_ia32_pternlogd256_mask",
    "__builtin_ia32_pternlogd256_maskz",
    "__builtin_ia32_pternlogd512_mask",
    "__builtin_ia32_pternlogd512_maskz",
    "__builtin_ia32_pternlogq128_mask",
    "__builtin_ia32_pternlogq128_maskz",
    "__builtin_ia32_pternlogq256_mask",
    "__builtin_ia32_pternlogq256_maskz",
    "__builtin_ia32_pternlogq512_mask",
    "__builtin_ia32_pternlogq512_maskz",
    "__builtin_ia32_ptestc128",
    "__builtin_ia32_ptestc256",
    "__builtin_ia32_ptestnzc128",
    "__builtin_ia32_ptestnzc256",
    "__builtin_ia32_ptestz128",
    "__builtin_ia32_ptestz256",
    "__builtin_ia32_selectb_128",
    "__builtin_ia32_selectb_256",
    "__builtin_ia32_selectb_512",
    "__builtin_ia32_selectd_128",
    "__builtin_ia32_selectd_256",
    "__builtin_ia32_selectd_512",
    "__builtin_ia32_selectpbf_128",
    "__builtin_ia32_selectpbf_256",
    "__builtin_ia32_selectpbf_512",
    "__builtin_ia32_selectpd_128",
    "__builtin_ia32_selectpd_256",
    "__builtin_ia32_selectpd_512",
    "__builtin_ia32_selectph_128",
    "__builtin_ia32_selectph_256",
    "__builtin_ia32_selectph_512",
    "__builtin_ia32_selectps_128",
    "__builtin_ia32_selectps_256",
    "__builtin_ia32_selectps_512",
    "__builtin_ia32_selectq_128",
    "__builtin_ia32_selectq_256",
    "__builtin_ia32_selectq_512",
    "__builtin_ia32_selectw_128",
    "__builtin_ia32_selectw_256",
    "__builtin_ia32_selectw_512",
    "__builtin_ia32_shuf_f32x4",
    "__builtin_ia32_shuf_f32x4_256",
    "__builtin_ia32_shuf_f64x2",
    "__builtin_ia32_shuf_f64x2_256",
    "__builtin_ia32_shuf_i32x4",
    "__builtin_ia32_shuf_i32x4_256",
    "__builtin_ia32_shuf_i64x2",
    "__builtin_ia32_shuf_i64x2_256",
    "__builtin_ia32_shufpd",
    "__builtin_ia32_shufpd256",
    "__builtin_ia32_shufpd512",
    "__builtin_ia32_shufps",
    "__builtin_ia32_shufps256",
    "__builtin_ia32_shufps512",
    "__builtin_ia32_vextractf128_pd256",
    "__builtin_ia32_vextractf128_ps256",
    "__builtin_ia32_vextractf128_si256",
    "__builtin_ia32_vgf2p8affineinvqb_v16qi",
    "__builtin_ia32_vgf2p8affineinvqb_v32qi",
    "__builtin_ia32_vgf2p8affineinvqb_v64qi",
    "__builtin_ia32_vgf2p8affineqb_v16qi",
    "__builtin_ia32_vgf2p8affineqb_v32qi",
    "__builtin_ia32_vgf2p8affineqb_v64qi",
    "__builtin_ia32_vgf2p8mulb_v16qi",
    "__builtin_ia32_vgf2p8mulb_v32qi",
    "__builtin_ia32_vgf2p8mulb_v64qi",
    "__builtin_ia32_vinsertf128_pd256",
    "__builtin_ia32_vinsertf128_ps256",
    "__builtin_ia32_vinsertf128_si256",
    "__builtin_ia32_vpconflictdi_128",
    "__builtin_ia32_vpconflictdi_256",
    "__builtin_ia32_vpconflictdi_512",
    "__builtin_ia32_vpconflictsi_128",
    "__builtin_ia32_vpconflictsi_256",
    "__builtin_ia32_vpconflictsi_512",
    "__builtin_ia32_vpdpbusd128",
    "__builtin_ia32_vpdpbusd256",
    "__builtin_ia32_vpdpbusd512",
    "__builtin_ia32_vpdpbusds128",
    "__builtin_ia32_vpdpbusds256",
    "__builtin_ia32_vpdpbusds512",
    "__builtin_ia32_vpdpwssd128",
    "__builtin_ia32_vpdpwssd256",
    "__builtin_ia32_vpdpwssd512",
    "__builtin_ia32_vpdpwssds128",
    "__builtin_ia32_vpdpwssds256",
    "__builtin_ia32_vpdpwssds512",
    "__builtin_ia32_vperm2f128_pd256",
    "__builtin_ia32_vperm2f128_ps256",
    "__builtin_ia32_vperm2f128_si256",
    "__builtin_ia32_vpermi2vard128",
    "__builtin_ia32_vpermi2vard256",
    "__builtin_ia32_vpermi2vard512",
    "__builtin_ia32_vpermi2varhi128",
    "__builtin_ia32_vpermi2varhi256",
    "__builtin_ia32_vpermi2varhi512",
    "__builtin_ia32_vpermi2varpd128",
    "__builtin_ia32_vpermi2varpd256",
    "__builtin_ia32_vpermi2varpd512",
    "__builtin_ia32_vpermi2varps128",
    "__builtin_ia32_vpermi2varps256",
    "__builtin_ia32_vpermi2varps512",
    "__builtin_ia32_vpermi2varq128",
    "__builtin_ia32_vpermi2varq256",
    "__builtin_ia32_vpermi2varq512",
    "__builtin_ia32_vpermi2varqi128",
    "__builtin_ia32_vpermi2varqi256",
    "__builtin_ia32_vpermi2varqi512",
    "__builtin_ia32_vpermilpd",
    "__builtin_ia32_vpermilpd256",
    "__builtin_ia32_vpermilpd512",
    "__builtin_ia32_vpermilps",
    "__builtin_ia32_vpermilps256",
    "__builtin_ia32_vpermilps512",
    "__builtin_ia32_vpermilvarpd",
    "__builtin_ia32_vpermilvarpd256",
    "__builtin_ia32_vpermilvarpd512",
    "__builtin_ia32_vpermilvarps",
    "__builtin_ia32_vpermilvarps256",
    "__builtin_ia32_vpermilvarps512",
    "__builtin_ia32_vpmadd52huq128",
    "__builtin_ia32_vpmadd52huq256",
    "__builtin_ia32_vpmadd52huq512",
    "__builtin_ia32_vpmadd52luq128",
    "__builtin_ia32_vpmadd52luq256",
    "__builtin_ia32_vpmadd52luq512",
    "__builtin_ia32_vpmultishiftqb128",
    "__builtin_ia32_vpmultishiftqb256",
    "__builtin_ia32_vpmultishiftqb512",
    "__builtin_ia32_vpshldd128",
    "__builtin_ia32_vpshldd256",
    "__builtin_ia32_vpshldd512",
    "__builtin_ia32_vpshldq128",
    "__builtin_ia32_vpshldq256",
    "__builtin_ia32_vpshldq512",
    "__builtin_ia32_vpshldw128",
    "__builtin_ia32_vpshldw256",
    "__builtin_ia32_vpshldw512",
    "__builtin_ia32_vpshrdd128",
    "__builtin_ia32_vpshrdd256",
    "__builtin_ia32_vpshrdd512",
    "__builtin_ia32_vpshrdq128",
    "__builtin_ia32_vpshrdq256",
    "__builtin_ia32_vpshrdq512",
    "__builtin_ia32_vpshrdw128",
    "__builtin_ia32_vpshrdw256",
    "__builtin_ia32_vpshrdw512",
    "__builtin_ia32_vpshufbitqmb128_mask",
    "__builtin_ia32_vpshufbitqmb256_mask",
    "__builtin_ia32_vpshufbitqmb512_mask",
    "__builtin_ia32_vtestcpd",
    "__builtin_ia32_vtestcpd256",
    "__builtin_ia32_vtestcps",
    "__builtin_ia32_vtestcps256",
    "__builtin_ia32_vtestnzcpd",
    "__builtin_ia32_vtestnzcpd256",
    "__builtin_ia32_vtestnzcps",
    "__builtin_ia32_vtestnzcps256",
    "__builtin_ia32_vtestzpd",
    "__builtin_ia32_vtestzpd256",
    "__builtin_ia32_vtestzps",
    "__builtin_ia32_vtestzps256",
    "__builtin_inf",
    "__builtin_infd128",
    "__builtin_infd32",
    "__builtin_infd64",
    "__builtin_infd64x",
    "__builtin_infer_alloc_token",
    "__builtin_inff",
    "__builtin_inff128",
    "__builtin_inff16",
    "__builtin_infl",
    "__builtin_is_aligned",
    "__builtin_is_constant_evaluated",
    "__builtin_is_within_lifetime",
    "__builtin_isfinite",
    "__builtin_isfpclass",
    "__builtin_isgreater",
    "__builtin_isgreaterequal",
    "__builtin_isinf",
    "__builtin_isinf_sign",
    "__builtin_isless",
    "__builtin_islessequal",
    "__builtin_islessgreater",
    "__builtin_isnan",
    "__builtin_isnormal",
    "__builtin_issignaling",
    "__builtin_issubnormal",
    "__builtin_isunordered",
    "__builtin_iszero",
    "__builtin_labs",
    "__builtin_launder",
    "__builtin_llabs",
    "__builtin_memchr",
    "__builtin_memcmp",
    "__builtin_memcpy",
    "__builtin_memmove",
    "__builtin_mul_overflow",
    "__builtin_nan",
    "__builtin_nand128",
    "__builtin_nand32",
    "__builtin_nand64",
    "__builtin_nand64x",
    "__builtin_nanf",
    "__builtin_nanf128",
    "__builtin_nanf16",
    "__builtin_nanl",
    "__builtin_nans",
    "__builtin_nansd128",
    "__builtin_nansd32",
    "__builtin_nansd64",
    "__builtin_nansd64x",
    "__builtin_nansf",
    "__builtin_nansf128",
    "__builtin_nansf16",
    "__builtin_nansl",
    "__builtin_object_size",
    "__builtin_operator_delete",
    "__builtin_operator_new",
    "__builtin_os_log_format_buffer_size",
    "__builtin_parity",
    "__builtin_parityl",
    "__builtin_parityll",
    "__builtin_popcount",
    "__builtin_popcountg",
    "__builtin_popcountl",
    "__builtin_popcountll",
    "__builtin_ptrauth_string_discriminator",
    "__builtin_reduce_add",
    "__builtin_reduce_and",
    "__builtin_reduce_max",
    "__builtin_reduce_min",
    "__builtin_reduce_mul",
    "__builtin_reduce_or",
    "__builtin_reduce_xor",
    "__builtin_rotateleft16",
    "__builtin_rotateleft32",
    "__builtin_rotateleft64",
    "__builtin_rotateleft8",
    "__builtin_rotateright16",
    "__builtin_rotateright32",
    "__builtin_rotateright64",
    "__builtin_rotateright8",
    "__builtin_sadd_overflow",
    "__builtin_saddl_overflow",
    "__builtin_saddll_overflow",
    "__builtin_signbit",
    "__builtin_signbitf",
    "__builtin_signbitl",
    "__builtin_smul_overflow",
    "__builtin_smull_overflow",
    "__builtin_smulll_overflow",
    "__builtin_ssub_overflow",
    "__builtin_ssubl_overflow",
    "__builtin_ssubll_overflow",
    "__builtin_stdc_bit_ceil",
    "__builtin_stdc_bit_floor",
    "__builtin_stdc_bit_width",
    "__builtin_stdc_count_ones",
    "__builtin_stdc_count_zeros",
    "__builtin_stdc_first_leading_one",
    "__builtin_stdc_first_leading_zero",
    "__builtin_stdc_first_trailing_one",
    "__builtin_stdc_first_trailing_zero",
    "__builtin_stdc_has_single_bit",
    "__builtin_stdc_leading_ones",
    "__builtin_stdc_leading_zeros",
    "__builtin_stdc_rotate_left",
    "__builtin_stdc_rotate_right",
    "__builtin_stdc_trailing_ones",
    "__builtin_stdc_trailing_zeros",
    "__builtin_strchr",
    "__builtin_strcmp",
    "__builtin_strlen",
    "__builtin_strncmp",
    "__builtin_sub_overflow",
    "__builtin_subc",
    "__builtin_subcb",
    "__builtin_subcl",
    "__builtin_subcll",
    "__builtin_subcs",
    "__builtin_uadd_overflow",
    "__builtin_uaddl_overflow",
    "__builtin_uaddll_overflow",
    "__builtin_umul_overflow",
    "__builtin_umull_overflow",
    "__builtin_umulll_overflow",
    "__builtin_usub_overflow",
    "__builtin_usubl_overflow",
    "__builtin_usubll_overflow",
    "__builtin_wcschr",
    "__builtin_wcscmp",
    "__builtin_wcslen",
    "__builtin_wcsncmp",
    "__builtin_wmemchr",
    "__builtin_wmemcmp",
    "__builtin_wmemcpy",
    "__builtin_wmemmove",
    "__c11_atomic_is_lock_free",
    "__lzcnt",
    "__lzcnt16",
    "__lzcnt64",
    "__noop",
    "__popcnt",
    "__popcnt16",
    "__popcnt64",
    "_lrotl",
    "_lrotr",
    "_rotl",
    "_rotl16",
    "_rotl64",
    "_rotl8",
    "_rotr",
    "_rotr16",
    "_rotr64",
    "_rotr8",
    "addressof",
    "as_const",
    "bcmp",
    "forward",
    "forward_like",
    "memchr",
    "memcmp",
    "memcpy",
    "memmove",
    "move",
    "move_if_noexcept",
    "stdc_bit_ceil_uc",
    "stdc_bit_ceil_ui",
    "stdc_bit_ceil_ul",
    "stdc_bit_ceil_ull",
    "stdc_bit_ceil_us",
    "stdc_bit_floor_uc",
    "stdc_bit_floor_ui",
    "stdc_bit_floor_ul",
    "stdc_bit_floor_ull",
    "stdc_bit_floor_us",
    "stdc_bit_width_uc",
    "stdc_bit_width_ui",
    "stdc_bit_width_ul",
    "stdc_bit_width_ull",
    "stdc_bit_width_us",
    "stdc_count_ones_uc",
    "stdc_count_ones_ui",
    "stdc_count_ones_ul",
    "stdc_count_ones_ull",
    "stdc_count_ones_us",
    "stdc_count_zeros_uc",
    "stdc_count_zeros_ui",
    "stdc_count_zeros_ul",
    "stdc_count_zeros_ull",
    "stdc_count_zeros_us",
    "stdc_first_leading_one_uc",
    "stdc_first_leading_one_ui",
    "stdc_first_leading_one_ul",
    "stdc_first_leading_one_ull",
    "stdc_first_leading_one_us",
    "stdc_first_leading_zero_uc",
    "stdc_first_leading_zero_ui",
    "stdc_first_leading_zero_ul",
    "stdc_first_leading_zero_ull",
    "stdc_first_leading_zero_us",
    "stdc_first_trailing_one_uc",
    "stdc_first_trailing_one_ui",
    "stdc_first_trailing_one_ul",
    "stdc_first_trailing_one_ull",
    "stdc_first_trailing_one_us",
    "stdc_first_trailing_zero_uc",
    "stdc_first_trailing_zero_ui",
    "stdc_first_trailing_zero_ul",
    "stdc_first_trailing_zero_ull",
    "stdc_first_trailing_zero_us",
    "stdc_has_single_bit_uc",
    "stdc_has_single_bit_ui",
    "stdc_has_single_bit_ul",
    "stdc_has_single_bit_ull",
    "stdc_has_single_bit_us",
    "stdc_leading_ones_uc",
    "stdc_leading_ones_ui",
    "stdc_leading_ones_ul",
    "stdc_leading_ones_ull",
    "stdc_leading_ones_us",
    "stdc_leading_zeros_uc",
    "stdc_leading_zeros_ui",
    "stdc_leading_zeros_ul",
    "stdc_leading_zeros_ull",
    "stdc_leading_zeros_us",
    "stdc_memreverse8u16",
    "stdc_memreverse8u32",
    "stdc_memreverse8u64",
    "stdc_memreverse8u8",
    "stdc_rotate_left_uc",
    "stdc_rotate_left_ui",
    "stdc_rotate_left_ul",
    "stdc_rotate_left_ull",
    "stdc_rotate_left_us",
    "stdc_rotate_right_uc",
    "stdc_rotate_right_ui",
    "stdc_rotate_right_ul",
    "stdc_rotate_right_ull",
    "stdc_rotate_right_us",
    "stdc_trailing_ones_uc",
    "stdc_trailing_ones_ui",
    "stdc_trailing_ones_ul",
    "stdc_trailing_ones_ull",
    "stdc_trailing_ones_us",
    "stdc_trailing_zeros_uc",
    "stdc_trailing_zeros_ui",
    "stdc_trailing_zeros_ul",
    "stdc_trailing_zeros_ull",
    "stdc_trailing_zeros_us",
    "strchr",
    "strcmp",
    "strlen",
    "strncmp",
    "wcschr",
    "wcscmp",
    "wcslen",
    "wcsncmp",
    "wmemchr",
    "wmemcmp",
    "wmemcpy",
    "wmemmove",
];
