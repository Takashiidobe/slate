pub mod arith;
pub mod compat;
pub mod convert;
mod layout;
mod mangle;
mod render;

use foldhash::{HashMap, HashSet};

pub use layout::rank_width;

use crate::{BindingId, CallConv, PointerSpace, TypeId};

pub use mangle::itanium_function_symbol;

#[derive(Debug, Clone, thiserror::Error)]
pub enum CTypeError {
    #[error("{0}")]
    Rejected(&'static str),
    #[error("internal error: {0}")]
    Internal(&'static str),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ConversionWarning {
    IntConversion,
    IncompatiblePointerTypes,
    IncompatiblePointerTypesDiscardsQualifiers,
    PointerSign,
}
pub use render::CTypeMetadata;

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct CTypeId(u32);

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq, Hash)]
pub struct Qualifiers {
    pub is_const: bool,
    pub is_volatile: bool,
    pub is_restrict: bool,
    pub is_atomic: bool,
    pub is_unaligned: bool,
}

impl Qualifiers {
    pub const NONE: Self = Self {
        is_const: false,
        is_volatile: false,
        is_restrict: false,
        is_atomic: false,
        is_unaligned: false,
    };

    pub const CONST: Self = Self {
        is_const: true,
        ..Self::NONE
    };

    pub const VOLATILE: Self = Self {
        is_volatile: true,
        ..Self::NONE
    };

    pub const RESTRICT: Self = Self {
        is_restrict: true,
        ..Self::NONE
    };

    pub const ATOMIC: Self = Self {
        is_atomic: true,
        ..Self::NONE
    };

    pub const fn union(self, other: Self) -> Self {
        Self {
            is_const: self.is_const || other.is_const,
            is_volatile: self.is_volatile || other.is_volatile,
            is_restrict: self.is_restrict || other.is_restrict,
            is_atomic: self.is_atomic || other.is_atomic,
            is_unaligned: self.is_unaligned || other.is_unaligned,
        }
    }

    pub fn without(self, other: Self) -> Self {
        Self {
            is_const: self.is_const && !other.is_const,
            is_volatile: self.is_volatile && !other.is_volatile,
            is_restrict: self.is_restrict && !other.is_restrict,
            is_atomic: self.is_atomic && !other.is_atomic,
            is_unaligned: self.is_unaligned && !other.is_unaligned,
        }
    }

    pub fn includes(self, other: Self) -> bool {
        other.without(self).is_empty()
    }

    pub fn is_empty(self) -> bool {
        self == Self::NONE
    }
}

impl From<crate::ast::Qualifiers> for Qualifiers {
    fn from(qualifiers: crate::ast::Qualifiers) -> Self {
        Self {
            is_const: qualifiers.is_const,
            is_volatile: qualifiers.is_volatile,
            is_restrict: qualifiers.is_restrict,
            is_atomic: qualifiers.is_atomic,
            is_unaligned: qualifiers.is_unaligned,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct QualType {
    pub ty: CTypeId,
    pub quals: Qualifiers,
}

impl QualType {
    pub fn new(ty: CTypeId) -> Self {
        Self {
            ty,
            quals: Qualifiers::NONE,
        }
    }

    pub fn with(self, quals: Qualifiers) -> Self {
        Self {
            ty: self.ty,
            quals: self.quals.union(quals),
        }
    }

    pub fn local_unqualified(self) -> Self {
        Self::new(self.ty)
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum IntRank {
    Short,
    Int,
    Long,
    LongLong,
    Int128,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum FloatKind {
    BFloat16,
    Float16,
    Fp16,
    Float,
    Double,
    LongDouble,
    Float32,
    Float64,
    Float32x,
    Float64x,
    Float128,
    Decimal32,
    Decimal64,
    Decimal64x,
    Decimal128,
}

impl FloatKind {
    pub fn is_decimal(self) -> bool {
        matches!(
            self,
            Self::Decimal32 | Self::Decimal64 | Self::Decimal64x | Self::Decimal128
        )
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum FixedKind {
    Fract,
    Accum,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum FixedRank {
    Short,
    Default,
    Long,
    LongLong,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct FixedType {
    pub kind: FixedKind,
    pub rank: FixedRank,
    pub signed: bool,
    pub saturating: bool,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum Extent {
    Incomplete,
    Fixed(u64),
    Variable(Option<BindingId>),
}

#[derive(Debug, Clone, PartialEq, Eq, Hash)]
#[slate::sensitive]
pub enum CTypeKind {
    Void,
    Bool,
    Char,
    SChar,
    UChar,
    Int {
        rank: IntRank,
        #[slate::sensitive]
        signed: bool,
    },
    BitInt {
        width: u32,
        #[slate::sensitive]
        signed: bool,
    },
    Float(FloatKind),
    FixedPoint(FixedType),
    Complex(CTypeId),
    Imaginary(FloatKind),
    Vector {
        element: QualType,
        lanes: u32,
        bytes: u64,
        #[slate::sensitive]
        scalable: Option<&'static str>,
    },
    VaList,
    NullPtr,
    Sizeless(&'static str),
    Record {
        id: TypeId,
        union: bool,
    },
    Enum(TypeId),
    Pointer(QualType, #[slate::sensitive] PointerSpace),
    BlockPointer(QualType),
    Array {
        element: QualType,
        extent: Extent,
    },
    Function {
        ret: QualType,
        params: Vec<QualType>,
        #[slate::sensitive]
        variadic: bool,
        prototyped: bool,
        #[slate::sensitive]
        convention: CallConv,
    },
    Typedef {
        name: String,
        underlying: QualType,
        alignment: Option<u64>,
    },
    TypeOf {
        spelling: String,
        underlying: QualType,
    },
    Macro {
        name: String,
        underlying: QualType,
    },
    AtomicSpecifier(QualType),
}

impl CTypeKind {
    pub fn sugared(&self) -> Option<QualType> {
        match self {
            Self::Typedef { underlying, .. }
            | Self::TypeOf { underlying, .. }
            | Self::Macro { underlying, .. } => Some(*underlying),
            Self::AtomicSpecifier(inner) => Some(inner.with(Qualifiers::ATOMIC)),
            Self::Void
            | Self::Bool
            | Self::Char
            | Self::SChar
            | Self::UChar
            | Self::Int { .. }
            | Self::BitInt { .. }
            | Self::Float(_)
            | Self::FixedPoint(_)
            | Self::Complex(_)
            | Self::Imaginary(_)
            | Self::Vector { .. }
            | Self::VaList
            | Self::NullPtr
            | Self::Sizeless(_)
            | Self::Record { .. }
            | Self::Enum(_)
            | Self::Pointer(..)
            | Self::BlockPointer(_)
            | Self::Array { .. }
            | Self::Function { .. } => None,
        }
    }

    pub fn integer(&self) -> Option<IntegerKind> {
        match *self {
            Self::Bool => Some(IntegerKind::Bool),
            Self::Char => Some(IntegerKind::Char),
            Self::SChar => Some(IntegerKind::SChar),
            Self::UChar => Some(IntegerKind::UChar),
            Self::Int { rank, signed } => Some(IntegerKind::Int { rank, signed }),
            Self::BitInt { width, signed } => Some(IntegerKind::BitInt { width, signed }),
            Self::Void
            | Self::Float(_)
            | Self::FixedPoint(_)
            | Self::Complex(_)
            | Self::Imaginary(_)
            | Self::Vector { .. }
            | Self::VaList
            | Self::NullPtr
            | Self::Sizeless(_)
            | Self::Record { .. }
            | Self::Enum(_)
            | Self::Pointer(..)
            | Self::BlockPointer(_)
            | Self::Array { .. }
            | Self::Function { .. }
            | Self::Typedef { .. }
            | Self::TypeOf { .. }
            | Self::Macro { .. }
            | Self::AtomicSpecifier(_) => None,
        }
    }

    pub fn complex_domain(&self) -> Option<ComplexDomain> {
        match self {
            Self::Complex(_) => Some(ComplexDomain::Complex),
            Self::Imaginary(_) => Some(ComplexDomain::Imaginary),
            Self::Void
            | Self::Bool
            | Self::Char
            | Self::SChar
            | Self::UChar
            | Self::Int { .. }
            | Self::BitInt { .. }
            | Self::Float(_)
            | Self::FixedPoint(_)
            | Self::Vector { .. }
            | Self::VaList
            | Self::NullPtr
            | Self::Sizeless(_)
            | Self::Record { .. }
            | Self::Enum(_)
            | Self::Pointer(..)
            | Self::BlockPointer(_)
            | Self::Array { .. }
            | Self::Function { .. }
            | Self::Typedef { .. }
            | Self::TypeOf { .. }
            | Self::Macro { .. }
            | Self::AtomicSpecifier(_) => None,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[slate::sensitive]
pub enum IntegerKind {
    Bool,
    Char,
    SChar,
    UChar,
    Int { rank: IntRank, signed: bool },
    BitInt { width: u32, signed: bool },
}

impl IntegerKind {
    pub fn is_explicitly_unsigned(self) -> bool {
        match self {
            Self::UChar | Self::Int { signed: false, .. } | Self::BitInt { signed: false, .. } => {
                true
            }
            Self::Bool | Self::Char | Self::SChar | Self::Int { .. } | Self::BitInt { .. } => false,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[slate::sensitive]
pub enum ComplexDomain {
    Complex,
    Imaginary,
}

#[derive(Debug, Clone)]
struct Entry {
    kind: CTypeKind,
    canonical: QualType,
}

#[derive(Debug, Clone, Default)]
pub struct CTypes {
    entries: Vec<Entry>,
    ids: HashMap<CTypeKind, CTypeId>,
    enum_underlying: HashMap<TypeId, QualType>,
    transparent_members: HashMap<TypeId, Vec<QualType>>,
    tag_classes: HashMap<TypeId, TypeId>,
    // cl.exe keeps __sptr/__uptr out of type identity; clang makes them distinct address spaces
    pub ptr32_extension_is_qualifier: bool,
}

impl CTypes {
    pub fn same_pointer_space(&self, a: PointerSpace, b: PointerSpace) -> bool {
        a == b
            || (self.ptr32_extension_is_qualifier
                && [a, b].iter().all(|space| {
                    matches!(space, PointerSpace::Ptr32Sptr | PointerSpace::Ptr32Uptr)
                }))
    }

    pub fn tag_classes(&self) -> HashMap<TypeId, TypeId> {
        self.tag_classes.clone()
    }

    pub fn restore_tag_classes(&mut self, saved: HashMap<TypeId, TypeId>) {
        self.tag_classes = saved;
    }

    pub fn merge_tag_classes(&mut self, id: TypeId, others: &[TypeId]) {
        let class = self.tag_class(id);
        let merged: HashSet<TypeId> = others.iter().map(|other| self.tag_class(*other)).collect();
        for value in self.tag_classes.values_mut() {
            if merged.contains(value) {
                *value = class;
            }
        }
        for representative in merged {
            if representative != class {
                self.tag_classes.insert(representative, class);
            }
        }
    }

    pub fn tag_class(&self, id: TypeId) -> TypeId {
        self.tag_classes.get(&id).copied().unwrap_or(id)
    }

    pub fn set_enum_underlying(&mut self, id: TypeId, underlying: QualType) {
        self.enum_underlying.insert(id, underlying);
    }

    pub fn set_transparent_members(&mut self, id: TypeId, members: Vec<QualType>) {
        self.transparent_members.insert(id, members);
    }

    pub fn enum_underlying(&self, q: QualType) -> Option<QualType> {
        match self.canonical_kind(q) {
            CTypeKind::Enum(id) => self.enum_underlying.get(id).copied(),
            _ => None,
        }
    }

    pub fn kind(&self, id: CTypeId) -> &CTypeKind {
        &self.entries[id.0 as usize].kind
    }

    pub fn intern(&mut self, kind: CTypeKind) -> CTypeId {
        if let Some(id) = self.ids.get(&kind) {
            return *id;
        }
        let canonical = self.canonical_form(&kind);
        let id = CTypeId(self.entries.len() as u32);
        self.entries.push(Entry {
            kind: kind.clone(),
            canonical: canonical.unwrap_or(QualType::new(id)),
        });
        self.ids.insert(kind, id);
        id
    }

    pub fn qual(&mut self, kind: CTypeKind) -> QualType {
        QualType::new(self.intern(kind))
    }

    fn canonical_form(&mut self, kind: &CTypeKind) -> Option<QualType> {
        match kind {
            CTypeKind::Typedef { underlying, .. }
            | CTypeKind::TypeOf { underlying, .. }
            | CTypeKind::Macro { underlying, .. } => Some(self.canonical(*underlying)),
            CTypeKind::AtomicSpecifier(inner) => {
                Some(self.canonical(*inner).with(Qualifiers::ATOMIC))
            }
            CTypeKind::Pointer(pointee, space) => {
                let (canonical, space) = (self.canonical(*pointee), *space);
                (canonical != *pointee).then(|| self.qual(CTypeKind::Pointer(canonical, space)))
            }
            CTypeKind::BlockPointer(pointee) => {
                let canonical = self.canonical(*pointee);
                (canonical != *pointee).then(|| self.qual(CTypeKind::BlockPointer(canonical)))
            }
            CTypeKind::Array { element, extent } => {
                let canonical = self.canonical(*element);
                let element_type = canonical.local_unqualified();
                if element_type == *element {
                    return None;
                }
                let array = self.intern(CTypeKind::Array {
                    element: element_type,
                    extent: *extent,
                });
                Some(QualType {
                    ty: array,
                    quals: canonical.quals,
                })
            }
            CTypeKind::Vector {
                element,
                lanes,
                bytes,
                scalable,
            } => {
                let canonical = self.canonical(*element).local_unqualified();
                (canonical != *element).then(|| {
                    self.qual(CTypeKind::Vector {
                        element: canonical,
                        lanes: *lanes,
                        bytes: *bytes,
                        scalable: *scalable,
                    })
                })
            }
            CTypeKind::Function {
                ret,
                params,
                variadic,
                prototyped,
                convention,
            } => {
                let canonical_ret = self.canonical(*ret);
                let canonical_params = params
                    .iter()
                    .map(|param| {
                        let adjusted = self.adjust_parameter(*param);
                        self.canonical(adjusted).local_unqualified()
                    })
                    .collect::<Vec<_>>();
                (canonical_ret != *ret || canonical_params != *params).then(|| {
                    self.qual(CTypeKind::Function {
                        ret: canonical_ret,
                        params: canonical_params,
                        variadic: *variadic,
                        prototyped: *prototyped,
                        convention: *convention,
                    })
                })
            }
            CTypeKind::Void
            | CTypeKind::Bool
            | CTypeKind::Char
            | CTypeKind::SChar
            | CTypeKind::UChar
            | CTypeKind::Int { .. }
            | CTypeKind::BitInt { .. }
            | CTypeKind::Float(_)
            | CTypeKind::FixedPoint(_)
            | CTypeKind::Complex(_)
            | CTypeKind::Imaginary(_)
            | CTypeKind::VaList
            | CTypeKind::NullPtr
            | CTypeKind::Sizeless(_)
            | CTypeKind::Record { .. }
            | CTypeKind::Enum(_) => None,
        }
    }

    pub fn canonical(&self, q: QualType) -> QualType {
        self.entries[q.ty.0 as usize].canonical.with(q.quals)
    }

    pub fn canonical_kind(&self, q: QualType) -> &CTypeKind {
        self.kind(self.canonical(q).ty)
    }

    pub fn quals(&self, q: QualType) -> Qualifiers {
        self.canonical(q).quals
    }

    pub fn same(&self, a: QualType, b: QualType) -> bool {
        self.canonical(a) == self.canonical(b)
    }

    pub fn desugar(&self, mut q: QualType) -> QualType {
        while let Some(underlying) = self.kind(q.ty).sugared() {
            q = underlying.with(q.quals);
        }
        q
    }

    pub fn without_macro(&self, mut q: QualType) -> QualType {
        while let CTypeKind::Macro { underlying, .. } = *self.kind(q.ty) {
            q = underlying.with(q.quals);
        }
        q
    }

    pub fn unqualified(&mut self, q: QualType) -> QualType {
        let bare = q.local_unqualified();
        if self.quals(bare).is_empty() {
            return bare;
        }
        if let Some(underlying) = self.kind(q.ty).sugared() {
            return self.unqualified(underlying);
        }
        if let CTypeKind::Array { element, extent } = *self.kind(q.ty) {
            let element = self.unqualified(element);
            return self.qual(CTypeKind::Array { element, extent });
        }
        bare
    }

    // outermost aligned typedef wins, even below natural; clang drops it under _Atomic
    pub fn typedef_alignment(&self, q: QualType) -> Option<u64> {
        if q.quals.is_atomic {
            return None;
        }
        match self.kind(q.ty) {
            CTypeKind::Typedef {
                alignment: Some(alignment),
                ..
            } => Some(*alignment),
            CTypeKind::Typedef { underlying, .. }
            | CTypeKind::TypeOf { underlying, .. }
            | CTypeKind::Macro { underlying, .. }
            | CTypeKind::Array {
                element: underlying,
                ..
            } => self.typedef_alignment(*underlying),
            #[expect(
                slate::sensitive_wildcard,
                reason = "an alignment comes only from a typedef reached through typedef, typeof, or array element chains"
            )]
            _ => None,
        }
    }

    pub fn pointer(&mut self, pointee: QualType) -> QualType {
        self.qual(CTypeKind::Pointer(pointee, PointerSpace::Default))
    }

    pub fn block_pointer(&mut self, pointee: QualType) -> QualType {
        self.qual(CTypeKind::BlockPointer(pointee))
    }

    pub fn block_pointee(&self, q: QualType) -> Option<QualType> {
        match self.kind(self.desugar(q).ty) {
            CTypeKind::BlockPointer(pointee) => Some(*pointee),
            _ => None,
        }
    }

    pub fn pointer_in(&mut self, q: QualType, space: PointerSpace) -> Option<QualType> {
        let pointee = self.pointee(q)?;
        Some(
            self.qual(CTypeKind::Pointer(pointee, space))
                .with(self.quals(q)),
        )
    }

    pub fn pointee(&self, q: QualType) -> Option<QualType> {
        match self.kind(self.desugar(q).ty) {
            CTypeKind::Pointer(pointee, _) => Some(*pointee),
            _ => None,
        }
    }

    pub fn pointer_space(&self, q: QualType) -> PointerSpace {
        match self.kind(self.desugar(q).ty) {
            CTypeKind::Pointer(_, space) => *space,
            _ => PointerSpace::Default,
        }
    }

    pub fn element(&self, q: QualType) -> Option<(QualType, Extent)> {
        let q = self.desugar(q);
        match self.kind(q.ty) {
            CTypeKind::Array { element, extent } => Some((element.with(q.quals), *extent)),
            _ => None,
        }
    }

    pub fn implicit_function(&mut self, convention: CallConv) -> QualType {
        let ret = self.int();
        self.qual(CTypeKind::Function {
            ret,
            params: Vec::new(),
            variadic: false,
            prototyped: false,
            convention,
        })
    }

    pub fn function_parts(&self, q: QualType) -> Option<(QualType, &[QualType], bool, bool)> {
        match self.kind(self.desugar(q).ty) {
            CTypeKind::Function {
                ret,
                params,
                variadic,
                prototyped,
                convention: _,
                ..
            } => Some((*ret, params, *variadic, *prototyped)),
            _ => None,
        }
    }

    pub fn function_convention(&self, q: QualType) -> CallConv {
        match self.kind(self.desugar(q).ty) {
            CTypeKind::Function {
                convention,
                variadic: _,
                ..
            } => *convention,
            _ => CallConv::C,
        }
    }

    pub fn with_convention(&mut self, q: QualType, convention: CallConv) -> Option<QualType> {
        let q = self.desugar(q);
        let rebuilt = match self.kind(q.ty).clone() {
            CTypeKind::Function {
                variadic: true,
                convention: _,
                ..
            } if !convention.admits_variadic() => {
                return Some(q);
            }
            CTypeKind::Function {
                ret,
                params,
                variadic,
                prototyped,
                convention: previous,
                ..
            } => CTypeKind::Function {
                ret,
                params,
                variadic,
                prototyped,
                convention: match (previous, convention) {
                    (CallConv::X86Regparm { count, .. }, CallConv::C | CallConv::X86Stdcall) => {
                        CallConv::X86Regparm {
                            count,
                            stdcall: convention == CallConv::X86Stdcall,
                        }
                    }
                    (CallConv::X86Stdcall, CallConv::X86Regparm { count, .. }) => {
                        CallConv::X86Regparm {
                            count,
                            stdcall: true,
                        }
                    }
                    _ => convention,
                },
            },
            CTypeKind::Pointer(pointee, space) => {
                CTypeKind::Pointer(self.with_convention(pointee, convention)?, space)
            }
            CTypeKind::Array { element, extent } => CTypeKind::Array {
                element: self.with_convention(element, convention)?,
                extent,
            },
            #[expect(
                slate::sensitive_wildcard,
                reason = "a convention reaches only a function type, through pointers and arrays; other types keep their type unchanged"
            )]
            _ => return None,
        };
        Some(self.qual(rebuilt).with(q.quals))
    }

    pub fn is_void(&self, q: QualType) -> bool {
        matches!(self.canonical_kind(q), CTypeKind::Void)
    }

    pub fn is_array(&self, q: QualType) -> bool {
        matches!(self.canonical_kind(q), CTypeKind::Array { .. })
    }

    pub fn is_function(&self, q: QualType) -> bool {
        matches!(self.canonical_kind(q), CTypeKind::Function { .. })
    }

    pub fn is_pointer(&self, q: QualType) -> bool {
        matches!(self.canonical_kind(q), CTypeKind::Pointer(..))
    }

    pub fn is_block_pointer(&self, q: QualType) -> bool {
        matches!(self.canonical_kind(q), CTypeKind::BlockPointer(..))
    }

    pub fn is_pointer_like(&self, q: QualType) -> bool {
        self.is_pointer(q) || self.is_block_pointer(q)
    }

    pub fn is_variably_modified(&self, q: QualType) -> bool {
        self.any_variable_extent(q, &|_| true)
    }

    fn any_variable_extent(
        &self,
        q: QualType,
        matches: &dyn Fn(Option<BindingId>) -> bool,
    ) -> bool {
        match self.canonical_kind(q) {
            CTypeKind::Pointer(pointee, _) => self.any_variable_extent(*pointee, matches),
            CTypeKind::Array { element, extent } => {
                matches!(extent, Extent::Variable(binding) if matches(*binding))
                    || self.any_variable_extent(*element, matches)
            }
            CTypeKind::Function {
                ret,
                variadic: _,
                convention: _,
                ..
            } => self.any_variable_extent(*ret, matches),
            #[expect(
                slate::sensitive_wildcard,
                reason = "C 6.7.6: a variably modified type is an array with a variable extent or a pointer, array, or function return derived from one"
            )]
            _ => false,
        }
    }

    pub fn adjust_parameter(&mut self, q: QualType) -> QualType {
        if let Some((element, _)) = self.element(q) {
            return self.pointer(element);
        }
        if self.is_function(q) {
            return self.pointer(q.local_unqualified());
        }
        q
    }

    pub fn lvalue_conversion(&mut self, q: QualType) -> QualType {
        if let Some((element, _)) = self.element(q) {
            return self.pointer(element);
        }
        if self.is_function(q) {
            return self.pointer(q.local_unqualified());
        }
        self.unqualified(q)
    }
}
