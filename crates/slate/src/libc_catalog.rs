use slate_ir::ctype::{CTypeKind, QualType};
use slate_ir::{self as ir, Type, TypeDefinitionKind};

#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub enum Kind {
    Function,
    Global,
    Type,
    Constant,
}

pub struct Symbol {
    pub name: &'static str,
    pub rust_path: &'static str,
    pub targets: &'static [&'static str],
    pub kind: Kind,
    pub shape: Option<&'static str>,
}

include!("libc_symbols_table.rs");

const MSVC_X86: &[&str] = &["i686-pc-windows-msvc", "x86_64-pc-windows-msvc"];
const MSVC_X64: &[&str] = &["x86_64-pc-windows-msvc"];
const MSVC_X64_ARM64: &[&str] = &["x86_64-pc-windows-msvc", "aarch64-pc-windows-msvc"];
const MSVC_IA32: &[&str] = &["i686-pc-windows-msvc"];

const fn msvc_intrinsic(
    name: &'static str,
    rust_path: &'static str,
    targets: &'static [&'static str],
) -> Symbol {
    Symbol {
        name,
        rust_path,
        targets,
        kind: Kind::Function,
        shape: None,
    }
}

const MSVC_INTRINSICS: &[Symbol] = &[
    msvc_intrinsic("__movsb", "slate_support::__movsb", MSVC_X86),
    msvc_intrinsic("__movsw", "slate_support::__movsw", MSVC_X86),
    msvc_intrinsic("__movsd", "slate_support::__movsd", MSVC_X86),
    msvc_intrinsic("__movsq", "slate_support::__movsq", MSVC_X64),
    msvc_intrinsic("__stosb", "slate_support::__stosb", MSVC_X86),
    msvc_intrinsic("__stosw", "slate_support::__stosw", MSVC_X86),
    msvc_intrinsic("__stosd", "slate_support::__stosd", MSVC_X86),
    msvc_intrinsic("__stosq", "slate_support::__stosq", MSVC_X64),
    msvc_intrinsic("__cpuid", "slate_support::__cpuid", MSVC_X86),
    msvc_intrinsic("__cpuidex", "slate_support::__cpuidex", MSVC_X86),
    msvc_intrinsic("_addcarry_u32", "slate_support::_addcarry_u32", MSVC_X86),
    msvc_intrinsic("_subborrow_u32", "slate_support::_subborrow_u32", MSVC_X86),
    msvc_intrinsic("_addcarry_u64", "slate_support::_addcarry_u64", MSVC_X64),
    msvc_intrinsic("_subborrow_u64", "slate_support::_subborrow_u64", MSVC_X64),
    msvc_intrinsic("__mulh", "slate_support::__mulh", MSVC_X64_ARM64),
    msvc_intrinsic("__umulh", "slate_support::__umulh", MSVC_X64_ARM64),
    msvc_intrinsic("_mul128", "slate_support::_mul128", MSVC_X64),
    msvc_intrinsic("_umul128", "slate_support::_umul128", MSVC_X64),
    msvc_intrinsic("__emul", "slate_support::__emul", MSVC_X86),
    msvc_intrinsic("__emulu", "slate_support::__emulu", MSVC_X86),
    msvc_intrinsic("_mm_loadh_pi", "slate_support::_mm_loadh_pi", MSVC_X86),
    msvc_intrinsic("_mm_loadl_pi", "slate_support::_mm_loadl_pi", MSVC_X86),
    msvc_intrinsic("_mm_storeh_pi", "slate_support::_mm_storeh_pi", MSVC_X86),
    msvc_intrinsic("_mm_storel_pi", "slate_support::_mm_storel_pi", MSVC_X86),
];

macro_rules! support_intrinsics {
    ($targets:expr; $($name:literal)*) => {
        &[$(msvc_intrinsic($name, concat!("slate_support::", $name), $targets)),*]
    };
}

const MSVC_MMX: &[Symbol] = support_intrinsics!(MSVC_IA32;
    "_m_empty" "_m_from_int" "_m_to_int" "_m_packsswb" "_m_packssdw" "_m_packuswb"
    "_m_punpckhbw" "_m_punpckhwd" "_m_punpckhdq" "_m_punpcklbw" "_m_punpcklwd" "_m_punpckldq"
    "_m_paddb" "_m_paddw" "_m_paddd" "_m_paddsb" "_m_paddsw" "_m_paddusb" "_m_paddusw"
    "_m_psubb" "_m_psubw" "_m_psubd" "_m_psubsb" "_m_psubsw" "_m_psubusb" "_m_psubusw"
    "_m_pmaddwd" "_m_pmulhw" "_m_pmullw" "_m_psllw" "_m_psllwi" "_m_pslld" "_m_pslldi"
    "_m_psllq" "_m_psllqi" "_m_psrlw" "_m_psrlwi" "_m_psrld" "_m_psrldi" "_m_psrlq" "_m_psrlqi"
    "_m_psraw" "_m_psrawi" "_m_psrad" "_m_psradi" "_m_pand" "_m_pandn" "_m_por" "_m_pxor"
    "_m_pcmpeqb" "_m_pcmpeqw" "_m_pcmpeqd" "_m_pcmpgtb" "_m_pcmpgtw" "_m_pcmpgtd"
    "_mm_setzero_si64" "_mm_set_pi32" "_mm_set_pi16" "_mm_set_pi8" "_mm_setr_pi32"
    "_mm_setr_pi16" "_mm_setr_pi8" "_mm_set1_pi32" "_mm_set1_pi16" "_mm_set1_pi8"
    "_mm_cvt_ps2pi" "_mm_cvtt_ps2pi" "_mm_cvt_pi2ps" "_mm_stream_pi" "_m_pextrw" "_m_pinsrw"
    "_m_pmaxsw" "_m_pmaxub" "_m_pminsw" "_m_pminub" "_m_pmovmskb" "_m_pmulhuw" "_m_pshufw"
    "_m_maskmovq" "_m_pavgb" "_m_pavgw" "_m_psadbw" "_mm_cvtpd_pi32" "_mm_cvttpd_pi32"
    "_mm_cvtpi32_pd" "_mm_add_si64" "_mm_sub_si64" "_mm_mul_su32" "_mm_set_epi64"
    "_mm_setr_epi64" "_mm_set1_epi64" "_mm_movpi64_epi64" "_mm_movepi64_pi64" "_mm_abs_pi8"
    "_mm_abs_pi16" "_mm_abs_pi32" "_mm_alignr_pi8" "_mm_hadd_pi16" "_mm_hadd_pi32"
    "_mm_hadds_pi16" "_mm_hsub_pi16" "_mm_hsub_pi32" "_mm_hsubs_pi16" "_mm_maddubs_pi16"
    "_mm_mulhrs_pi16" "_mm_shuffle_pi8" "_mm_sign_pi8" "_mm_sign_pi16" "_mm_sign_pi32"
);

const MSVC_3DNOW: &[&str] = &[
    "_m_femms",
    "_m_from_float",
    "_m_pavgusb",
    "_m_pf2id",
    "_m_pf2iw",
    "_m_pfacc",
    "_m_pfadd",
    "_m_pfcmpeq",
    "_m_pfcmpge",
    "_m_pfcmpgt",
    "_m_pfmax",
    "_m_pfmin",
    "_m_pfmul",
    "_m_pfnacc",
    "_m_pfpnacc",
    "_m_pfrcp",
    "_m_pfrcpit1",
    "_m_pfrcpit2",
    "_m_pfrsqit1",
    "_m_pfrsqrt",
    "_m_pfsub",
    "_m_pfsubr",
    "_m_pi2fd",
    "_m_pi2fw",
    "_m_pmulhrw",
    "_m_pswapd",
    "_m_to_float",
];

pub fn unsupported_intrinsic_feature(name: &str, target: &str) -> Option<&'static str> {
    (MSVC_IA32.contains(&target) && MSVC_3DNOW.contains(&name)).then_some("3dnow")
}

const X86_64_TARGETS: &[&str] = &[
    "x86_64-unknown-linux-gnu",
    "x86_64-unknown-linux-musl",
    "x86_64-apple-darwin",
    "x86_64-unknown-freebsd",
    "x86_64-linux-android",
    "x86_64-pc-windows-msvc",
];
const X86_TARGETS: &[&str] = &[
    "x86_64-unknown-linux-gnu",
    "x86_64-unknown-linux-musl",
    "x86_64-apple-darwin",
    "x86_64-unknown-freebsd",
    "x86_64-linux-android",
    "x86_64-pc-windows-msvc",
    "i686-unknown-linux-gnu",
    "i686-pc-windows-msvc",
];

const X86_BUILTINS: &[Symbol] = support_intrinsics!(X86_TARGETS;
    "__builtin_ia32_tzcnt_u16" "__builtin_ia32_tzcnt_u32" "__builtin_ia32_lzcnt_u16"
    "__builtin_ia32_lzcnt_u32" "__builtin_ia32_pdep_si" "__builtin_ia32_pext_si"
    "__builtin_ia32_addcarryx_u32" "__builtin_ia32_subborrow_u32"
    "__builtin_ia32_rdrand16_step" "__builtin_ia32_rdrand32_step"
    "__builtin_ia32_rdseed16_step" "__builtin_ia32_rdseed32_step" "__builtin_ia32_rdtscp"
    "__builtin_ia32_movnti" "__builtin_ia32_xsave" "__builtin_ia32_xrstor"
    "__builtin_ia32_xsaveopt" "__builtin_ia32_xsavec" "__builtin_ia32_xsaves"
    "__builtin_ia32_xrstors"
);

const GCC_MMX_BUILTINS: &[Symbol] = support_intrinsics!(X86_TARGETS;
    "__builtin_ia32_vec_init_v2si" "__builtin_ia32_vec_init_v4hi" "__builtin_ia32_vec_init_v8qi"
    "__builtin_ia32_vec_ext_v2si" "__builtin_ia32_vec_ext_v4hi" "__builtin_ia32_vec_set_v4hi"
    "__builtin_ia32_packsswb" "__builtin_ia32_packssdw" "__builtin_ia32_packuswb"
    "__builtin_ia32_punpckhbw" "__builtin_ia32_punpckhwd" "__builtin_ia32_punpckhdq"
    "__builtin_ia32_punpcklbw" "__builtin_ia32_punpcklwd" "__builtin_ia32_punpckldq"
    "__builtin_ia32_paddb" "__builtin_ia32_paddw" "__builtin_ia32_paddd" "__builtin_ia32_paddq"
    "__builtin_ia32_paddsb" "__builtin_ia32_paddsw" "__builtin_ia32_paddusb"
    "__builtin_ia32_paddusw" "__builtin_ia32_psubb" "__builtin_ia32_psubw" "__builtin_ia32_psubd"
    "__builtin_ia32_psubq" "__builtin_ia32_psubsb" "__builtin_ia32_psubsw"
    "__builtin_ia32_psubusb" "__builtin_ia32_psubusw" "__builtin_ia32_pmaddwd"
    "__builtin_ia32_pmulhw" "__builtin_ia32_pmullw" "__builtin_ia32_psllw" "__builtin_ia32_psllwi"
    "__builtin_ia32_pslld" "__builtin_ia32_pslldi" "__builtin_ia32_psllq" "__builtin_ia32_psllqi"
    "__builtin_ia32_psrlw" "__builtin_ia32_psrlwi" "__builtin_ia32_psrld" "__builtin_ia32_psrldi"
    "__builtin_ia32_psrlq" "__builtin_ia32_psrlqi" "__builtin_ia32_psraw" "__builtin_ia32_psrawi"
    "__builtin_ia32_psrad" "__builtin_ia32_psradi" "__builtin_ia32_pand" "__builtin_ia32_pandn"
    "__builtin_ia32_por" "__builtin_ia32_pxor" "__builtin_ia32_pcmpeqb" "__builtin_ia32_pcmpeqw"
    "__builtin_ia32_pcmpeqd" "__builtin_ia32_pcmpgtb" "__builtin_ia32_pcmpgtw"
    "__builtin_ia32_pcmpgtd" "__builtin_ia32_pmaxsw" "__builtin_ia32_pmaxub"
    "__builtin_ia32_pminsw" "__builtin_ia32_pminub" "__builtin_ia32_pmovmskb"
    "__builtin_ia32_pmulhuw" "__builtin_ia32_pavgb" "__builtin_ia32_pavgw"
    "__builtin_ia32_psadbw" "__builtin_ia32_pshufw" "__builtin_ia32_maskmovq"
    "__builtin_ia32_movntq" "__builtin_ia32_cvtps2pi" "__builtin_ia32_cvttps2pi"
    "__builtin_ia32_cvtpi2ps" "__builtin_ia32_pabsb" "__builtin_ia32_pabsw" "__builtin_ia32_pabsd"
    "__builtin_ia32_phaddw" "__builtin_ia32_phaddd" "__builtin_ia32_phaddsw"
    "__builtin_ia32_phsubw" "__builtin_ia32_phsubd" "__builtin_ia32_phsubsw"
    "__builtin_ia32_pmaddubsw" "__builtin_ia32_pmulhrsw" "__builtin_ia32_pshufb"
    "__builtin_ia32_psignb" "__builtin_ia32_psignw" "__builtin_ia32_psignd"
    "__builtin_ia32_palignr"
);

const X86_64_BUILTINS: &[Symbol] = support_intrinsics!(X86_64_TARGETS;
    "__builtin_ia32_tzcnt_u64" "__builtin_ia32_lzcnt_u64" "__builtin_ia32_pdep_di"
    "__builtin_ia32_pext_di" "__builtin_ia32_addcarryx_u64" "__builtin_ia32_subborrow_u64"
    "__builtin_ia32_rdrand64_step" "__builtin_ia32_rdseed64_step" "__builtin_ia32_movnti64"
    "__builtin_ia32_xsave64" "__builtin_ia32_xrstor64" "__builtin_ia32_xsaveopt64"
    "__builtin_ia32_xsavec64" "__builtin_ia32_xsaves64" "__builtin_ia32_xrstors64"
);

include!("msvc_simd_table.rs");

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum VectorType {
    M64,
    M128,
    M128i,
    M128d,
    M256,
    M256i,
    M256d,
}

impl VectorType {
    fn from_typedef(name: &str) -> Option<Self> {
        Some(match name {
            "__m64" => Self::M64,
            "__m128" => Self::M128,
            "__m128i" => Self::M128i,
            "__m128d" => Self::M128d,
            "__m256" => Self::M256,
            "__m256i" => Self::M256i,
            "__m256d" => Self::M256d,
            _ => return None,
        })
    }

    fn of_vector(ty: &Type) -> Option<Self> {
        let Type::Vector {
            element,
            lanes,
            scalable: None,
        } = ty
        else {
            return None;
        };
        let element_bits = match element {
            ir::NumericType::Integer {
                width,
                bit_precise: false,
                ..
            } => *width,
            ir::NumericType::Float(ir::FloatType::F32) => 32,
            ir::NumericType::Float(ir::FloatType::F64) => 64,
            #[expect(
                slate::sensitive_wildcard,
                reason = "intrinsic vector types hold plain integers, f32 or f64 lanes"
            )]
            _ => return None,
        };
        Some(match (element_bits * lanes, element) {
            (64, _) => Self::M64,
            (128, ir::NumericType::Float(ir::FloatType::F32)) => Self::M128,
            (128, ir::NumericType::Float(_)) => Self::M128d,
            (128, _) => Self::M128i,
            (256, ir::NumericType::Float(ir::FloatType::F32)) => Self::M256,
            (256, ir::NumericType::Float(_)) => Self::M256d,
            (256, _) => Self::M256i,
            _ => return None,
        })
    }

    pub fn rust_path(self, pointer_width: u32) -> String {
        let name = match self {
            Self::M64 => return "slate_support::__m64".into(),
            Self::M128 => "__m128",
            Self::M128i => "__m128i",
            Self::M128d => "__m128d",
            Self::M256 => "__m256",
            Self::M256i => "__m256i",
            Self::M256d => "__m256d",
        };
        let arch = if pointer_width == 64 { "x86_64" } else { "x86" };
        format!("core::arch::{arch}::{name}")
    }
}

pub fn vector_type(
    ty: &Type,
    ctypes: &ir::CTypeTable,
    mut c: Option<QualType>,
) -> Option<VectorType> {
    if let Some(vector) = VectorType::of_vector(ty) {
        return Some(vector);
    }
    if !matches!(ty, Type::Defined(_)) {
        return None;
    }
    while let Some(qual) = c {
        match ctypes.types.kind(qual.ty) {
            CTypeKind::Typedef {
                name, underlying, ..
            } => {
                if let Some(vector) = VectorType::from_typedef(name) {
                    return Some(vector);
                }
                c = Some(*underlying);
            }
            CTypeKind::TypeOf { underlying, .. } | CTypeKind::Macro { underlying, .. } => {
                c = Some(*underlying)
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only a typedef chain can name an intrinsic vector type"
            )]
            _ => return None,
        }
    }
    None
}

pub struct SignatureVectors {
    pub parameters: Vec<Option<VectorType>>,
    pub ret: Option<VectorType>,
}

pub fn signature_vectors(
    ty: &Type,
    ctypes: &ir::CTypeTable,
    c: Option<QualType>,
) -> SignatureVectors {
    let (cparams, cret) = c
        .and_then(|c| match ctypes.types.kind(c.ty) {
            CTypeKind::Function { params, ret, .. } => Some((params.as_slice(), Some(*ret))),
            _ => None,
        })
        .unwrap_or((&[], None));
    let Type::Function {
        parameters,
        return_type,
        ..
    } = ty
    else {
        return SignatureVectors {
            parameters: Vec::new(),
            ret: None,
        };
    };
    SignatureVectors {
        parameters: parameters
            .iter()
            .enumerate()
            .map(|(index, ty)| vector_type(ty, ctypes, cparams.get(index).copied()))
            .collect(),
        ret: return_type
            .as_deref()
            .and_then(|ty| vector_type(ty, ctypes, cret)),
    }
}

pub fn lookup(name: &str, target: &str, kind: Kind) -> Option<&'static Symbol> {
    let start = SYMBOLS.partition_point(|symbol| (symbol.kind, symbol.name) < (kind, name));
    let generated = SYMBOLS[start..]
        .iter()
        .take_while(|symbol| symbol.kind == kind && symbol.name == name)
        .find(|symbol| symbol.targets.contains(&target));
    if generated.is_some() || kind != Kind::Function {
        return generated;
    }
    let msvc: [&[Symbol]; 3] = if target.ends_with("-windows-msvc") {
        [MSVC_INTRINSICS, MSVC_MMX, MSVC_SIMD]
    } else {
        [&[]; 3]
    };
    msvc.into_iter()
        .chain([X86_BUILTINS, GCC_MMX_BUILTINS, X86_64_BUILTINS])
        .flatten()
        .find(|symbol| symbol.name == name && symbol.targets.contains(&target))
}

const fn sorted_by_kind_and_name(symbols: &[Symbol]) -> bool {
    let mut index = 1;
    while index < symbols.len() {
        let (before, after) = (&symbols[index - 1], &symbols[index]);
        if before.kind as u8 > after.kind as u8 {
            return false;
        }
        if before.kind as u8 == after.kind as u8 {
            let (left, right) = (before.name.as_bytes(), after.name.as_bytes());
            let mut at = 0;
            while at < left.len() && at < right.len() && left[at] == right[at] {
                at += 1;
            }
            if at < left.len() && (at == right.len() || left[at] > right[at]) {
                return false;
            }
        }
        index += 1;
    }
    true
}

const _: () = assert!(sorted_by_kind_and_name(SYMBOLS));

pub fn shape(
    ty: &Type,
    definitions: &[slate_parser::ast::Span<ir::TypeDefinition>],
    ctypes: &ir::CTypeTable,
    c: Option<QualType>,
    record: &impl Fn(&str) -> Option<String>,
    pointer_width: u32,
) -> Option<String> {
    fn inner(
        ty: &Type,
        definitions: &[slate_parser::ast::Span<ir::TypeDefinition>],
        ctypes: &ir::CTypeTable,
        mut c: Option<QualType>,
        record: &impl Fn(&str) -> Option<String>,
        pointer_width: u32,
        depth: usize,
    ) -> Option<String> {
        if depth > 32 {
            return None;
        }
        let recurse =
            |ty: &Type, c| inner(ty, definitions, ctypes, c, record, pointer_width, depth + 1);
        while let Some(qual) = c {
            match ctypes.types.kind(qual.ty) {
                CTypeKind::Typedef {
                    name, underlying, ..
                } => {
                    let pointer_integer = match name.as_str() {
                        "size_t" | "__size_t" | "uintptr_t" | "SIZE_T" | "ULONG_PTR"
                        | "UINT_PTR" | "DWORD_PTR" => Some("usize"),
                        "ssize_t" | "__ssize_t" | "intptr_t" | "ptrdiff_t" | "SSIZE_T"
                        | "LONG_PTR" | "INT_PTR" => Some("isize"),
                        _ => None,
                    };
                    if let Some(name) = pointer_integer
                        && matches!(ty, Type::Numeric(ir::NumericType::Integer { width, signed, bit_precise: false })
                            if *width == pointer_width && *signed == (name == "isize"))
                    {
                        return Some(name.into());
                    }
                    if let Some(vector) = VectorType::from_typedef(name)
                        && matches!(ty, Type::Defined(_))
                    {
                        return Some(vector.rust_path(pointer_width));
                    }
                    c = Some(*underlying);
                }
                CTypeKind::TypeOf { underlying, .. } | CTypeKind::Macro { underlying, .. } => {
                    c = Some(*underlying)
                }
                CTypeKind::Char => return Some("core::ffi::c_char".into()),
                #[expect(
                    slate::sensitive_wildcard,
                    reason = "plain char is the only kind spelled from its C type here; every other kind is spelled from its IR type below"
                )]
                _ => break,
            }
        }
        Some(match ty {
            Type::Void => "core::ffi::c_void".into(),
            Type::Bool => "bool".into(),
            Type::Numeric(ir::NumericType::Integer {
                width,
                signed,
                bit_precise: false,
            }) if matches!(width, 8 | 16 | 32 | 64 | 128) => {
                format!("{}{width}", if *signed { 'i' } else { 'u' })
            }
            Type::Numeric(ir::NumericType::Float(ir::FloatType::F32)) => "f32".into(),
            Type::Numeric(ir::NumericType::Float(ir::FloatType::F64)) => "f64".into(),
            Type::Vector { .. } => VectorType::of_vector(ty)?.rust_path(pointer_width),
            Type::Defined(id) => {
                let definition = definitions
                    .iter()
                    .find(|definition| definition.value.id == *id)?;
                match &definition.kind {
                    TypeDefinitionKind::Alias(ty)
                    | TypeDefinitionKind::Enum {
                        underlying: Some(ty),
                        ..
                    } => recurse(ty, c)?,
                    TypeDefinitionKind::Record { .. } => record(definition.name.as_deref()?)?,
                    _ => return None,
                }
            }
            Type::Pointer {
                pointee,
                is_const,
                access,
                space: ir::PointerSpace::Default,
            } if access.is_plain() => {
                let c = c.and_then(|c| match ctypes.types.kind(c.ty) {
                    CTypeKind::Pointer(pointee, _) => Some(*pointee),
                    _ => None,
                });
                if matches!(**pointee, Type::Function { .. }) {
                    format!("Option<{}>", recurse(pointee, c)?)
                } else {
                    format!(
                        "*{} {}",
                        if *is_const { "const" } else { "mut" },
                        recurse(pointee, c)?
                    )
                }
            }
            Type::Array {
                element,
                length: Some(length),
            } => format!("[{}; {length}]", recurse(element, None)?),
            Type::Function {
                parameters,
                return_type,
                variadic,
                prototyped: true,
                convention,
            } => {
                let abi = match convention {
                    ir::CallConv::C => "C",
                    ir::CallConv::X86Stdcall => "stdcall",
                    #[expect(
                        slate::sensitive_wildcard,
                        reason = "the catalog spells only the C and stdcall pointers libc headers use; None leaves any other signature out of the catalog"
                    )]
                    _ => return None,
                };
                let (cparams, cret) = c
                    .and_then(|c| match ctypes.types.kind(c.ty) {
                        CTypeKind::Function {
                            params,
                            ret,
                            variadic: _,
                            convention: _,
                            ..
                        } => Some((params.as_slice(), *ret)),
                        _ => None,
                    })
                    .map_or((&[][..], None), |(params, ret)| (params, Some(ret)));
                let mut params = parameters
                    .iter()
                    .enumerate()
                    .map(|(index, ty)| recurse(ty, cparams.get(index).copied()))
                    .collect::<Option<Vec<_>>>()?;
                if *variadic {
                    params.push("...".into());
                }
                let ret = match return_type {
                    Some(ty) if !matches!(**ty, Type::Void) => recurse(ty, cret)?,
                    _ => "()".into(),
                };
                format!("unsafe extern \"{abi}\" fn({}) -> {ret}", params.join(", "))
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "the types with a libc spelling are listed; None makes the catalog decline any other type"
            )]
            _ => return None,
        })
    }
    inner(ty, definitions, ctypes, c, record, pointer_width, 0)
}

pub fn function_type(function: &ir::Function) -> Option<Type> {
    let ir::Parameters::Prototype { fixed, variadic } = &function.parameters else {
        return None;
    };
    if function.symbol.weak
        || function.symbol.alias.is_some()
        || function.symbol.weakref.is_some()
        || function.symbol.ifunc.is_some()
        || function.symbol.fallback.is_some()
        || !function.semantics.target.is_empty()
    {
        return None;
    }
    Some(Type::Function {
        parameters: fixed.iter().map(|param| param.ty.clone()).collect(),
        return_type: function.return_type.clone().map(Box::new),
        variadic: *variadic,
        prototyped: true,
        convention: function
            .abi
            .as_ref()
            .map_or(ir::CallConv::C, |abi| abi.calling),
    })
}

pub fn link_name<'a>(name: &'a str, symbol: &'a ir::SymbolAttributes) -> &'a str {
    symbol
        .asm_name
        .as_deref()
        .unwrap_or(name)
        .trim_start_matches('\u{1}')
}

pub fn parameters(shape: &str) -> Vec<&str> {
    let Some((_, rest)) = shape.split_once(" fn(") else {
        return Vec::new();
    };
    let mut depth = 0;
    let mut start = 0;
    let mut params = Vec::new();
    for (index, c) in rest.char_indices() {
        match c {
            '(' | '<' | '[' => depth += 1,
            ')' if depth == 0 => {
                if index > start {
                    params.push(rest[start..index].trim());
                }
                break;
            }
            ')' | '>' | ']' if !(c == '>' && rest[..index].ends_with('-')) => depth -= 1,
            ',' if depth == 0 => {
                params.push(rest[start..index].trim());
                start = index + 1;
            }
            _ => {}
        }
    }
    params
}

pub fn layout_key<'a>(
    size: u64,
    align: u64,
    fields: impl IntoIterator<Item = (&'a str, u64, bool)>,
) -> u64 {
    let mut hash = 0xcbf29ce484222325u64;
    let mut feed = |bytes: &[u8]| {
        for byte in bytes {
            hash = (hash ^ u64::from(*byte)).wrapping_mul(0x100000001b3);
        }
    };
    feed(&size.to_le_bytes());
    feed(&align.to_le_bytes());
    for (name, offset, bits) in fields {
        feed(&(name.len() as u64).to_le_bytes());
        feed(name.as_bytes());
        feed(&offset.to_le_bytes());
        feed(&[u8::from(bits)]);
    }
    hash
}

pub fn record_key(definition: &ir::TypeDefinition) -> Option<u64> {
    let TypeDefinitionKind::Record { fields, layout, .. } = &definition.kind else {
        return None;
    };
    match (fields, layout) {
        (Some(fields), Some(layout)) => {
            let fields = fields
                .iter()
                .zip(&layout.offsets)
                .map(|(field, offset)| {
                    (
                        format!(
                            "{}:{}",
                            field.name.as_deref().unwrap_or("<anonymous>"),
                            field_type_key(&field.ty.to_string())
                        ),
                        *offset,
                        field.bit_width.is_some(),
                    )
                })
                .collect::<Vec<_>>();
            Some(layout_key(
                layout.size,
                layout.align,
                fields
                    .iter()
                    .map(|(name, offset, bits)| (name.as_str(), *offset, *bits)),
            ))
        }
        (None, None) => Some(layout_key(0, 1, [])),
        _ => None,
    }
}

pub fn record_path(definition: &ir::TypeDefinition, target: &str) -> Option<&'static str> {
    let name = definition.name.as_deref()?;
    crate::backend::rust_ast::CLIB_RECORD_TYPES
        .iter()
        .find(|record| {
            record
                .aliases
                .iter()
                .any(|alias| alias.names.contains(&name) && alias.targets.contains(&target))
        })
        .map(|record| record.rust_path)
}

pub fn field_type_key(mut ty: &str) -> String {
    let mut out = String::new();
    while let Some(at) = ty.find("@type") {
        out.push_str(&ty[..at + 5]);
        ty = ty[at + 5..].trim_start_matches(|c: char| c.is_ascii_digit());
    }
    out.push_str(ty);
    out.retain(|c| !c.is_whitespace());
    out
}
