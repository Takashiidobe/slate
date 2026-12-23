use super::Lift;
use super::c::{
    Attribute, BinaryOp, CType, Declaration, Designator, Expr, FieldDeclaration, Item, Quals, Stmt,
    UnaryOp,
};
use crate::interp::{Int, IntType, Scalar, ScalarType, float_type, int_type, memory::resolve_type};
use num_bigint::BigInt;
use slate_ir::{
    Access, CallConv, Field, FloatType, Module, NumericType, PointerSpace, RecordKind,
    RecordLayout, Type, TypeDefinition, TypeDefinitionKind, TypeId, ast::Span,
};
use std::collections::{HashMap, HashSet};

fn has_other_domain(module: &Module, ty: &Type) -> bool {
    match resolve_type(module, ty) {
        Ok(Type::Numeric(NumericType::Float(format))) => format.is_decimal(),
        Ok(Type::FixedPoint(_) | Type::Imaginary(_)) => true,
        _ => false,
    }
}

pub fn ir_int(module: &Module, ty: &Type) -> Lift<IntType> {
    if has_other_domain(module, ty) {
        return Err(format!("type {ty}"));
    }
    int_type(module, ty).map_err(|stop| stop.to_string())
}

pub fn float_type_of(module: &Module, ty: &Type) -> Lift<FloatType> {
    if has_other_domain(module, ty) {
        return Err(format!("type {ty}"));
    }
    float_type(module, ty).map_err(|error| error.to_string())
}

pub fn ir_scalar(module: &Module, t: &Type) -> Lift<ScalarType> {
    if let Ok(int_ty) = ir_int(module, t) {
        return Ok(ScalarType::Int(int_ty));
    }
    if let Ok(format) = float_type_of(module, t) {
        return Ok(ScalarType::Float(format));
    }
    Err(format!("type {t}"))
}

pub fn float_ctype(format: FloatType) -> Lift<CType> {
    Ok(CType::named(match format {
        FloatType::BF16 => "__bf16",
        FloatType::F16 => "_Float16",
        FloatType::F32 => "float",
        FloatType::F64 => "double",
        FloatType::F80 => "long double",
        FloatType::F128 => "_Float128",
        FloatType::D32 | FloatType::D64 | FloatType::D128 => {
            return Err(format!("decimal float type {format}"));
        }
    }))
}

pub fn int_ctype(t: IntType) -> Lift<CType> {
    let sign = if t.signed { "" } else { "u" };
    Ok(match (t.boolean, t.bit_precise, t.width) {
        (true, _, _) => CType::named("_Bool"),
        (_, true, width) => CType::BitInt {
            signed: t.signed,
            width,
        },
        (_, _, 8 | 16 | 32 | 64) => CType::named(format!("{sign}int{}_t", t.width)),
        (_, _, 128) if t.signed => CType::named("__int128"),
        (_, _, 128) => CType::named("unsigned __int128"),
        (_, _, width) => return Err(format!("no C type for a {width}-bit integer")),
    })
}

pub fn scalar_ctype(t: ScalarType) -> Lift<CType> {
    match t {
        ScalarType::Int(int_ty) => int_ctype(int_ty),
        ScalarType::Float(format) => float_ctype(format),
    }
}

pub fn uint64() -> CType {
    CType::named("uint64_t")
}

pub fn uintptr() -> CType {
    CType::named("uintptr_t")
}

pub fn float_value_bytes(format: FloatType) -> usize {
    match format {
        FloatType::BF16 | FloatType::F16 => 2,
        FloatType::F32 | FloatType::D32 => 4,
        FloatType::F64 | FloatType::D64 => 8,
        FloatType::F80 => 10,
        FloatType::F128 | FloatType::D128 => 16,
    }
}

pub fn float_bits(format: FloatType, bits: u128) -> Lift<Expr> {
    let n = float_value_bytes(format);
    let bytes = bits.to_le_bytes()[..n]
        .iter()
        .map(|byte| (Designator::None, Expr::literal(format!("0x{byte:02x}"))))
        .collect();
    let union = CType::Union(vec![
        (
            CType::Array(Box::new(CType::named("uint8_t")), Some(n as u64)),
            "_b".to_owned(),
        ),
        (float_ctype(format)?, "_f".to_owned()),
    ]);
    let init = Expr::InitList(vec![(
        Designator::Field("_b".to_owned()),
        Expr::InitList(bytes),
    )]);
    Ok(Expr::StatementExpression(
        vec![Stmt::Declare(Declaration::local(union, "_u", Some(init)))],
        Box::new(Expr::name("_u").member("_f")),
    ))
}

pub fn hex_float(format: FloatType, bits: u128) -> Lift<Expr> {
    let value = match format {
        FloatType::F64 => f64::from_bits(bits as u64),
        FloatType::F32 => f64::from(f32::from_bits(bits as u32)),
        _ => return Err(format!("{format} global initializer")),
    };
    if value.is_nan() {
        return Err("nan global initializer".to_owned());
    }
    let magnitude = if value.is_infinite() {
        Expr::call("__builtin_inf", Vec::new())
    } else {
        let raw = value.to_bits();
        let exponent = ((raw >> 52) & 0x7ff) as i64;
        let mantissa = raw & ((1 << 52) - 1);
        let (lead, exponent) = match exponent {
            0 => (0, -1022),
            _ => (1, exponent - 1023),
        };
        Expr::literal(format!("0x{lead}.{mantissa:013x}p{exponent}"))
    };
    let signed = if value.is_sign_negative() {
        magnitude.unary(UnaryOp::Neg)
    } else {
        magnitude
    };
    Ok(signed.cast(float_ctype(format)?))
}

pub fn scalar_literal(value: &Scalar) -> Lift<Expr> {
    match value {
        Scalar::Int(int) => literal(int),
        Scalar::Float(float) => float_bits(float.format, float.bits),
    }
}

pub fn promotes(t: IntType) -> bool {
    !t.bit_precise && t.width < 32
}

pub fn unsigned_same(t: IntType) -> IntType {
    IntType {
        signed: false,
        boolean: false,
        ..t
    }
}

pub fn unsigned_wide(t: IntType) -> IntType {
    if promotes(t) {
        IntType {
            width: 32,
            signed: false,
            boolean: false,
            bit_precise: false,
        }
    } else {
        unsigned_same(t)
    }
}

pub fn literal(value: &Int) -> Lift<Expr> {
    let t = int_ctype(value.ty)?;
    let v = &value.value;
    let i64_min = BigInt::from(i64::MIN);
    let expression = if value.ty.bit_precise && value.ty.width > 128 {
        let unsigned = int_ctype(unsigned_same(value.ty))?;
        let mut bits = unsigned_same(value.ty).wrap(v);
        let mut chunks = Vec::new();
        while bits != BigInt::from(0) {
            chunks.push(&bits & BigInt::from(u64::MAX));
            bits >>= 64;
        }
        let mut expression = Expr::literal("0").cast(unsigned.clone());
        for chunk in chunks.iter().rev() {
            expression = expression
                .binary(BinaryOp::Shl, Expr::literal("64"))
                .binary(
                    BinaryOp::BitOr,
                    Expr::literal(format!("{chunk}ULL")).cast(unsigned.clone()),
                );
        }
        expression
    } else if *v >= BigInt::from(0) && *v <= BigInt::from(i32::MAX) {
        Expr::literal(v.to_string())
    } else if *v == i64_min {
        Expr::literal("9223372036854775807LL")
            .unary(UnaryOp::Neg)
            .binary(BinaryOp::Sub, Expr::literal("1"))
    } else if *v < BigInt::from(0) && *v > i64_min {
        Expr::literal(format!("{}LL", -v)).unary(UnaryOp::Neg)
    } else if *v <= BigInt::from(i64::MAX) {
        Expr::literal(format!("{v}LL"))
    } else if *v <= BigInt::from(u64::MAX) {
        Expr::literal(format!("{v}ULL"))
    } else {
        let bits = IntType {
            width: 128,
            signed: false,
            boolean: false,
            bit_precise: false,
        }
        .wrap(v);
        let low: BigInt = &bits & BigInt::from(u64::MAX);
        let high: BigInt = bits >> 64;
        Expr::literal(format!("{high}ULL"))
            .cast(CType::named("unsigned __int128"))
            .binary(BinaryOp::Shl, Expr::literal("64"))
            .binary(BinaryOp::BitOr, Expr::literal(format!("{low}ULL")))
    };
    Ok(expression.cast(t))
}

pub fn arch_macro(triple: &str) -> Lift<&'static str> {
    let arch = triple.split('-').next().unwrap_or_default();
    Ok(match arch {
        "x86_64" => "__x86_64__",
        "i386" | "i486" | "i586" | "i686" => "__i386__",
        "aarch64" => "__aarch64__",
        _ if arch.starts_with("arm") || arch.starts_with("thumb") => "__arm__",
        _ => return Err(format!("no layout guard for target {triple}")),
    })
}

pub fn qualifiers(is_const: bool, access: Access) -> Lift<Quals> {
    if access.atomic {
        return Err("atomic qualifier".to_owned());
    }
    if access.align.is_some() {
        return Err("aligned qualifier".to_owned());
    }
    Ok(Quals {
        is_const,
        volatile: access.volatile,
    })
}

pub fn definition(module: &Module, id: TypeId) -> Lift<&TypeDefinition> {
    module
        .types
        .iter()
        .map(|definition| &definition.value)
        .find(|definition| definition.id == id)
        .ok_or_else(|| format!("undefined type @type{}", id.0))
}

fn record_tag(definition: &TypeDefinition, kind: RecordKind) -> String {
    let keyword = match kind {
        RecordKind::Struct => "struct",
        RecordKind::Union => "union",
    };
    match definition.name.as_deref() {
        Some(name) if !name.is_empty() => format!("{keyword} {name}_{}", definition.id.0),
        _ => format!("{keyword} type_{}", definition.id.0),
    }
}

fn record_fields<'m>(module: &'m Module, t: &Type) -> Lift<&'m [Span<Field>]> {
    let Type::Defined(id) = t else {
        return Err(format!("field of {t}"));
    };
    match &definition(module, *id)?.kind {
        TypeDefinitionKind::Alias(aliased) => record_fields(module, aliased),
        TypeDefinitionKind::Record {
            fields: Some(fields),
            ..
        } => Ok(fields),
        _ => Err(format!("field of {t}")),
    }
}

fn member_name(field: &Field, index: usize) -> Lift<String> {
    match (&field.name, field.bit_width) {
        (Some(name), _) if !name.is_empty() => Ok(name.clone()),
        (_, None) => Ok(format!("field{index}")),
        (_, Some(_)) => Err("unnamed bit-field member".to_owned()),
    }
}

pub fn field_name(module: &Module, t: &Type, index: usize) -> Lift<String> {
    let field = record_fields(module, t)?
        .get(index)
        .ok_or_else(|| format!("field {index} of {t}"))?;
    member_name(&field.value, index)
}

pub struct Record {
    pub tag: String,
    pub items: Vec<Item>,
}

pub struct Types<'m> {
    pub module: &'m Module,
    pub records: HashMap<TypeId, Record>,
}

impl<'m> Types<'m> {
    pub fn new(module: &'m Module) -> Self {
        Types {
            module,
            records: HashMap::new(),
        }
    }

    pub fn c_type(&mut self, t: &Type) -> Lift<CType> {
        match t {
            Type::Void => Ok(CType::Void),
            Type::Pointer {
                pointee,
                is_const,
                access,
                space: PointerSpace::Default,
            } => {
                let quals = qualifiers(*is_const, *access)?;
                if matches!(pointee.as_ref(), Type::Function { .. }) && !quals.is_empty() {
                    return Err("qualified function type".to_owned());
                }
                Ok(self.c_type(pointee)?.qualified(quals).pointer())
            }
            Type::Array { element, length } => {
                Ok(CType::Array(Box::new(self.c_type(element)?), *length))
            }
            Type::Function {
                return_type,
                parameters,
                variadic,
                prototyped,
                convention: CallConv::C,
            } => {
                let list = parameters
                    .iter()
                    .map(|parameter| self.c_type(parameter))
                    .collect::<Lift<Vec<_>>>()?;
                let returns = self.c_type(return_type.as_deref().unwrap_or(&Type::Void))?;
                Ok(CType::Function {
                    returns: Box::new(returns),
                    parameters: prototyped.then_some(list),
                    variadic: *variadic,
                })
            }
            Type::Defined(id) => match &definition(self.module, *id)?.kind {
                TypeDefinitionKind::Alias(aliased) => self.c_type(aliased),
                TypeDefinitionKind::Record { .. } => {
                    self.record(*id)?;
                    Ok(CType::Record(self.records[id].tag.clone()))
                }
                TypeDefinitionKind::Enum { .. } => scalar_ctype(ir_scalar(self.module, t)?),
            },
            _ => scalar_ctype(ir_scalar(self.module, t)?),
        }
    }

    pub fn value_type(&mut self, t: &Type) -> Lift<CType> {
        if matches!(
            t,
            Type::Array { .. } | Type::VariableArray { .. } | Type::Function { .. }
        ) {
            return Err(format!("{t} value"));
        }
        self.c_type(t)
    }

    pub fn field_name(&self, t: &Type, index: usize) -> Lift<String> {
        field_name(self.module, t, index)
    }

    fn record(&mut self, id: TypeId) -> Lift<()> {
        if self.records.contains_key(&id) {
            return Ok(());
        }
        arch_macro(&self.module.target.triple)?;
        let definition = definition(self.module, id)?;
        let TypeDefinitionKind::Record {
            kind,
            fields,
            layout,
        } = &definition.kind
        else {
            return Err(format!("type @type{} is not a record", id.0));
        };
        if layout
            .as_ref()
            .is_some_and(|layout| layout.reverse_order.is_some())
        {
            return Err("record in reverse storage order".to_owned());
        }
        let tag = record_tag(definition, *kind);
        self.records.insert(
            id,
            Record {
                tag: tag.clone(),
                items: Vec::new(),
            },
        );
        let Some(fields) = fields else {
            return Ok(());
        };
        let layout = layout
            .as_ref()
            .ok_or_else(|| format!("record @type{} has no layout", id.0))?;
        let declarations = fields
            .iter()
            .enumerate()
            .map(|(index, field)| self.field(layout, index, &field.value))
            .collect::<Lift<Vec<_>>>()?;
        let record = CType::Record(tag.clone());
        let mut items = vec![
            Item::Record {
                tag,
                fields: declarations,
                attributes: vec![Attribute::Aligned(layout.align)],
            },
            Item::StaticAssert(
                Expr::SizeofType(record.clone())
                    .binary(BinaryOp::Eq, Expr::literal(layout.size.to_string())),
                "IR size",
            ),
            Item::StaticAssert(
                Expr::AlignofType(record.clone())
                    .binary(BinaryOp::Eq, Expr::literal(layout.align.to_string())),
                "IR alignment",
            ),
        ];
        for (index, field) in fields.iter().enumerate() {
            if field.value.bit_width.is_some() {
                continue;
            }
            let offset = layout.offsets.get(index).copied().unwrap_or_default();
            items.push(Item::StaticAssert(
                Expr::Offsetof(record.clone(), member_name(&field.value, index)?)
                    .binary(BinaryOp::Eq, Expr::literal(offset.to_string())),
                "IR offset",
            ));
        }
        self.records.get_mut(&id).expect("record inserted").items = items;
        Ok(())
    }

    fn field(
        &mut self,
        layout: &RecordLayout,
        index: usize,
        field: &Field,
    ) -> Lift<FieldDeclaration> {
        let quals = qualifiers(
            field.is_const,
            Access {
                align: None,
                ..field.access
            },
        )?;
        let ty = self.c_type(&field.ty)?.qualified(quals);
        let underaligned = match field.bit_width {
            Some(_) => {
                self.module
                    .target
                    .storage_of(field.ty.clone())
                    .map_err(|error| format!("bit-field layout: {error:?}"))?
                    .alignment_bytes as u64
                    > layout.align
            }
            None => layout.underaligned.get(index).copied().unwrap_or(false),
        };
        let attributes = match (underaligned, field.access.align, field.bit_width) {
            (false, None, _) => Vec::new(),
            (false, Some(align), _) => vec![Attribute::Aligned(align)],
            (true, None, Some(_)) if layout.align == 1 => vec![Attribute::Packed],
            (true, None, None) => {
                let offset = layout.offsets.get(index).copied().unwrap_or_default();
                let align = match offset {
                    0 => layout.align,
                    offset => (1 << offset.trailing_zeros()).min(layout.align),
                };
                if align == 1 {
                    vec![Attribute::Packed]
                } else {
                    vec![Attribute::Packed, Attribute::Aligned(align)]
                }
            }
            (true, Some(_), _) => return Err("underaligned field with an alignment".to_owned()),
            (true, None, Some(_)) => return Err("underaligned bit-field".to_owned()),
        };
        Ok(FieldDeclaration {
            ty,
            name: member_name(field, index).unwrap_or_default(),
            bits: field.bit_width,
            attributes,
        })
    }
}

fn by_value_records(module: &Module, t: &Type, out: &mut Vec<TypeId>) {
    match t {
        Type::Array { element, .. } => by_value_records(module, element, out),
        Type::Defined(id) => match definition(module, *id).map(|definition| &definition.kind) {
            Ok(TypeDefinitionKind::Alias(aliased)) => by_value_records(module, aliased, out),
            Ok(TypeDefinitionKind::Record { .. }) => out.push(*id),
            _ => {}
        },
        _ => {}
    }
}

pub fn record_order(
    module: &Module,
    id: TypeId,
    done: &mut HashSet<TypeId>,
    order: &mut Vec<TypeId>,
) {
    if !done.insert(id) {
        return;
    }
    if let Ok(TypeDefinition {
        kind:
            TypeDefinitionKind::Record {
                fields: Some(fields),
                ..
            },
        ..
    }) = definition(module, id)
    {
        let mut dependencies = Vec::new();
        for field in fields {
            by_value_records(module, &field.value.ty, &mut dependencies);
        }
        for dependency in dependencies {
            record_order(module, dependency, done, order);
        }
    }
    order.push(id);
}
