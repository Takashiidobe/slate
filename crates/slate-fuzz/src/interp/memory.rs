use super::choices::Choices;
use super::fast_int::FastInt;
use super::float::{FloatVal, decode_float, encode_float, float_type};
use super::races::Races;
use super::{Int, IntType, Site, Stop, UbKind, int_type, unsupported};
use num_bigint::{BigInt, Sign};
use slate_ir::options::ZeroInitPaddingBits;
use slate_ir::target_info::Endian;
use slate_ir::{
    BindingId, FloatType, Module, NumericType, PointerSpace, RecordKind, RecordLayout, Type,
    TypeDefinitionKind,
};
use std::cell::RefCell;
use std::collections::HashMap;

const SYNTHETIC_BASE: u64 = 0x1000_0000;
const ALLOC_GAP: u64 = 16;
const STACK_TOP: u64 = 0x7000_0000;

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub(crate) struct AllocId(pub(crate) u32);

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub(crate) enum Provenance {
    Alloc(AllocId),
    Function(BindingId),
    Label(BindingId),
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(crate) struct Pointer {
    pub(crate) prov: Option<Provenance>,
    pub(crate) offset: i128,
    pub(crate) width: u32,
}

impl Pointer {
    pub(crate) fn null(width: u32) -> Self {
        Self {
            prov: None,
            offset: 0,
            width,
        }
    }

    pub(crate) fn is_null(self) -> bool {
        self.prov.is_none() && self.offset == 0
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(crate) enum Byte {
    Undef,
    Bits {
        value: u8,
        init: u8,
    },
    Ptr {
        prov: Provenance,
        offset: i128,
        index: u8,
    },
}

impl Byte {
    pub(crate) const UNINIT: Self = Self::Bits { value: 0, init: 0 };

    pub(crate) const fn bits(value: u8) -> Self {
        Self::Bits { value, init: 0xFF }
    }

    pub(crate) const fn zero() -> Self {
        Self::bits(0)
    }
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub(crate) enum Val {
    Int(FastInt),
    Float(FloatVal),
    Ptr(Pointer),
    Bytes(Vec<Byte>),
    Undefined,
}

impl Val {
    pub(crate) fn is_true(&self) -> Result<bool, Stop> {
        match self {
            Self::Int(int) => Ok(int.is_true()),
            Self::Float(float) => Ok(float.is_true()),
            Self::Ptr(ptr) => Ok(!ptr.is_null()),
            Self::Bytes(_) => unsupported("aggregate used as truth value"),
            Self::Undefined => unsupported("unresolved undefined value"),
        }
    }
}

#[derive(Debug, Clone, Copy)]
pub(crate) struct Layout {
    pub(crate) size: u64,
    pub(crate) align: u64,
}

pub(crate) fn resolve_type<'m>(module: &'m Module, mut ty: &'m Type) -> Result<&'m Type, Stop> {
    let mut hops = 0u32;
    loop {
        match ty {
            Type::Defined(id) => {
                hops += 1;
                if hops > 64 {
                    return unsupported(format!("cyclic type alias @type{}", id.0));
                }
                let Some(def) = module.types.iter().find(|t| t.value.id == *id) else {
                    return unsupported(format!("undefined type @type{}", id.0));
                };
                match &def.kind {
                    TypeDefinitionKind::Alias(inner) => ty = inner,
                    _ => return Ok(ty),
                }
            }
            _ => return Ok(ty),
        }
    }
}

pub(crate) fn record_layout<'m>(
    module: &'m Module,
    ty: &'m Type,
) -> Result<&'m RecordLayout, Stop> {
    let Type::Defined(id) = resolve_type(module, ty)? else {
        return unsupported(format!("non-record type {ty}"));
    };
    let Some(def) = module.types.iter().find(|t| t.value.id == *id) else {
        return unsupported(format!("undefined type @type{}", id.0));
    };
    match &def.kind {
        TypeDefinitionKind::Record {
            layout: Some(layout),
            ..
        } if layout.reverse_order.is_some() => {
            unsupported(format!("record @type{} in reverse storage order", id.0))
        }
        TypeDefinitionKind::Record {
            layout: Some(layout),
            ..
        } => Ok(layout),
        _ => unsupported(format!("record @type{} without layout", id.0)),
    }
}

pub(crate) fn pointer_width(module: &Module, ty: &Type) -> Result<u32, Stop> {
    match resolve_type(module, ty)? {
        Type::Pointer { space, .. } => {
            Ok(module.target.pointer_storage(*space).size_bytes as u32 * 8)
        }
        Type::BlockPointer { .. } => Ok(module
            .target
            .pointer_storage(PointerSpace::Default)
            .size_bytes as u32
            * 8),
        other => unsupported(format!("non-pointer type {other}")),
    }
}

pub(crate) fn is_pointer_type(module: &Module, ty: &Type) -> Result<bool, Stop> {
    Ok(matches!(
        resolve_type(module, ty)?,
        Type::Pointer { .. } | Type::BlockPointer { .. }
    ))
}

pub(crate) fn layout_of(module: &Module, ty: &Type) -> Result<Layout, Stop> {
    let resolved = resolve_type(module, ty)?;
    if let Type::Defined(id) = resolved {
        let Some(def) = module.types.iter().find(|t| t.value.id == *id) else {
            return unsupported(format!("undefined type @type{}", id.0));
        };
        return match &def.kind {
            TypeDefinitionKind::Record {
                layout: Some(layout),
                ..
            } => Ok(Layout {
                size: layout.size,
                align: layout.align,
            }),
            TypeDefinitionKind::Enum {
                layout: Some(layout),
                ..
            } => Ok(Layout {
                size: layout.size_bytes,
                align: u64::from(layout.alignment_bytes),
            }),
            TypeDefinitionKind::Enum {
                underlying: Some(inner),
                ..
            } => layout_of(module, inner),
            TypeDefinitionKind::Alias(inner) => layout_of(module, inner),
            _ => unsupported(format!("layout of @type{}", id.0)),
        };
    }
    match resolved {
        Type::Array {
            element,
            length: Some(length),
        } => {
            let elem = layout_of(module, element)?;
            let size = elem
                .size
                .checked_mul(*length)
                .ok_or_else(|| Stop::Unsupported(format!("array size overflow for {ty}")))?;
            Ok(Layout {
                size,
                align: elem.align,
            })
        }
        Type::Pointer { space, .. } => {
            let s = module.target.pointer_storage(*space);
            Ok(Layout {
                size: s.size_bytes,
                align: u64::from(s.alignment_bytes),
            })
        }
        Type::BlockPointer { .. } => {
            let s = module.target.pointer_storage(PointerSpace::Default);
            Ok(Layout {
                size: s.size_bytes,
                align: u64::from(s.alignment_bytes),
            })
        }
        Type::Function { .. } => Ok(Layout { size: 0, align: 1 }),
        Type::Void
        | Type::Sizeless(_)
        | Type::VariableArray { .. }
        | Type::Array { length: None, .. } => unsupported(format!("layout of {ty}")),
        other => module
            .target
            .storage_of(other.clone())
            .map(|s| Layout {
                size: s.size_bytes,
                align: u64::from(s.alignment_bytes),
            })
            .map_err(|_| Stop::Unsupported(format!("layout of {ty}"))),
    }
}

pub(crate) fn zeroes_padding(module: &Module, ty: &Type) -> Result<bool, Stop> {
    match module.zero_init_padding_bits {
        ZeroInitPaddingBits::Standard => Ok(false),
        ZeroInitPaddingBits::Unions => {
            if let Type::Defined(id) = resolve_type(module, ty)?
                && let Some(def) = module.types.iter().find(|t| t.value.id == *id)
                && let TypeDefinitionKind::Record {
                    kind: RecordKind::Union,
                    ..
                } = def.kind
            {
                return Ok(true);
            }
            Ok(false)
        }
        ZeroInitPaddingBits::All => Ok(matches!(
            resolve_type(module, ty)?,
            Type::Defined(_) | Type::Array { .. }
        )),
    }
}

pub(crate) const MAX_ALLOC_BYTES: u64 = 4 << 20;

pub(crate) fn check_alloc_size(size: u64, what: &str) -> Result<usize, Stop> {
    if size > MAX_ALLOC_BYTES {
        return Err(Stop::Unsupported(format!("{what} too large: {size} bytes")));
    }
    usize::try_from(size).map_err(|_| Stop::Unsupported(format!("{what} too large: {size} bytes")))
}

pub(crate) fn padding_keep(module: &Module, ty: &Type) -> Result<Vec<u8>, Stop> {
    let layout = layout_of(module, ty)?;
    let size = check_alloc_size(layout.size, "type")?;
    let mut keep = vec![0u8; size];
    mark_data(module, ty, 0, &mut keep)?;
    Ok(keep)
}

const X87_DATA_BITS: u64 = 80;

fn mark_bits(base_byte: u64, start_bit: u64, bits: u64, keep: &mut [u8]) -> Result<(), Stop> {
    for bit in start_bit..start_bit + bits {
        let byte = usize::try_from(base_byte + bit / 8)
            .ok()
            .and_then(|idx| keep.get_mut(idx))
            .ok_or_else(|| Stop::Unsupported("padding mask out of bounds".to_owned()))?;
        *byte |= 1 << (bit % 8);
    }
    Ok(())
}

fn mark_data(module: &Module, ty: &Type, base: u64, keep: &mut [u8]) -> Result<(), Stop> {
    match resolve_type(module, ty)? {
        Type::Defined(id) => {
            let Some(def) = module.types.iter().find(|t| t.value.id == *id) else {
                return unsupported(format!("undefined type @type{}", id.0));
            };
            match &def.kind {
                TypeDefinitionKind::Record {
                    fields: Some(fields),
                    layout: Some(layout),
                    ..
                } => {
                    for (index, field) in fields.iter().enumerate() {
                        match (
                            field.bit_width,
                            layout.bit_offsets.get(index).copied().flatten(),
                        ) {
                            (Some(width), Some(bit_offset)) if field.name.is_some() => {
                                if module.target.endian == Endian::Little {
                                    mark_bits(base, bit_offset, u64::from(width), keep)?;
                                } else {
                                    let Some(unit_idx) =
                                        layout.field_units.get(index).copied().flatten()
                                    else {
                                        return unsupported("bit-field without storage unit");
                                    };
                                    let Some(unit) = layout.bit_units.get(unit_idx) else {
                                        return unsupported("bit-field storage unit missing");
                                    };
                                    let rel_offset = bit_offset - unit.offset * 8;
                                    let unit_bits = unit.size * 8;
                                    let start_bit = unit_bits
                                        .checked_sub(rel_offset + u64::from(width))
                                        .ok_or_else(|| {
                                            Stop::Unsupported(
                                                "bit-field out of storage unit".to_owned(),
                                            )
                                        })?;
                                    for i in 0..u64::from(width) {
                                        let abs = start_bit + i;
                                        let byte_idx = (abs / 8) as usize;
                                        let bit_idx = (abs % 8) as u8;
                                        let raw_idx = unit.size as usize - 1 - byte_idx;
                                        let dst = usize::try_from(base + unit.offset)
                                            .ok()
                                            .and_then(|u| keep.get_mut(u + raw_idx))
                                            .ok_or_else(|| {
                                                Stop::Unsupported(
                                                    "bit-field padding out of bounds".to_owned(),
                                                )
                                            })?;
                                        *dst |= 1 << bit_idx;
                                    }
                                }
                            }
                            (Some(_), _) => {}
                            (None, _) => {
                                let Some(&offset) = layout.offsets.get(index) else {
                                    return unsupported(format!("field offset {index} missing"));
                                };
                                mark_data(module, &field.ty, base + offset, keep)?;
                            }
                        }
                    }
                    Ok(())
                }
                TypeDefinitionKind::Enum { .. } => {
                    let size = layout_of(module, ty)?.size;
                    let start = usize::try_from(base)
                        .map_err(|_| Stop::Unsupported("padding offset overflow".to_owned()))?;
                    let len = usize::try_from(size)
                        .map_err(|_| Stop::Unsupported("padding size overflow".to_owned()))?;
                    let slice = keep.get_mut(start..start + len).ok_or_else(|| {
                        Stop::Unsupported("padding mask out of bounds".to_owned())
                    })?;
                    slice.fill(0xFF);
                    Ok(())
                }
                TypeDefinitionKind::Alias(inner) => mark_data(module, inner, base, keep),
                _ => unsupported(format!("padding layout of @type{}", id.0)),
            }
        }
        Type::Array { element, length } => {
            let stride = layout_of(module, element)?.size;
            for index in 0..length.unwrap_or(0) {
                mark_data(module, element, base + index * stride, keep)?;
            }
            Ok(())
        }
        Type::Numeric(NumericType::Float(FloatType::F80)) | Type::Imaginary(FloatType::F80) => {
            mark_bits(base, 0, X87_DATA_BITS, keep)
        }
        Type::Complex(element) | Type::Vector { element, .. } => {
            let count = match resolve_type(module, ty)? {
                Type::Vector { lanes, .. } => u64::from(*lanes),
                _ => 2,
            };
            let element = Type::Numeric(*element);
            let stride = layout_of(module, &element)?.size;
            let size = layout_of(module, ty)?.size;
            if stride == 0 || count > size / stride {
                return unsupported(format!("inconsistent component layout of {ty}"));
            }
            for i in 0..count {
                mark_data(module, &element, base + stride * i, keep)?;
            }
            Ok(())
        }
        Type::Numeric(NumericType::Integer {
            width,
            bit_precise: true,
            ..
        }) => {
            if module.target.endian == Endian::Little {
                mark_bits(base, 0, u64::from(*width), keep)
            } else {
                let size = layout_of(module, ty)?.size as usize;
                for bit in 0..u64::from(*width) {
                    let byte_idx = (bit / 8) as usize;
                    let bit_idx = (bit % 8) as u8;
                    let raw_idx = size - 1 - byte_idx;
                    let dst = usize::try_from(base)
                        .ok()
                        .and_then(|u| keep.get_mut(u + raw_idx))
                        .ok_or_else(|| {
                            Stop::Unsupported("padding mask out of bounds".to_owned())
                        })?;
                    *dst |= 1 << bit_idx;
                }
                Ok(())
            }
        }
        other => {
            let size = layout_of(module, other)?.size;
            let start = usize::try_from(base)
                .map_err(|_| Stop::Unsupported("padding offset overflow".to_owned()))?;
            let len = usize::try_from(size)
                .map_err(|_| Stop::Unsupported("padding size overflow".to_owned()))?;
            let slice = keep
                .get_mut(start..start + len)
                .ok_or_else(|| Stop::Unsupported("padding mask out of bounds".to_owned()))?;
            slice.fill(0xFF);
            Ok(())
        }
    }
}

#[derive(Debug, Clone)]
pub(crate) struct Allocation {
    pub(crate) base_addr: u64,
    pub(crate) bytes: Vec<Byte>,
    pub(crate) live: bool,
    pub(crate) readonly: bool,
    pub(super) on_heap: bool,
    pub(super) dynamic: bool,
    stack_top: u64,
}

#[derive(Debug, Clone)]
pub(crate) enum GlobalSlot {
    Alloc(AllocId),
    Deferred(String),
    Null,
}

#[derive(Debug, Clone)]
pub(crate) struct Memory {
    allocs: Vec<Allocation>,
    fn_addrs: HashMap<BindingId, u64>,
    addr_fns: HashMap<u64, BindingId>,
    label_addrs: HashMap<BindingId, u64>,
    addr_labels: HashMap<u64, BindingId>,
    next_addr: u64,
    stack_top: u64,
    pub(crate) globals: HashMap<BindingId, GlobalSlot>,
    pub(crate) statics: HashMap<BindingId, AllocId>,
    pub(super) choices: Choices,
    pub(super) races: Option<RefCell<Races>>,
}

impl Memory {
    pub(crate) fn new() -> Self {
        Self {
            allocs: Vec::new(),
            fn_addrs: HashMap::new(),
            addr_fns: HashMap::new(),
            label_addrs: HashMap::new(),
            addr_labels: HashMap::new(),
            next_addr: SYNTHETIC_BASE,
            stack_top: STACK_TOP,
            globals: HashMap::new(),
            statics: HashMap::new(),
            choices: Choices::default(),
            races: None,
        }
    }

    fn reserve_addr(&mut self, size: u64, align: u64) -> u64 {
        let align = align.max(1).next_power_of_two();
        let aligned = (self.next_addr + (align - 1)) & !(align - 1);
        self.next_addr = aligned
            .saturating_add(size.max(1))
            .saturating_add(ALLOC_GAP);
        aligned
    }

    pub(crate) fn alloc(
        &mut self,
        size: u64,
        align: u64,
        fill: Byte,
        readonly: bool,
    ) -> Result<AllocId, Stop> {
        check_alloc_size(size, "allocation")?;
        let base_addr = self.reserve_addr(size, align);
        self.alloc_at(base_addr, size, fill, readonly)
    }

    pub(super) fn alloca(
        &mut self,
        size: u64,
        padding: u64,
        align: u64,
        fill: Byte,
    ) -> Result<AllocId, Stop> {
        check_alloc_size(size, "alloca")?;
        let top = self.stack_top.checked_sub(size + padding);
        let Some(top) = top.filter(|top| *top > self.next_addr) else {
            return unsupported("alloca exhausted the stack");
        };
        let base = top - top % align.max(1);
        let id = self.alloc_at(base, size, fill, false)?;
        let previous = self.stack_top;
        if let Some(alloc) = self.get_mut(id) {
            alloc.stack_top = previous;
        }
        self.stack_top = base;
        Ok(id)
    }

    pub(super) fn pop_stack(&mut self, first: AllocId) {
        if let Some(alloc) = self.get(first) {
            self.stack_top = alloc.stack_top;
        }
    }

    fn alloc_at(
        &mut self,
        base_addr: u64,
        size: u64,
        fill: Byte,
        readonly: bool,
    ) -> Result<AllocId, Stop> {
        let len = check_alloc_size(size, "allocation")?;
        let id = AllocId(
            u32::try_from(self.allocs.len())
                .map_err(|_| Stop::Unsupported("too many allocations".to_owned()))?,
        );
        self.allocs.push(Allocation {
            base_addr,
            bytes: vec![fill; len],
            live: true,
            readonly,
            on_heap: false,
            dynamic: false,
            stack_top: 0,
        });
        Ok(id)
    }

    pub(crate) fn get(&self, id: AllocId) -> Option<&Allocation> {
        self.allocs.get(id.0 as usize)
    }

    pub(crate) fn get_mut(&mut self, id: AllocId) -> Option<&mut Allocation> {
        self.allocs.get_mut(id.0 as usize)
    }

    pub(crate) fn free(&mut self, id: AllocId) {
        if let Some(alloc) = self.allocs.get_mut(id.0 as usize) {
            alloc.live = alloc.on_heap;
        }
    }

    pub(crate) fn fn_addr(&mut self, id: BindingId) -> u64 {
        if let Some(&addr) = self.fn_addrs.get(&id) {
            return addr;
        }
        let addr = self.reserve_addr(16, 16);
        self.fn_addrs.insert(id, addr);
        self.addr_fns.insert(addr, id);
        addr
    }

    pub(crate) fn resolve_function(&mut self, ptr: Pointer, at: Site) -> Result<BindingId, Stop> {
        if ptr.is_null() {
            return Err(Stop::Ub {
                kind: UbKind::NullDeref,
                at,
            });
        }
        match ptr.prov {
            Some(Provenance::Function(id)) if ptr.offset == 0 => Ok(id),
            Some(Provenance::Function(_)) | None => {
                let addr = self.addr_of(ptr);
                self.addr_fns.get(&addr).copied().ok_or(Stop::Ub {
                    kind: UbKind::InvalidPointer,
                    at,
                })
            }
            Some(Provenance::Alloc(_) | Provenance::Label(_)) => Err(Stop::Ub {
                kind: UbKind::InvalidPointer,
                at,
            }),
        }
    }

    /// Replaces pointer bytes with the bytes of the address.
    pub(super) fn expose(&mut self, bytes: &mut [Byte]) {
        for byte in bytes {
            if let Byte::Ptr {
                prov,
                offset,
                index,
            } = *byte
            {
                let pointer = Pointer {
                    prov: Some(prov),
                    offset,
                    width: 64,
                };
                let shift = u32::from(index) * 8;
                *byte = Byte::bits(self.addr_of(pointer).checked_shr(shift).unwrap_or(0) as u8);
            }
        }
    }

    pub(crate) fn label_addr(&mut self, id: BindingId) -> u64 {
        if let Some(&addr) = self.label_addrs.get(&id) {
            return addr;
        }
        let addr = self.reserve_addr(16, 16);
        self.label_addrs.insert(id, addr);
        self.addr_labels.insert(addr, id);
        addr
    }

    pub(crate) fn resolve_label(&mut self, ptr: Pointer, at: Site) -> Result<BindingId, Stop> {
        if ptr.is_null() {
            return Err(Stop::Ub {
                kind: UbKind::NullDeref,
                at,
            });
        }
        match ptr.prov {
            Some(Provenance::Label(id)) if ptr.offset == 0 => Ok(id),
            Some(Provenance::Label(_)) | None => {
                let addr = self.addr_of(ptr);
                self.addr_labels.get(&addr).copied().ok_or(Stop::Ub {
                    kind: UbKind::InvalidPointer,
                    at,
                })
            }
            Some(Provenance::Alloc(_) | Provenance::Function(_)) => Err(Stop::Ub {
                kind: UbKind::InvalidPointer,
                at,
            }),
        }
    }

    pub(crate) fn addr_of(&mut self, ptr: Pointer) -> u64 {
        let base = match ptr.prov {
            None => 0i128,
            Some(Provenance::Alloc(id)) => {
                self.get(id).map_or(0, |alloc| i128::from(alloc.base_addr))
            }
            Some(Provenance::Function(id)) => i128::from(self.fn_addr(id)),
            Some(Provenance::Label(id)) => i128::from(self.label_addr(id)),
        };
        let addr = base.wrapping_add(ptr.offset);
        wrap_unsigned_bits(addr, ptr.width) as u64
    }

    pub(crate) fn resolve_raw_addr(
        &self,
        addr: u64,
        size: u64,
        at: Site,
    ) -> Result<(AllocId, u64), Stop> {
        if addr == 0 {
            return Err(Stop::Ub {
                kind: UbKind::NullDeref,
                at,
            });
        }
        for (index, alloc) in self.allocs.iter().enumerate() {
            if !alloc.live {
                continue;
            }
            let len = alloc.bytes.len() as u64;
            if addr >= alloc.base_addr && addr < alloc.base_addr.saturating_add(len) {
                let offset = addr - alloc.base_addr;
                if offset.checked_add(size).is_some_and(|end| end <= len) {
                    return Ok((AllocId(index as u32), offset));
                }
                return Err(Stop::Ub {
                    kind: UbKind::OutOfBounds,
                    at,
                });
            }
        }
        Err(Stop::Ub {
            kind: UbKind::InvalidPointer,
            at,
        })
    }

    pub(crate) fn check_read(
        &self,
        alloc: AllocId,
        offset: u64,
        size: u64,
        at: Site,
    ) -> Result<&[Byte], Stop> {
        if let Some(races) = &self.races {
            races.borrow_mut().access(alloc, offset, size, false, &at)?;
        }
        let Some(allocation) = self.get(alloc) else {
            return Err(Stop::Ub {
                kind: UbKind::InvalidPointer,
                at,
            });
        };
        if !allocation.live {
            return Err(Stop::Ub {
                kind: UbKind::UseAfterScope,
                at,
            });
        }
        let start = usize::try_from(offset).map_err(|_| Stop::Ub {
            kind: UbKind::OutOfBounds,
            at: at.clone(),
        })?;
        let len = usize::try_from(size).map_err(|_| Stop::Ub {
            kind: UbKind::OutOfBounds,
            at: at.clone(),
        })?;
        let end = start.checked_add(len).ok_or_else(|| Stop::Ub {
            kind: UbKind::OutOfBounds,
            at: at.clone(),
        })?;
        allocation.bytes.get(start..end).ok_or(Stop::Ub {
            kind: UbKind::OutOfBounds,
            at,
        })
    }

    pub(crate) fn check_write(
        &mut self,
        alloc: AllocId,
        offset: u64,
        size: u64,
        at: Site,
    ) -> Result<&mut [Byte], Stop> {
        if let Some(races) = &mut self.races {
            races.get_mut().access(alloc, offset, size, true, &at)?;
        }
        let Some(allocation) = self.get_mut(alloc) else {
            return Err(Stop::Ub {
                kind: UbKind::InvalidPointer,
                at,
            });
        };
        if !allocation.live {
            return Err(Stop::Ub {
                kind: UbKind::UseAfterScope,
                at,
            });
        }
        if allocation.readonly {
            return Err(Stop::Ub {
                kind: UbKind::ReadOnlyWrite,
                at,
            });
        }
        let start = usize::try_from(offset).map_err(|_| Stop::Ub {
            kind: UbKind::OutOfBounds,
            at: at.clone(),
        })?;
        let len = usize::try_from(size).map_err(|_| Stop::Ub {
            kind: UbKind::OutOfBounds,
            at: at.clone(),
        })?;
        let end = start.checked_add(len).ok_or_else(|| Stop::Ub {
            kind: UbKind::OutOfBounds,
            at: at.clone(),
        })?;
        allocation.bytes.get_mut(start..end).ok_or(Stop::Ub {
            kind: UbKind::OutOfBounds,
            at,
        })
    }

    pub(crate) fn encode_val(
        &mut self,
        module: &Module,
        ty: &Type,
        val: &Val,
    ) -> Result<Vec<Byte>, Stop> {
        let layout = layout_of(module, ty)?;
        let size = usize::try_from(layout.size)
            .map_err(|_| Stop::Unsupported(format!("type too large: {ty}")))?;
        match val {
            Val::Undefined => undefined_bytes(module, ty),
            Val::Bytes(bytes) => {
                if bytes.len() != size {
                    return unsupported(format!(
                        "ill-typed aggregate write ({} bytes into {size} bytes for {ty})",
                        bytes.len()
                    ));
                }
                Ok(bytes.clone())
            }
            Val::Int(int) => {
                let target_int = int_type(module, ty)?;
                if target_int != int.ty {
                    return unsupported(format!("ill-typed store of {} into {ty}", int.to_int()));
                }
                Ok(encode_int(&int.to_int(), size, module.target.endian))
            }
            Val::Float(float) => {
                let target_float = float_type(module, ty)?;
                if target_float != float.format {
                    return unsupported(format!("ill-typed store of {float} into {ty}"));
                }
                Ok(encode_float(*float, size, module.target.endian))
            }
            Val::Ptr(ptr) => {
                let width = pointer_width(module, ty)?;
                if size * 8 != width as usize {
                    return unsupported(format!("pointer size mismatch for {ty}"));
                }
                Ok(encode_ptr(*ptr, size, module.target.endian))
            }
        }
    }

    pub(crate) fn decode_val(
        &mut self,
        module: &Module,
        ty: &Type,
        bytes: &[Byte],
        at: Site,
    ) -> Result<Val, Stop> {
        let mut filled;
        let mut bytes = bytes;
        if bytes.contains(&Byte::Undef) {
            let number = int_type(module, ty).is_ok() || float_type(module, ty).is_ok();
            if number {
                let keep = padding_keep(module, ty)?;
                let mut data = bytes.iter().zip(&keep).filter(|(_, keep)| **keep != 0);
                if data.all(|(byte, _)| *byte == Byte::Undef) {
                    return Ok(Val::Undefined);
                }
            }
            if number || is_pointer_type(module, ty)? {
                filled = bytes.to_vec();
                self.choices.fill(&mut filled);
                bytes = &filled;
            }
        }
        if is_pointer_type(module, ty)? {
            let width = pointer_width(module, ty)?;
            return decode_ptr(self, bytes, width, module.target.endian, at).map(Val::Ptr);
        }
        if let Ok(int_ty) = int_type(module, ty) {
            return decode_int(self, bytes, int_ty, module.target.endian, at)
                .map(|int| Val::Int(FastInt::from_int(&int)));
        }
        if let Ok(format) = float_type(module, ty) {
            return decode_float(bytes, format, module.target.endian, at).map(Val::Float);
        }
        Ok(Val::Bytes(bytes.to_vec()))
    }
}

pub(super) fn undefined_bytes(module: &Module, ty: &Type) -> Result<Vec<Byte>, Stop> {
    let undefined = |keep| if keep == 0 { Byte::UNINIT } else { Byte::Undef };
    Ok(padding_keep(module, ty)?
        .into_iter()
        .map(undefined)
        .collect())
}

pub(crate) fn wrap_unsigned_bits(value: i128, width: u32) -> u128 {
    if width >= 128 {
        value as u128
    } else {
        (value as u128) & ((1u128 << width) - 1)
    }
}

pub(crate) fn encode_int(int: &Int, size: usize, endian: Endian) -> Vec<Byte> {
    let storage_bits = (size as u32) * 8;
    let stored = if int.ty.signed && int.value.sign() == Sign::Minus {
        &int.value + (BigInt::from(1) << storage_bits)
    } else {
        let mask = (BigInt::from(1) << storage_bits) - 1;
        &int.value & mask
    };
    let mut raw = stored.to_bytes_le().1;
    raw.resize(size, 0);
    if endian == Endian::Big {
        raw.reverse();
    }
    raw.into_iter().map(Byte::bits).collect()
}

pub(crate) fn decode_int(
    memory: &mut Memory,
    bytes: &[Byte],
    ty: IntType,
    endian: Endian,
    at: Site,
) -> Result<Int, Stop> {
    let mut raw = Vec::with_capacity(bytes.len());
    for &byte in bytes {
        match byte {
            Byte::Undef => return unsupported("unresolved undefined byte"),
            Byte::Bits { value, init } => {
                if init != 0xFF {
                    return Err(Stop::Ub {
                        kind: UbKind::UninitializedRead,
                        at,
                    });
                }
                raw.push(value);
            }
            Byte::Ptr {
                prov,
                offset,
                index,
            } => {
                let width = (bytes.len() as u32).max(8) * 8;
                let addr = memory.addr_of(Pointer {
                    prov: Some(prov),
                    offset,
                    width: width.min(64),
                });
                let shift = u32::from(index) * 8;
                let value = if shift < 64 { (addr >> shift) as u8 } else { 0 };
                raw.push(value);
            }
        }
    }
    if endian == Endian::Big {
        raw.reverse();
    }
    let unsigned = BigInt::from_bytes_le(Sign::Plus, &raw);
    Ok(Int::new(ty.wrap(&unsigned), ty))
}

pub(crate) fn encode_ptr(ptr: Pointer, size: usize, endian: Endian) -> Vec<Byte> {
    match ptr.prov {
        Some(prov) => {
            let mut out: Vec<Byte> = (0..size)
                .map(|index| Byte::Ptr {
                    prov,
                    offset: ptr.offset,
                    index: index as u8,
                })
                .collect();
            if endian == Endian::Big {
                out.reverse();
            }
            out
        }
        None => {
            let mut raw = (ptr.offset as u128).to_le_bytes()[..size].to_vec();
            if endian == Endian::Big {
                raw.reverse();
            }
            raw.into_iter().map(Byte::bits).collect()
        }
    }
}

pub(crate) fn decode_ptr(
    memory: &mut Memory,
    bytes: &[Byte],
    width: u32,
    endian: Endian,
    at: Site,
) -> Result<Pointer, Stop> {
    let size = bytes.len();
    let ordered: Vec<Byte> = if endian == Endian::Big {
        bytes.iter().rev().copied().collect()
    } else {
        bytes.to_vec()
    };
    if let Some(&Byte::Ptr {
        prov,
        offset,
        index: 0,
    }) = ordered.first()
    {
        let intact = ordered.iter().enumerate().all(|(i, byte)| {
            matches!(
                byte,
                Byte::Ptr { prov: p, offset: o, index }
                    if *p == prov && *o == offset && usize::from(*index) == i
            )
        });
        if intact {
            return Ok(Pointer {
                prov: Some(prov),
                offset,
                width,
            });
        }
    }
    let int_ty = IntType {
        width: (size as u32) * 8,
        signed: false,
        boolean: false,
        bit_precise: false,
    };
    let int = decode_int(memory, bytes, int_ty, endian, at)?;
    let addr = u128::try_from(&int.value).unwrap_or(0);
    Ok(Pointer {
        prov: None,
        offset: addr as i128,
        width,
    })
}

pub(crate) fn read_bitfield(
    bytes: &[Byte],
    bit_offset: u64,
    width: u32,
    ty: IntType,
    endian: Endian,
    at: Site,
) -> Result<Int, Stop> {
    let unit_bits = (bytes.len() as u64) * 8;
    let start_bit = if endian == Endian::Little {
        bit_offset
    } else {
        unit_bits
            .checked_sub(bit_offset + u64::from(width))
            .ok_or_else(|| Stop::Unsupported("bit-field out of storage unit".to_owned()))?
    };
    let mut result = BigInt::from(0);
    for i in 0..u64::from(width) {
        let abs = start_bit + i;
        let byte_idx = (abs / 8) as usize;
        let bit_idx = (abs % 8) as u8;
        let raw_idx = if endian == Endian::Little {
            byte_idx
        } else {
            bytes.len() - 1 - byte_idx
        };
        let Some(&Byte::Bits { value, init }) = bytes.get(raw_idx) else {
            return Err(Stop::Ub {
                kind: UbKind::UninitializedRead,
                at,
            });
        };
        if (init & (1 << bit_idx)) == 0 {
            return Err(Stop::Ub {
                kind: UbKind::UninitializedRead,
                at,
            });
        }
        if (value & (1 << bit_idx)) != 0 {
            result |= BigInt::from(1) << i;
        }
    }
    let field_ty = IntType {
        width,
        signed: ty.signed && !ty.boolean,
        boolean: ty.boolean,
        bit_precise: ty.bit_precise,
    };
    Ok(Int::new(ty.wrap(&field_ty.wrap(&result)), ty))
}

pub(crate) fn write_bitfield(
    bytes: &mut [Byte],
    bit_offset: u64,
    width: u32,
    value: &Int,
    endian: Endian,
) -> Result<(), Stop> {
    let unit_bits = (bytes.len() as u64) * 8;
    let start_bit = if endian == Endian::Little {
        bit_offset
    } else {
        unit_bits
            .checked_sub(bit_offset + u64::from(width))
            .ok_or_else(|| Stop::Unsupported("bit-field out of storage unit".to_owned()))?
    };
    let field_mask = (BigInt::from(1) << width) - 1;
    let bits = &value.value & field_mask;
    for i in 0..u64::from(width) {
        let abs = start_bit + i;
        let byte_idx = (abs / 8) as usize;
        let bit_idx = (abs % 8) as u8;
        let raw_idx = if endian == Endian::Little {
            byte_idx
        } else {
            bytes.len() - 1 - byte_idx
        };
        let slot = bytes
            .get_mut(raw_idx)
            .ok_or_else(|| Stop::Unsupported("bit-field out of storage unit".to_owned()))?;
        let (mut cur_val, mut cur_init) = match *slot {
            Byte::Bits { value, init } => (value, init),
            Byte::Ptr { .. } => (0, 0),
            Byte::Undef => return unsupported("unresolved undefined byte"),
        };
        let mask = 1u8 << bit_idx;
        let set = ((&bits >> i) & BigInt::from(1)) != BigInt::from(0);
        if set {
            cur_val |= mask;
        } else {
            cur_val &= !mask;
        }
        cur_init |= mask;
        *slot = Byte::Bits {
            value: cur_val,
            init: cur_init,
        };
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn alloc_rejects_oversized_buffers() {
        let mut memory = Memory::new();
        let err = memory
            .alloc(MAX_ALLOC_BYTES + 1, 16, Byte::zero(), false)
            .unwrap_err();
        assert!(matches!(err, Stop::Unsupported(msg) if msg.contains("too large")));
    }
}
