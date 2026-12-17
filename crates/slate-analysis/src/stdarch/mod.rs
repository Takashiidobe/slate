pub(crate) mod representation;
mod table;

use foldhash::{HashMap, HashMapExt};
use slate_parser::ast::Span;
use slate_parser::ir;
use slate_parser::target_info::TargetFamily;
use std::sync::LazyLock;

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
    StdarchAarch32Crc32,
    StdarchAarch64Rand,
    StdarchArmDsp,
    StdarchArmHints,
    StdarchArmSat,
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

const F32X2: StdarchType = StdarchType::Vector {
    name: "float32x2_t",
    element: Lane::F32,
    lanes: 2,
    count: 1,
};
const F32X4: StdarchType = StdarchType::Vector {
    name: "float32x4_t",
    element: Lane::F32,
    lanes: 4,
    count: 1,
};
const I16X4: StdarchType = StdarchType::Vector {
    name: "int16x4_t",
    element: Lane::I16,
    lanes: 4,
    count: 1,
};
const I16X8: StdarchType = StdarchType::Vector {
    name: "int16x8_t",
    element: Lane::I16,
    lanes: 8,
    count: 1,
};
const I32X2: StdarchType = StdarchType::Vector {
    name: "int32x2_t",
    element: Lane::I32,
    lanes: 2,
    count: 1,
};
const I32X4: StdarchType = StdarchType::Vector {
    name: "int32x4_t",
    element: Lane::I32,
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

const fn support_imm(
    name: &'static str,
    params: &'static [StdarchType],
    ret: StdarchType,
    immediates: &'static [Immediate],
) -> StdarchFn {
    StdarchFn {
        name,
        symbol: name,
        params,
        ret,
        immediates,
        gate: None,
    }
}

const IMM2_I32: &[Immediate] = &[Immediate {
    position: 2,
    lane: Lane::I32,
}];
const IMM3_I32: &[Immediate] = &[Immediate {
    position: 3,
    lane: Lane::I32,
}];

static ARM_SUPPORT: &[StdarchFn] = &[
    support("vbfdot_f32", &[F32X2, BF16X4, BF16X4], F32X2),
    support_imm("vbfdot_lane_f32", &[F32X2, BF16X4, BF16X4], F32X2, IMM3_I32),
    support_imm(
        "vbfdot_laneq_f32",
        &[F32X2, BF16X4, BF16X8],
        F32X2,
        IMM3_I32,
    ),
    support("vbfdotq_f32", &[F32X4, BF16X8, BF16X8], F32X4),
    support_imm(
        "vbfdotq_lane_f32",
        &[F32X4, BF16X8, BF16X4],
        F32X4,
        IMM3_I32,
    ),
    support_imm(
        "vbfdotq_laneq_f32",
        &[F32X4, BF16X8, BF16X8],
        F32X4,
        IMM3_I32,
    ),
    support("vbfmlalbq_f32", &[F32X4, BF16X8, BF16X8], F32X4),
    support_imm(
        "vbfmlalbq_lane_f32",
        &[F32X4, BF16X8, BF16X4],
        F32X4,
        IMM3_I32,
    ),
    support_imm(
        "vbfmlalbq_laneq_f32",
        &[F32X4, BF16X8, BF16X8],
        F32X4,
        IMM3_I32,
    ),
    support("vbfmlaltq_f32", &[F32X4, BF16X8, BF16X8], F32X4),
    support_imm(
        "vbfmlaltq_lane_f32",
        &[F32X4, BF16X8, BF16X4],
        F32X4,
        IMM3_I32,
    ),
    support_imm(
        "vbfmlaltq_laneq_f32",
        &[F32X4, BF16X8, BF16X8],
        F32X4,
        IMM3_I32,
    ),
    support("vbfmmlaq_f32", &[F32X4, BF16X8, BF16X8], F32X4),
    support("vcvt_bf16_f32", &[F32X4], BF16X4),
    support("vcvt_f32_bf16", &[BF16X4], F32X4),
    support(
        "vcvtah_f32_bf16",
        &[StdarchType::Scalar(Lane::BF16)],
        StdarchType::Scalar(Lane::F32),
    ),
    support(
        "vcvth_bf16_f32",
        &[StdarchType::Scalar(Lane::F32)],
        StdarchType::Scalar(Lane::BF16),
    ),
    support("vcvtq_high_bf16_f32", &[BF16X8, F32X4], BF16X8),
    support("vcvtq_high_f32_bf16", &[BF16X8], F32X4),
    support("vcvtq_low_bf16_f32", &[F32X4], BF16X8),
    support("vcvtq_low_f32_bf16", &[BF16X8], F32X4),
    support_imm("vqdmulh_lane_s16", &[I16X4, I16X4], I16X4, IMM2_I32),
    support_imm("vqdmulh_lane_s32", &[I32X2, I32X2], I32X2, IMM2_I32),
    support_imm("vqdmulhq_lane_s16", &[I16X8, I16X4], I16X8, IMM2_I32),
    support_imm("vqdmulhq_lane_s32", &[I32X4, I32X2], I32X4, IMM2_I32),
    support("vrnd_f32", &[F32X2], F32X2),
    support("vrnda_f32", &[F32X2], F32X2),
    support("vrndaq_f32", &[F32X4], F32X4),
    support("vrndm_f32", &[F32X2], F32X2),
    support("vrndmq_f32", &[F32X4], F32X4),
    support("vrndp_f32", &[F32X2], F32X2),
    support("vrndpq_f32", &[F32X4], F32X4),
    support("vrndq_f32", &[F32X4], F32X4),
    support("vrndx_f32", &[F32X2], F32X2),
    support("vrndxq_f32", &[F32X4], F32X4),
];

pub fn in_slate_support(intrinsic: &StdarchFn) -> bool {
    AARCH64_SUPPORT
        .iter()
        .chain(ARM_SUPPORT)
        .any(|entry| std::ptr::eq(entry, intrinsic))
}
static X86_64: [&[StdarchFn]; 2] = [table::X86_STDARCH, table::X86_64_STDARCH];
static X86: [&[StdarchFn]; 1] = [table::X86_STDARCH];
static ARM32: [&[StdarchFn]; 3] = [table::ARM_STDARCH, table::ARM_ALIASES, ARM_SUPPORT];

pub fn tables(family: TargetFamily) -> &'static [&'static [StdarchFn]] {
    match family {
        TargetFamily::AArch64 => &AARCH64,
        TargetFamily::Arm32 => &ARM32,
        TargetFamily::X86_64 => &X86_64,
        TargetFamily::X86 => &X86,
    }
}

fn arm_vectors() -> &'static HashMap<&'static str, StdarchType> {
    static VECTORS: LazyLock<HashMap<&'static str, StdarchType>> = LazyLock::new(|| {
        fn collect(ty: StdarchType, out: &mut HashMap<&'static str, StdarchType>) {
            match ty {
                StdarchType::Vector { name, .. } => {
                    out.entry(name).or_insert(ty);
                }
                StdarchType::Pointer { pointee, .. } | StdarchType::Reference { pointee, .. } => {
                    collect(*pointee, out);
                }
                StdarchType::Void | StdarchType::Scalar(_) => {}
            }
        }
        let mut out = HashMap::new();
        for intrinsic in AARCH64.iter().chain(&ARM32).flat_map(|table| table.iter()) {
            for &ty in intrinsic.params.iter().chain([&intrinsic.ret]) {
                collect(ty, &mut out);
            }
        }
        out
    });
    &VECTORS
}

pub fn tuple_element(tuple: StdarchType) -> Option<StdarchType> {
    let StdarchType::Vector {
        name,
        element,
        lanes,
        count: count @ 2..,
    } = tuple
    else {
        return None;
    };
    let prefix = name.strip_suffix(&format!("x{count}_t"))?;
    let found = *arm_vectors().get(format!("{prefix}_t").as_str())?;
    matches!(found, StdarchType::Vector { element: e, lanes: l, count: 1, .. } if e == element && l == lanes)
        .then_some(found)
}

pub fn tuple_of(element: StdarchType, count: u32) -> Option<StdarchType> {
    let StdarchType::Vector { name, count: 1, .. } = element else {
        return None;
    };
    let found = *arm_vectors().get(format!("{}x{count}_t", name.strip_suffix("_t")?).as_str())?;
    (tuple_element(found) == Some(element)).then_some(found)
}

pub fn tuple_element_place(
    place: &ir::Place,
    opaque: impl Fn(&ir::Value) -> bool,
) -> Option<(ir::BindingId, u32, u32)> {
    let ir::PlaceKind::Deref(offset) = &place.kind else {
        return None;
    };
    let ir::ValueKind::PointerOffset {
        pointer: decay,
        amount,
        subtract: false,
        ..
    } = &offset.node.value
    else {
        return None;
    };
    let ir::ValueKind::ArrayDecay {
        place: array,
        length: Some(length),
    } = &decay.node.value
    else {
        return None;
    };
    if [offset, decay, amount]
        .into_iter()
        .any(|value| opaque(value))
    {
        return None;
    }
    let ir::PlaceKind::Field {
        base,
        index: 0,
        bits: None,
    } = &array.kind
    else {
        return None;
    };
    let ir::PlaceKind::Binding(binding) = base.kind else {
        return None;
    };
    let index = constant_index(amount)?;
    let length = u32::try_from(*length).ok()?;
    (index < length).then_some((binding, index, length))
}

pub fn tuple_aggregate(value: &ir::Value) -> Option<Vec<&ir::Value>> {
    let ir::ValueKind::Aggregate { members, .. } = &value.node.value else {
        return None;
    };
    let [
        ir::AggregateMember {
            target: ir::AggregateTarget::Field(0),
            value: array,
        },
    ] = members.as_slice()
    else {
        return None;
    };
    let ir::ValueKind::Aggregate { members, .. } = &array.node.value else {
        return None;
    };
    let ir::Type::Array {
        length: Some(length),
        ..
    } = &array.ty
    else {
        return None;
    };
    let elements: Vec<&ir::Value> = members
        .iter()
        .enumerate()
        .map(|(position, member)| match member.target {
            ir::AggregateTarget::Index(index) if index == position as u64 => Some(&member.value),
            _ => None,
        })
        .collect::<Option<_>>()?;
    (elements.len() as u64 == *length).then_some(elements)
}

fn constant_index(value: &ir::Value) -> Option<u32> {
    match &value.node.value {
        ir::ValueKind::Constant(ir::Number::Integer(magnitude)) => u32::try_from(magnitude).ok(),
        ir::ValueKind::Convert {
            kind:
                ir::ConversionKind::Widen
                | ir::ConversionKind::Truncate
                | ir::ConversionKind::Reinterpret,
            operand,
            ..
        } => constant_index(operand),
        _ => None,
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
        (
            ir::Type::Numeric(numeric),
            StdarchType::Vector {
                element,
                lanes: 1,
                count: 1,
                ..
            },
        ) if element.bits() == 64 => lane_matches(element, numeric),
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
