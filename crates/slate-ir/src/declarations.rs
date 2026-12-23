use super::{Annotations, BindingId, Type, Value};
use crate::ast::{NodeId, Span};
use crate::target_info::{Endian, StorageLayout};
use custom_debug::Debug as CustomDebug;

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct TypeId(pub u32);

#[derive(Debug, Clone)]
pub struct TypeDefinition {
    pub id: TypeId,
    pub name: Option<String>,
    pub kind: TypeDefinitionKind,
}

#[derive(Debug, Clone)]
pub enum TypeDefinitionKind {
    Alias(Type),
    Record {
        kind: RecordKind,
        fields: Option<Vec<Span<Field>>>,
        layout: Option<RecordLayout>,
    },
    Enum {
        underlying: Option<Type>,
        enumerators: Option<Vec<Span<Enumerator>>>,
        layout: Option<StorageLayout>,
    },
}

#[derive(Debug, Clone, Copy)]
pub enum RecordKind {
    Struct,
    Union,
}

#[derive(CustomDebug, Clone)]
pub struct RecordLayout {
    pub size: u64,
    pub align: u64,
    #[debug(skip_if = Option::is_none)]
    pub required_align: Option<u64>,
    pub offsets: Vec<u64>,
    #[debug(skip_if = all_none)]
    pub bit_offsets: Vec<Option<u64>>,
    #[debug(skip_if = Vec::is_empty)]
    pub bit_units: Vec<BitFieldUnit>,
    #[debug(skip_if = all_none)]
    pub field_units: Vec<Option<usize>>,
    #[debug(skip_if = none_set)]
    pub underaligned: Vec<bool>,
    #[debug(skip_if = Option::is_none)]
    pub reverse_order: Option<ReverseOrder>,
}

/// The byte order of a record that differs from the target's.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ReverseOrder {
    Members(Endian),
    /// Accesses to the other members swap explicitly.
    BitFields(Endian),
}

impl ReverseOrder {
    pub fn endian(self) -> Endian {
        match self {
            Self::Members(endian) | Self::BitFields(endian) => endian,
        }
    }
}

impl RecordLayout {
    pub fn needs_byte_members(
        &self,
        fields: &[Span<Field>],
        natural_align: impl Fn(&Type) -> Option<u64>,
    ) -> bool {
        self.underaligned.contains(&true)
            && fields
                .iter()
                .zip(&self.offsets)
                .filter(|(field, _)| field.bit_width.is_none())
                .any(|(field, offset)| {
                    natural_align(&field.ty)
                        .is_some_and(|align| !offset.is_multiple_of(align.min(self.align)))
                })
    }
}

fn none_set(values: &[bool]) -> bool {
    !values.contains(&true)
}

fn all_none<T>(values: &[Option<T>]) -> bool {
    values.iter().all(Option::is_none)
}

#[derive(Debug, Clone)]
pub struct BitFieldUnit {
    pub offset: u64,
    pub size: u64,
}

#[derive(CustomDebug, Clone)]
pub struct Field {
    pub name: Option<String>,
    pub ty: Type,
    pub is_const: bool,
    #[debug(skip_if = Access::is_plain)]
    pub access: Access,
    #[debug(skip_if = Option::is_none)]
    pub bit_width: Option<u32>,
}

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq, Hash)]
pub struct Access {
    pub volatile: bool,
    pub atomic: bool,
    pub align: Option<u64>,
}

impl Access {
    pub fn is_plain(&self) -> bool {
        *self == Self::default()
    }

    pub fn union(self, other: Self) -> Self {
        Self {
            volatile: self.volatile || other.volatile,
            atomic: self.atomic || other.atomic,
            align: match (self.align, other.align) {
                (Some(left), Some(right)) => Some(left.min(right)),
                (left, right) => left.or(right),
            },
        }
    }

    pub fn prefix(self) -> &'static str {
        match (self.volatile, self.atomic) {
            (false, false) => "",
            (true, false) => "volatile ",
            (false, true) => "atomic ",
            (true, true) => "volatile atomic ",
        }
    }
}

impl std::fmt::Display for Access {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        if self.volatile {
            f.write_str(", volatile")?;
        }
        if let Some(align) = self.align {
            write!(f, ", align={align}")?;
        }
        Ok(())
    }
}

#[derive(Debug, Clone)]
pub struct Enumerator {
    pub id: BindingId,
    pub name: String,
    pub value: Value,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum StorageDuration {
    Automatic,
    Static,
    Thread,
}

#[derive(Debug, Clone)]
pub struct Variable {
    pub id: BindingId,
    pub name: String,
    pub ty: Type,
    pub storage: StorageDuration,
    pub restrict: bool,
    pub is_const: bool,
    pub access: Access,
    pub constexpr: bool,
    pub alignment: Option<u64>,
    pub cleanup: Option<BindingId>,
    pub register: Option<super::AsmRegister>,
    pub initializer: Option<Value>,
    pub auto_init: Option<AutoInit>,
    pub byref: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AutoInit {
    Zero,
    Pattern(PatternFill),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum PatternFill {
    Typed { integer: u8, floating: u8 },
    ValueBits(u8),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AggregateTarget {
    Field(usize),
    Index(u64),
    Range { start: u64, end: u64 },
}

#[derive(Debug, Clone)]
pub struct AggregateMember {
    pub target: AggregateTarget,
    pub value: super::Value,
}

impl std::fmt::Display for AggregateTarget {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            Self::Field(index) => write!(f, "field{index}"),
            Self::Index(index) => write!(f, "index{index}"),
            Self::Range { start, end } => write!(f, "index{start}..={end}"),
        }
    }
}

#[derive(Debug, Clone)]
pub struct Global {
    pub variable: Variable,
    pub linkage: super::Linkage,
    pub symbol: super::SymbolAttributes,
    pub definition: bool,
    pub common: bool,
}

#[derive(Debug, Clone)]
pub struct Parameter {
    pub id: BindingId,
    pub name: Option<String>,
    pub ty: Type,
    pub restrict: bool,
    pub is_const: bool,
    pub access: Access,
    pub array: Option<ArrayParameter>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct ArrayParameter {
    pub extent: ArrayExtent,
    pub guaranteed: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ArrayExtent {
    Unspecified,
    Fixed(u64),
    Variable(super::VariableExtent),
}

impl std::fmt::Display for ArrayParameter {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.write_str("[array")?;
        if self.guaranteed {
            f.write_str("=static")?;
        } else if !matches!(self.extent, ArrayExtent::Unspecified) {
            f.write_str("=")?;
        }
        match self.extent {
            ArrayExtent::Unspecified => Ok(()),
            ArrayExtent::Fixed(length) => {
                write!(f, "{}{length}", if self.guaranteed { " " } else { "" })
            }
            ArrayExtent::Variable(super::VariableExtent::Captured(binding)) => {
                write!(
                    f,
                    "{}%{}",
                    if self.guaranteed { " " } else { "" },
                    binding.0
                )
            }
            ArrayExtent::Variable(super::VariableExtent::Unspecified) => {
                write!(f, "{}*", if self.guaranteed { " " } else { "" })
            }
        }?;
        f.write_str("]")
    }
}

#[derive(Debug, Clone)]
pub enum Parameters {
    Prototype {
        fixed: Vec<Span<Parameter>>,
        variadic: bool,
    },
    Unprototyped,
}

#[derive(CustomDebug, Clone)]
pub struct Place {
    #[debug(skip)]
    pub id: NodeId,
    pub ty: Type,
    pub kind: PlaceKind,
    pub access: Access,
}

#[derive(Debug, Clone)]
pub enum PlaceKind {
    Binding(BindingId),
    Deref(Box<Value>),
    CompoundLiteral {
        object: BindingId,
        storage: StorageDuration,
        alignment: Option<u64>,
        initializer: Box<Value>,
    },
    Temporary {
        object: BindingId,
        initializer: Box<Value>,
    },
    ComplexPart {
        base: Box<Place>,
        imaginary: bool,
    },
    Field {
        base: Box<Place>,
        index: usize,
        bits: Option<BitFieldAccess>,
    },
    Index {
        base: Box<Value>,
        index: Box<Value>,
    },
    Lane {
        base: Box<Place>,
        index: Box<Value>,
    },
    Swizzle {
        base: Box<Place>,
        lanes: Vec<u32>,
    },
}

#[derive(Debug, Clone)]
pub struct BitFieldAccess {
    pub unit: usize,
    pub unit_offset: u64,
    pub unit_size: u64,
    pub bit_offset: u64,
    pub width: u32,
}

impl Place {
    pub fn new(ty: Type, kind: PlaceKind, access: Access) -> Self {
        Self {
            id: NodeId::next(),
            ty,
            kind,
            access,
        }
    }

    pub fn implicit_ordering(&self) -> Option<super::Atomicity> {
        self.access
            .atomic
            .then(|| super::MemoryOrder::SeqCst.into())
    }

    pub(super) fn display_mode<'a>(
        &'a self,
        compact: bool,
        table: Annotations<'a>,
    ) -> impl std::fmt::Display + 'a {
        struct DisplayPlace<'a>(&'a Place, bool, Annotations<'a>);

        impl std::fmt::Display for DisplayPlace<'_> {
            fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
                self.0.format(f, self.1, self.2)
            }
        }

        DisplayPlace(self, compact, table)
    }

    fn format(
        &self,
        f: &mut std::fmt::Formatter<'_>,
        compact: bool,
        table: Annotations<'_>,
    ) -> std::fmt::Result {
        self.format_kind(f, compact, table)?;
        super::module_print::metadata(f, table, self.id)
    }

    fn format_kind(
        &self,
        f: &mut std::fmt::Formatter<'_>,
        compact: bool,
        table: Annotations<'_>,
    ) -> std::fmt::Result {
        let nested = |value| {
            Value::display_metadata(value, false, table.within_place()).with_compact(compact)
        };
        match &self.kind {
            PlaceKind::Binding(id) => write!(f, "%{}", id.0),
            PlaceKind::Deref(value) => write!(f, "deref({})", nested(value)),
            PlaceKind::CompoundLiteral {
                object,
                storage,
                alignment,
                initializer,
            } => {
                write!(
                    f,
                    "compound_literal %{} [storage={}]",
                    object.0,
                    match storage {
                        StorageDuration::Automatic => "automatic",
                        StorageDuration::Static => "static",
                        StorageDuration::Thread => "thread",
                    },
                )?;
                if let Some(alignment) = alignment {
                    write!(f, " [align={alignment}]")?;
                }
                write!(f, " = {}", nested(initializer))
            }
            PlaceKind::Temporary {
                object,
                initializer,
            } => write!(f, "temporary %{} = {}", object.0, nested(initializer)),
            PlaceKind::ComplexPart { base, imaginary } => {
                f.write_str(if *imaginary { "imag(" } else { "real(" })?;
                base.format(f, compact, table)?;
                f.write_str(")")
            }
            PlaceKind::Index { base, index } => {
                write!(f, "index({}, {})", nested(base), nested(index))
            }
            PlaceKind::Lane { base, index } => {
                f.write_str("lane(")?;
                base.format(f, compact, table)?;
                write!(f, ", {})", nested(index))
            }
            PlaceKind::Swizzle { base, lanes } => {
                let lanes: Vec<String> = lanes.iter().map(u32::to_string).collect();
                write!(f, "swizzle<lanes=[{}]>(", lanes.join(", "))?;
                base.format(f, compact, table)?;
                f.write_str(")")
            }
            PlaceKind::Field { base, index, bits } => {
                match bits {
                    Some(bits) => write!(
                        f,
                        "bitfield{index}<unit={}, bytes={}..{}, bits={}..{}>(",
                        bits.unit,
                        bits.unit_offset,
                        bits.unit_offset + bits.unit_size,
                        bits.bit_offset,
                        bits.bit_offset + u64::from(bits.width)
                    )?,
                    None => write!(f, "field{index}(")?,
                }
                base.format(f, compact, table)?;
                f.write_str(")")
            }
        }
    }
}

impl std::fmt::Display for Place {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        self.format(f, false, Annotations::default())
    }
}
