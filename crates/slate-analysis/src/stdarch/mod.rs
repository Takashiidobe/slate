pub(crate) mod representation;
mod table;

use slate_parser::ast::Span;
use slate_parser::ir;
use slate_parser::target_info::TargetFamily;

#[derive(Debug)]
pub struct StdarchFn {
    pub name: &'static str,
    pub symbol: &'static str,
    pub params: &'static [StdarchType],
    pub ret: StdarchType,
    pub immediates: &'static [Immediate],
    pub gate: Option<Gate>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Immediate {
    pub position: usize,
    pub lane: Lane,
}

impl StdarchFn {
    pub fn immediate(&self, index: usize) -> Option<Lane> {
        self.immediates
            .iter()
            .find(|immediate| immediate.position == index)
            .map(|immediate| immediate.lane)
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum StdarchType {
    Void,
    Scalar(Lane),
    Pointer {
        mutable: bool,
        pointee: &'static StdarchType,
    },
    Reference {
        mutable: bool,
        pointee: &'static StdarchType,
    },
    Vector {
        name: &'static str,
        element: Lane,
        lanes: u32,
        count: u32,
    },
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum Lane {
    I8,
    I16,
    I32,
    I64,
    U8,
    U16,
    U32,
    U64,
    U128,
    F16,
    F32,
    F64,
    BF16,
    MF8,
}

impl Lane {
    pub fn bits(self) -> u32 {
        match self {
            Lane::I8 | Lane::U8 | Lane::MF8 => 8,
            Lane::I16 | Lane::U16 | Lane::F16 | Lane::BF16 => 16,
            Lane::I32 | Lane::U32 | Lane::F32 => 32,
            Lane::I64 | Lane::U64 | Lane::F64 => 64,
            Lane::U128 => 128,
        }
    }

    pub fn is_float(self) -> bool {
        matches!(self, Lane::F16 | Lane::F32 | Lane::F64)
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum Gate {
    Faminmax,
    MovrsTargetFeature,
    SimdX86Clflushopt,
    StdarchAarch64Rand,
    StdarchArmHints,
    StdarchNeonF16,
    StdarchNeonFcma,
    StdarchNeonFeatLrcpc3,
    StdarchNeonFeatLut,
    StdarchNeonFp8,
    StdarchNeonFtts,
    StdarchNeonI8mm,
    StdarchNeonSm4,
    StdarchX86Avx512Bf16,
    StdarchX86Avx512F16,
    StdarchX86Avx512VlU32ToF32Conversions,
    StdarchX86Avx512vp2intersect,
    StdarchX86Rtm,
}

static AARCH64: [&[StdarchFn]; 3] = [
    table::AARCH64_STDARCH,
    table::AARCH64_ALIASES,
    AARCH64_SUPPORT,
];

const F32X4: StdarchType = StdarchType::Vector {
    name: "float32x4_t",
    element: Lane::F32,
    lanes: 4,
    count: 1,
};
const BF16X4: StdarchType = StdarchType::Vector {
    name: "uint16x4_t",
    element: Lane::BF16,
    lanes: 4,
    count: 1,
};
const BF16X8: StdarchType = StdarchType::Vector {
    name: "uint16x8_t",
    element: Lane::BF16,
    lanes: 8,
    count: 1,
};

const fn support(
    name: &'static str,
    params: &'static [StdarchType],
    ret: StdarchType,
) -> StdarchFn {
    StdarchFn {
        name,
        symbol: name,
        params,
        ret,
        immediates: &[],
        gate: None,
    }
}

static AARCH64_SUPPORT: &[StdarchFn] = &[
    support("vcvt_bf16_f32", &[F32X4], BF16X4),
    support("vcvt_f32_bf16", &[BF16X4], F32X4),
    support(
        "vcvtd_s32_f64",
        &[StdarchType::Scalar(Lane::F64)],
        StdarchType::Scalar(Lane::I32),
    ),
    support(
        "vcvtd_u32_f64",
        &[StdarchType::Scalar(Lane::F64)],
        StdarchType::Scalar(Lane::U32),
    ),
    support(
        "vcvth_bf16_f32",
        &[StdarchType::Scalar(Lane::F32)],
        StdarchType::Scalar(Lane::BF16),
    ),
    support("vcvtq_high_bf16_f32", &[BF16X8, F32X4], BF16X8),
    support("vcvtq_low_bf16_f32", &[F32X4], BF16X8),
    support(
        "vcvts_s64_f32",
        &[StdarchType::Scalar(Lane::F32)],
        StdarchType::Scalar(Lane::I64),
    ),
    support(
        "vcvts_u64_f32",
        &[StdarchType::Scalar(Lane::F32)],
        StdarchType::Scalar(Lane::U64),
    ),
];

pub fn in_slate_support(intrinsic: &StdarchFn) -> bool {
    AARCH64_SUPPORT
        .iter()
        .any(|entry| std::ptr::eq(entry, intrinsic))
}
static X86_64: [&[StdarchFn]; 2] = [table::X86_STDARCH, table::X86_64_STDARCH];
static X86: [&[StdarchFn]; 1] = [table::X86_STDARCH];
static ARM32: [&[StdarchFn]; 1] = [table::ARM_STDARCH];

pub fn tables(family: TargetFamily) -> &'static [&'static [StdarchFn]] {
    match family {
        TargetFamily::AArch64 => &AARCH64,
        TargetFamily::Arm32 => &ARM32,
        TargetFamily::X86_64 => &X86_64,
        TargetFamily::X86 => &X86,
    }
}

pub fn vectors_by_name(family: TargetFamily) -> bool {
    matches!(family, TargetFamily::AArch64 | TargetFamily::Arm32)
}

fn lookup(family: TargetFamily, name: &str) -> Option<&'static StdarchFn> {
    tables(family).iter().find_map(|table| {
        table
            .binary_search_by(|entry| entry.name.cmp(name))
            .ok()
            .map(|index| &table[index])
    })
}

fn numeric_shape(numeric: &ir::NumericType) -> (u32, bool) {
    match numeric {
        ir::NumericType::Integer { width, .. } => (*width, false),
        ir::NumericType::Float(ir::FloatType::F16) => (16, true),
        ir::NumericType::Float(ir::FloatType::F32) => (32, true),
        ir::NumericType::Float(ir::FloatType::F64) => (64, true),
        ir::NumericType::Float(_) => (0, true),
    }
}

fn lane_matches(lane: Lane, numeric: &ir::NumericType) -> bool {
    match lane {
        Lane::BF16 => *numeric == ir::NumericType::Float(ir::FloatType::BF16),
        Lane::MF8 => matches!(
            numeric,
            ir::NumericType::Integer {
                signed: false,
                width: 8,
                ..
            }
        ),
        _ => (lane.bits(), lane.is_float()) == numeric_shape(numeric),
    }
}

fn compatible(module: &ir::Module, c: &ir::Type, rust: StdarchType) -> bool {
    match (c, rust) {
        (ir::Type::Void, StdarchType::Void) => true,
        (ir::Type::Numeric(numeric), StdarchType::Scalar(lane)) => lane_matches(lane, numeric),
        (ir::Type::Pointer { .. }, StdarchType::Pointer { .. } | StdarchType::Reference { .. }) => {
            true
        }
        (
            ir::Type::Vector {
                element,
                lanes,
                scalable: None,
            },
            StdarchType::Vector {
                element: lane,
                lanes: expected,
                count: 1,
                ..
            },
        ) => *lanes == expected && lane_matches(lane, element),
        (ir::Type::Defined(_), StdarchType::Vector { count, .. }) if count > 1 => true,
        (
            ir::Type::Defined(id),
            StdarchType::Vector {
                element,
                lanes,
                count: 1,
                ..
            },
        ) => module
            .types
            .iter()
            .find(|definition| definition.value.id == *id)
            .is_some_and(|definition| {
                matches!(
                    &definition.kind,
                    ir::TypeDefinitionKind::Record {
                        layout: Some(layout),
                        ..
                    } if layout.size == u64::from(lanes) * u64::from(element.bits()) / 8
                )
            }),
        _ => false,
    }
}

pub(crate) fn header_intrinsic(
    module: &ir::Module,
    function: &Span<ir::Function>,
) -> Option<&'static StdarchFn> {
    let family = module.target.family;
    let is_builtin = family == TargetFamily::AArch64
        && function.body.is_none()
        && module
            .metadata
            .get(&function.id)
            .is_some_and(|entries| entries.iter().any(|(key, _)| key == "c_builtin"));
    if function.provenance.system_header.is_none() && !is_builtin {
        return None;
    }
    let intrinsic = lookup(family, &function.name)?;
    let ir::Parameters::Prototype {
        fixed,
        variadic: false,
    } = &function.parameters
    else {
        return None;
    };
    let parameters: Vec<&ir::Type> = fixed.iter().map(|param| &param.ty).collect();
    let return_type = function.return_type.as_ref();
    if parameters.len() != intrinsic.params.len() + intrinsic.immediates.len()
        || !compatible(
            module,
            return_type.unwrap_or(&ir::Type::Void),
            intrinsic.ret,
        )
    {
        return None;
    }
    let mut params = intrinsic.params.iter();
    parameters
        .iter()
        .enumerate()
        .all(|(index, parameter)| {
            if intrinsic.immediate(index).is_some() {
                matches!(
                    parameter,
                    ir::Type::Numeric(ir::NumericType::Integer { .. })
                )
            } else {
                params
                    .next()
                    .is_some_and(|&expected| compatible(module, parameter, expected))
            }
        })
        .then_some(intrinsic)
}
