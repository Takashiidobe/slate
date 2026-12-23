use crate::interp::{Int, IntType, Scalar, ScalarType, float_type, int_type};
use num_bigint::BigInt;
use slate_ir::{
    Access, AggregateTarget, ArithOp, ArithSema, BindingId, CallConv, Callee, CompareOp,
    ConversionKind, Evaluation, Field, FloatClassTest, FloatType, Function, Global, LogicalOp,
    Module, Number, Overflow, Parameters, Place, PlaceKind, PointerSpace, RecordKind, RecordLayout,
    ShiftFill, Statement, StorageDuration, Type, TypeDefinition, TypeDefinitionKind, TypeId,
    UnaryArithOp, Value, ValueKind, ast::Span,
};
use std::collections::{HashMap, HashSet};

type Lift<T> = Result<T, String>;

pub struct Entry {
    pub function: String,
    pub arguments: Vec<Scalar>,
}

fn ty(module: &Module, ty: &Type) -> Lift<IntType> {
    int_type(module, ty).map_err(|stop| stop.to_string())
}

fn scalar_ty(module: &Module, t: &Type) -> Lift<ScalarType> {
    if let Ok(int_ty) = int_type(module, t) {
        return Ok(ScalarType::Int(int_ty));
    }
    if let Ok(format) = float_type(module, t) {
        return Ok(ScalarType::Float(format));
    }
    Err(format!("type {t}"))
}

fn c_float_type(format: FloatType) -> Lift<String> {
    Ok(match format {
        FloatType::BF16 => "__bf16",
        FloatType::F16 => "_Float16",
        FloatType::F32 => "float",
        FloatType::F64 => "double",
        FloatType::F80 => "long double",
        FloatType::F128 => "_Float128",
        FloatType::D32 | FloatType::D64 | FloatType::D128 => {
            return Err(format!("decimal float type {format}"));
        }
    }
    .to_owned())
}

fn c_scalar_type(t: ScalarType) -> Lift<String> {
    match t {
        ScalarType::Int(int_ty) => c_type(int_ty),
        ScalarType::Float(format) => c_float_type(format),
    }
}

fn float_value_bytes(format: FloatType) -> usize {
    match format {
        FloatType::BF16 | FloatType::F16 => 2,
        FloatType::F32 | FloatType::D32 => 4,
        FloatType::F64 | FloatType::D64 => 8,
        FloatType::F80 => 10,
        FloatType::F128 | FloatType::D128 => 16,
    }
}

fn float_from_bits_expr(format: FloatType, bits: u128) -> Lift<String> {
    let ct = c_float_type(format)?;
    let n = float_value_bytes(format);
    let bytes = bits.to_le_bytes();
    let elems: Vec<String> = bytes[..n].iter().map(|b| format!("0x{b:02x}")).collect();
    Ok(format!(
        "({{ union {{ uint8_t _b[{n}]; {ct} _f; }} _u = {{ ._b = {{ {} }} }}; _u._f; }})",
        elems.join(", ")
    ))
}

fn scalar_literal(value: &Scalar) -> Lift<String> {
    match value {
        Scalar::Int(int) => literal(int),
        Scalar::Float(float) => float_from_bits_expr(float.format, float.bits),
    }
}

fn c_type(t: IntType) -> Lift<String> {
    let sign = if t.signed { "" } else { "u" };
    Ok(match (t.boolean, t.bit_precise, t.width) {
        (true, _, _) => "_Bool".to_owned(),
        (_, true, width) if t.signed => format!("_BitInt({width})"),
        (_, true, width) => format!("unsigned _BitInt({width})"),
        (_, _, 8 | 16 | 32 | 64) => format!("{sign}int{}_t", t.width),
        (_, _, 128) if t.signed => "__int128".to_owned(),
        (_, _, 128) => "unsigned __int128".to_owned(),
        (_, _, width) => return Err(format!("no C type for a {width}-bit integer")),
    })
}

fn promotes(t: IntType) -> bool {
    !t.bit_precise && t.width < 32
}

fn unsigned_same(t: IntType) -> Lift<String> {
    c_type(IntType {
        signed: false,
        boolean: false,
        ..t
    })
}

fn unsigned_wide(t: IntType) -> Lift<String> {
    if promotes(t) {
        Ok("uint32_t".to_owned())
    } else {
        unsigned_same(t)
    }
}

fn literal(value: &Int) -> Lift<String> {
    let t = c_type(value.ty)?;
    let v = &value.value;
    let i64_min = BigInt::from(i64::MIN);
    Ok(if value.ty.bit_precise && value.ty.width > 128 {
        let unsigned = unsigned_same(value.ty)?;
        let mut bits = IntType {
            signed: false,
            ..value.ty
        }
        .wrap(v);
        let mut chunks = Vec::new();
        while bits != BigInt::from(0) {
            chunks.push(&bits & BigInt::from(u64::MAX));
            bits >>= 64;
        }
        let mut expression = format!("(({unsigned})0)");
        for chunk in chunks.iter().rev() {
            expression = format!("(({expression} << 64) | ({unsigned}){chunk}ULL)");
        }
        format!("(({t}){expression})")
    } else if *v >= BigInt::from(0) && *v <= BigInt::from(i32::MAX) {
        format!("(({t}){v})")
    } else if *v == i64_min {
        format!("(({t})(-9223372036854775807LL - 1))")
    } else if *v > i64_min && *v <= BigInt::from(i64::MAX) {
        format!("(({t}){v}LL)")
    } else if *v > BigInt::from(0) && *v <= BigInt::from(u64::MAX) {
        format!("(({t}){v}ULL)")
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
        format!("(({t})(((unsigned __int128){high}ULL << 64) | {low}ULL))")
    })
}

fn arch_macro(triple: &str) -> Lift<&'static str> {
    let arch = triple.split('-').next().unwrap_or_default();
    Ok(match arch {
        "x86_64" => "__x86_64__",
        "i386" | "i486" | "i586" | "i686" => "__i386__",
        "aarch64" => "__aarch64__",
        _ if arch.starts_with("arm") || arch.starts_with("thumb") => "__arm__",
        _ => return Err(format!("no layout guard for target {triple}")),
    })
}

fn qualifiers(is_const: bool, access: Access) -> Lift<String> {
    if access.atomic {
        return Err("atomic qualifier".to_owned());
    }
    if access.align.is_some() {
        return Err("aligned qualifier".to_owned());
    }
    let mut text = String::new();
    if is_const {
        text.push_str("const ");
    }
    if access.volatile {
        text.push_str("volatile ");
    }
    Ok(text)
}

fn definition(module: &Module, id: TypeId) -> Lift<&TypeDefinition> {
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

fn declarator(
    module: &Module,
    records: &mut HashSet<TypeId>,
    t: &Type,
    quals: &str,
    inner: &str,
) -> Lift<String> {
    let named = |base: &str| {
        if inner.is_empty() {
            format!("{quals}{base}")
        } else {
            format!("{quals}{base} {inner}")
        }
    };
    match t {
        Type::Void => Ok(named("void")),
        Type::Pointer {
            pointee,
            is_const,
            access,
            space: PointerSpace::Default,
        } => {
            let star = format!("*{quals}{inner}");
            let star = match pointee.as_ref() {
                Type::Array { .. } | Type::Function { .. } => format!("({})", star.trim_end()),
                _ => star,
            };
            declarator(
                module,
                records,
                pointee,
                &qualifiers(*is_const, *access)?,
                &star,
            )
        }
        Type::Array { element, length } => {
            let length = length.map(|length| length.to_string()).unwrap_or_default();
            declarator(
                module,
                records,
                element,
                quals,
                &format!("{inner}[{length}]"),
            )
        }
        Type::Function {
            return_type,
            parameters,
            variadic,
            prototyped,
            convention: CallConv::C,
        } => {
            if !quals.is_empty() {
                return Err("qualified function type".to_owned());
            }
            let mut list = parameters
                .iter()
                .map(|parameter| declarator(module, records, parameter, "", ""))
                .collect::<Lift<Vec<_>>>()?;
            if *variadic {
                list.push("...".to_owned());
            }
            let list = match (*prototyped, list.is_empty()) {
                (false, _) => String::new(),
                (true, true) => "void".to_owned(),
                (true, false) => list.join(", "),
            };
            let returns = return_type.as_deref().unwrap_or(&Type::Void);
            declarator(module, records, returns, "", &format!("{inner}({list})"))
        }
        Type::Defined(id) => match &definition(module, *id)?.kind {
            TypeDefinitionKind::Alias(aliased) => {
                declarator(module, records, aliased, quals, inner)
            }
            TypeDefinitionKind::Record { kind, .. } => {
                record_definition(module, records, *id)?;
                Ok(named(&record_tag(definition(module, *id)?, *kind)))
            }
            TypeDefinitionKind::Enum { .. } => Ok(named(&c_scalar_type(scalar_ty(module, t)?)?)),
        },
        _ => Ok(named(&c_scalar_type(scalar_ty(module, t)?)?)),
    }
}

fn field_declaration(
    module: &Module,
    records: &mut HashSet<TypeId>,
    layout: &RecordLayout,
    index: usize,
    field: &Field,
) -> Lift<String> {
    let name = member_name(field, index).unwrap_or_default();
    let quals = qualifiers(
        field.is_const,
        Access {
            align: None,
            ..field.access
        },
    )?;
    let declaration = declarator(module, records, &field.ty, &quals, &name)?;
    let bits = field
        .bit_width
        .map(|width| format!(" : {width}"))
        .unwrap_or_default();
    let underaligned = match field.bit_width {
        Some(_) => {
            module
                .target
                .storage_of(field.ty.clone())
                .map_err(|error| format!("bit-field layout: {error:?}"))?
                .alignment_bytes as u64
                > layout.align
        }
        None => layout.underaligned.get(index).copied().unwrap_or(false),
    };
    let attributes = match (underaligned, field.access.align, field.bit_width) {
        (false, None, _) => String::new(),
        (false, Some(align), _) => format!(" __attribute__((aligned({align})))"),
        (true, None, Some(_)) if layout.align == 1 => " __attribute__((packed))".to_owned(),
        (true, None, None) => {
            let offset = layout.offsets.get(index).copied().unwrap_or_default();
            let align = match offset {
                0 => layout.align,
                offset => (1 << offset.trailing_zeros()).min(layout.align),
            };
            if align == 1 {
                " __attribute__((packed))".to_owned()
            } else {
                format!(" __attribute__((packed, aligned({align})))")
            }
        }
        (true, Some(_), _) => return Err("underaligned field with an alignment".to_owned()),
        (true, None, Some(_)) => return Err("underaligned bit-field".to_owned()),
    };
    Ok(format!("{declaration}{bits}{attributes};"))
}

fn record_definition(
    module: &Module,
    records: &mut HashSet<TypeId>,
    id: TypeId,
) -> Lift<Vec<String>> {
    if !records.insert(id) {
        return Ok(Vec::new());
    }
    arch_macro(&module.target.triple)?;
    let definition = definition(module, id)?;
    let TypeDefinitionKind::Record {
        kind,
        fields,
        layout,
    } = &definition.kind
    else {
        return Err(format!("type @type{} is not a record", id.0));
    };
    let Some(fields) = fields else {
        return Ok(Vec::new());
    };
    let layout = layout
        .as_ref()
        .ok_or_else(|| format!("record @type{} has no layout", id.0))?;
    let tag = record_tag(definition, *kind);
    let mut lines = vec![format!("{tag} {{")];
    for (index, field) in fields.iter().enumerate() {
        let declaration = field_declaration(module, records, layout, index, &field.value)?;
        lines.push(format!("    {declaration}"));
    }
    lines.push(format!("}} __attribute__((aligned({})));", layout.align));
    lines.push(format!(
        "_Static_assert(sizeof({tag}) == {}, \"IR size\");",
        layout.size
    ));
    lines.push(format!(
        "_Static_assert(_Alignof({tag}) == {}, \"IR alignment\");",
        layout.align
    ));
    for (index, field) in fields.iter().enumerate() {
        if field.value.bit_width.is_some() {
            continue;
        }
        let name = member_name(&field.value, index)?;
        let offset = layout.offsets.get(index).copied().unwrap_or_default();
        lines.push(format!(
            "_Static_assert(__builtin_offsetof({tag}, {name}) == {offset}, \"IR offset\");"
        ));
    }
    Ok(lines)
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

fn field_name(module: &Module, t: &Type, index: usize) -> Lift<String> {
    let field = record_fields(module, t)?
        .get(index)
        .ok_or_else(|| format!("field {index} of {t}"))?;
    member_name(&field.value, index)
}

fn compare_symbol(op: CompareOp) -> &'static str {
    match op {
        CompareOp::Eq => "==",
        CompareOp::Ne => "!=",
        CompareOp::Lt => "<",
        CompareOp::Le => "<=",
        CompareOp::Gt => ">",
        CompareOp::Ge => ">=",
    }
}

pub fn global_name(global: &Global) -> String {
    let stem: String = global
        .variable
        .name
        .chars()
        .filter(|c| c.is_ascii_alphanumeric() || *c == '_')
        .collect();
    match stem.chars().next() {
        Some(first) if !first.is_ascii_digit() => format!("{stem}_{}", global.variable.id.0),
        _ => format!("v_{}", global.variable.id.0),
    }
}

fn hex_float(format: FloatType, bits: u128) -> Lift<String> {
    let value = match format {
        FloatType::F64 => f64::from_bits(bits as u64),
        FloatType::F32 => f64::from(f32::from_bits(bits as u32)),
        _ => return Err(format!("{format} global initializer")),
    };
    let ct = c_float_type(format)?;
    let sign = if value.is_sign_negative() { "-" } else { "" };
    if value.is_nan() {
        return Err("nan global initializer".to_owned());
    }
    if value.is_infinite() {
        return Ok(format!("(({ct})({sign}__builtin_inf()))"));
    }
    let raw = value.to_bits();
    let exponent = ((raw >> 52) & 0x7ff) as i64;
    let mantissa = raw & ((1 << 52) - 1);
    let (lead, exponent) = match exponent {
        0 => (0, -1022),
        _ => (1, exponent - 1023),
    };
    Ok(format!(
        "(({ct})({sign}0x{lead}.{mantissa:013x}p{exponent}))"
    ))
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

fn record_order(module: &Module, id: TypeId, done: &mut HashSet<TypeId>, order: &mut Vec<TypeId>) {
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

fn record_declarations(module: &Module, used: &HashSet<TypeId>) -> Lift<Vec<String>> {
    if used.is_empty() {
        return Ok(Vec::new());
    }
    let triple = &module.target.triple;
    let mut lines = vec![
        format!("#if !defined({})", arch_macro(triple)?),
        format!("#error lifted C targets {triple}"),
        "#endif".to_owned(),
        String::new(),
    ];
    let mut used: Vec<TypeId> = used.iter().copied().collect();
    used.sort_by_key(|id| id.0);
    for id in &used {
        if let TypeDefinitionKind::Record { kind, .. } = &definition(module, *id)?.kind {
            lines.push(format!("{};", record_tag(definition(module, *id)?, *kind)));
        }
    }
    let mut done = HashSet::new();
    let mut order = Vec::new();
    for id in used {
        record_order(module, id, &mut done, &mut order);
    }
    for id in order {
        let definition = record_definition(module, &mut HashSet::new(), id)?;
        if !definition.is_empty() {
            lines.push(String::new());
            lines.extend(definition);
        }
    }
    lines.push(String::new());
    Ok(lines)
}

struct Printer<'m> {
    module: &'m Module,
    records: HashSet<TypeId>,
    functions: &'m HashMap<BindingId, &'m Function>,
    globals: &'m HashMap<BindingId, &'m Global>,
    used: HashSet<BindingId>,
    names: HashMap<BindingId, String>,
    lines: Vec<String>,
    indent: usize,
    temps: u32,
    old: Vec<String>,
    loops: Vec<BindingId>,
    targets: Vec<BindingId>,
    switches: Vec<BindingId>,
    evaluation_depth: usize,
    callees: HashSet<BindingId>,
}

impl<'m> Printer<'m> {
    fn line(&mut self, text: impl AsRef<str>) {
        self.lines
            .push(format!("{}{}", "    ".repeat(self.indent), text.as_ref()));
    }

    fn declare_scalar(&mut self, t: ScalarType) -> Lift<String> {
        self.temps += 1;
        let name = format!("t{}", self.temps);
        self.line(format!("{} {name};", c_scalar_type(t)?));
        Ok(name)
    }

    fn temp_scalar(&mut self, t: ScalarType, expression: String) -> Lift<String> {
        self.temps += 1;
        let name = format!("t{}", self.temps);
        self.line(format!("{} {name} = {expression};", c_scalar_type(t)?));
        Ok(name)
    }

    fn declaration(&mut self, ty: &Type, name: &str) -> Lift<String> {
        declarator(self.module, &mut self.records, ty, "", name)
    }

    fn value_declaration(&mut self, ty: &Type, name: &str) -> Lift<String> {
        if matches!(
            ty,
            Type::Array { .. } | Type::VariableArray { .. } | Type::Function { .. }
        ) {
            return Err(format!("{ty} value"));
        }
        self.declaration(ty, name)
    }

    fn declare_value(&mut self, ty: &Type) -> Lift<String> {
        self.temps += 1;
        let name = format!("t{}", self.temps);
        let declaration = self.value_declaration(ty, &name)?;
        self.line(format!("{declaration};"));
        Ok(name)
    }

    fn temp_value(&mut self, ty: &Type, expression: String) -> Lift<String> {
        self.temps += 1;
        let name = format!("t{}", self.temps);
        let declaration = self.value_declaration(ty, &name)?;
        self.line(format!("{declaration} = {expression};"));
        Ok(name)
    }

    fn declare(&mut self, t: IntType) -> Lift<String> {
        self.declare_scalar(ScalarType::Int(t))
    }

    fn temp(&mut self, t: IntType, expression: String) -> Lift<String> {
        self.temp_scalar(ScalarType::Int(t), expression)
    }

    fn bind(&mut self, id: BindingId, name: Option<&str>) -> String {
        let name = match name {
            Some(name) if !name.is_empty() => format!("{name}_{}", id.0),
            _ => format!("v_{}", id.0),
        };
        self.names.insert(id, name.clone());
        name
    }

    fn place(&mut self, place: &'m Place) -> Lift<String> {
        if place.access.atomic {
            return Err("atomic place".to_owned());
        }
        match &place.kind {
            PlaceKind::Binding(id) => {
                if let Some(name) = self.names.get(id) {
                    return Ok(name.clone());
                }
                let global = self
                    .globals
                    .get(id)
                    .ok_or_else(|| format!("non-local %{}", id.0))?;
                self.used.insert(*id);
                Ok(global_name(global))
            }
            PlaceKind::Deref(pointer) => {
                let pointer = self.int(pointer)?;
                Ok(format!("(*{pointer})"))
            }
            PlaceKind::Field { base, index, .. } => {
                let name = field_name(self.module, &base.ty, *index)?;
                let base = self.place(base)?;
                Ok(format!("{base}.{name}"))
            }
            PlaceKind::Index { base, index } => {
                let base = self.int(base)?;
                let index = self.int(index)?;
                Ok(format!("{base}[{index}]"))
            }
            PlaceKind::CompoundLiteral {
                object,
                storage: StorageDuration::Automatic,
                alignment,
                initializer,
            } => {
                self.local(*object, None, &place.ty, *alignment, Some(initializer))?;
                Ok(self.names[object].clone())
            }
            PlaceKind::Temporary {
                object,
                initializer,
            } => {
                self.local(*object, None, &place.ty, None, Some(initializer))?;
                Ok(self.names[object].clone())
            }
            PlaceKind::CompoundLiteral { .. } => Err("static compound literal".to_owned()),
            PlaceKind::ComplexPart { .. } => Err("complex part".to_owned()),
            PlaceKind::Lane { .. } | PlaceKind::Swizzle { .. } => Err("vector lane".to_owned()),
        }
    }

    fn function(&mut self, function: &'m Function) -> Lift<(String, String)> {
        if function.name == "main" {
            return Err("named main".to_owned());
        }
        let Some(body) = &function.body else {
            return Err("no body".to_owned());
        };
        let Parameters::Prototype {
            fixed,
            variadic: false,
        } = &function.parameters
        else {
            return Err("unprototyped or variadic".to_owned());
        };
        let mut parameters = Vec::new();
        for parameter in fixed {
            let name = self.bind(parameter.value.id, parameter.name.as_deref());
            parameters.push(self.value_declaration(&parameter.ty, &name)?);
        }
        let parameters = if parameters.is_empty() {
            "void".to_owned()
        } else {
            parameters.join(", ")
        };
        let returns = function.return_type.as_ref().unwrap_or(&Type::Void);
        if matches!(returns, Type::Array { .. } | Type::Function { .. }) {
            return Err(format!("{returns} return"));
        }
        let signature = self.declaration(returns, &format!("{}({parameters})", function.name))?;
        self.line(format!("{signature} {{"));
        self.indent += 1;
        self.block(body)?;
        self.indent -= 1;
        self.line("}");
        Ok((signature, std::mem::take(&mut self.lines).join("\n")))
    }

    fn block(&mut self, statements: &'m [Span<Statement>]) -> Lift<()> {
        statements
            .iter()
            .try_for_each(|statement| self.statement(statement))
    }

    fn braced(&mut self, statements: &'m [Span<Statement>]) -> Lift<()> {
        self.line("{");
        self.indent += 1;
        self.block(statements)?;
        self.indent -= 1;
        self.line("}");
        Ok(())
    }

    fn evaluation(&mut self, evaluation: &'m Evaluation, head: &str, tail: &str) -> Lift<()> {
        self.line(format!("{head}({{"));
        self.indent += 1;
        self.evaluation_depth += 1;
        self.block(&evaluation.statements)?;
        match self.value(&evaluation.value)? {
            Some(value) => self.line(format!("{value};")),
            None => self.line("(void)0;"),
        }
        self.evaluation_depth -= 1;
        self.indent -= 1;
        self.line(format!("}}){tail}"));
        Ok(())
    }

    fn jump(&mut self, id: BindingId, keyword: &str) -> Lift<()> {
        if keyword == "continue" && !self.loops.contains(&id) {
            return Err("continue target is not an enclosing loop".to_owned());
        }
        if !self.targets.contains(&id) {
            return Err(format!("{keyword} target is not enclosing"));
        }
        if self.loops.last() == Some(&id)
            && (keyword == "continue" || self.targets.last() == Some(&id))
        {
            self.line(format!("{keyword};"));
        } else {
            self.line(format!("goto slate_lift_{keyword}_{};", id.0));
        }
        Ok(())
    }

    fn looped(&mut self, id: BindingId, body: &'m [Span<Statement>]) -> Lift<()> {
        self.loops.push(id);
        self.targets.push(id);
        self.indent += 1;
        let result = self.block(body);
        self.line(format!("slate_lift_continue_{}: ;", id.0));
        self.indent -= 1;
        self.targets.pop();
        self.loops.pop();
        result
    }

    fn statement(&mut self, statement: &'m Statement) -> Lift<()> {
        match statement {
            Statement::Comment(_) | Statement::Null => Ok(()),
            Statement::Temporary {
                id,
                ty: t,
                initializer,
                ..
            } => self.local(*id, None, t, None, initializer.as_ref()),
            Statement::Let(variable) => {
                if variable.storage != StorageDuration::Automatic || variable.auto_init.is_some() {
                    return Err(format!("non-automatic local {}", variable.name));
                }
                self.local(
                    variable.id,
                    Some(&variable.name),
                    &variable.ty,
                    variable.alignment,
                    variable.initializer.as_ref(),
                )
            }
            Statement::Write {
                place,
                value,
                ordering: None,
                ..
            } => {
                let value = self.int(value)?;
                let place = self.place(place)?;
                self.line(format!("{place} = {value};"));
                Ok(())
            }
            Statement::Expression(Value {
                node:
                    Span {
                        value:
                            ValueKind::Call {
                                callee: Callee::Direct(id),
                                arguments,
                                ..
                            },
                        ..
                    },
                ..
            }) => {
                let call = self.call(*id, arguments)?;
                self.line(format!("{call};"));
                Ok(())
            }
            Statement::Expression(value) => self.value(value).map(|_| ()),
            Statement::Return(Some(value)) => {
                let value = self.int(value)?;
                self.line(format!("return {value};"));
                Ok(())
            }
            Statement::Return(None) => {
                self.line("return;");
                Ok(())
            }
            Statement::Block(body) | Statement::MacroExpansion { body, .. } => self.braced(body),
            Statement::If {
                init,
                condition,
                then_body,
                else_body,
                ..
            } => {
                self.line("{");
                self.indent += 1;
                self.block(init)?;
                let condition = self.int(condition)?;
                self.line(format!("if ({condition}) {{"));
                self.indent += 1;
                self.block(then_body)?;
                self.indent -= 1;
                if let Some(else_body) = else_body {
                    self.line("} else {");
                    self.indent += 1;
                    self.block(else_body)?;
                    self.indent -= 1;
                }
                self.line("}");
                self.indent -= 1;
                self.line("}");
                Ok(())
            }
            Statement::While {
                id,
                condition,
                body,
            } => {
                self.evaluation(condition, "while (", ") {")?;
                self.looped(*id, body)?;
                self.line("}");
                self.line(format!("slate_lift_break_{}: ;", id.0));
                Ok(())
            }
            Statement::DoWhile {
                id,
                body,
                condition,
            } => {
                self.line("do {");
                self.looped(*id, body)?;
                self.evaluation(condition, "} while (", ");")?;
                self.line(format!("slate_lift_break_{}: ;", id.0));
                Ok(())
            }
            Statement::For {
                id,
                init,
                condition,
                increment,
                body,
            } => {
                self.line("{");
                self.indent += 1;
                self.block(init)?;
                match condition {
                    Some(condition) => self.evaluation(condition, "for (; ", ";")?,
                    None => self.line("for (;;"),
                }
                match increment {
                    Some(increment) => self.evaluation(increment, "", ") {")?,
                    None => self.line(") {"),
                }
                self.looped(*id, body)?;
                self.line("}");
                self.line(format!("slate_lift_break_{}: ;", id.0));
                self.indent -= 1;
                self.line("}");
                Ok(())
            }
            Statement::Break(id) => self.jump(*id, "break"),
            Statement::Continue(id) => self.jump(*id, "continue"),
            Statement::LabeledBlock { id, body } => {
                self.targets.push(*id);
                self.braced(body)?;
                self.targets.pop();
                self.line(format!("slate_lift_break_{}: ;", id.0));
                Ok(())
            }
            Statement::Write { .. } => Err("atomic write".to_owned()),
            Statement::Fence { .. } => Err("fence".to_owned()),
            Statement::Assert { .. } => Err("assert".to_owned()),
            Statement::Switch {
                id,
                init,
                discriminant,
                body,
                ..
            } => {
                self.line("{");
                self.indent += 1;
                self.block(init)?;
                let discriminant = self.int(discriminant)?;
                self.line(format!("switch ({discriminant}) {{"));
                self.indent += 1;
                self.targets.push(*id);
                self.switches.push(*id);
                self.block(body)?;
                self.switches.pop();
                self.targets.pop();
                self.indent -= 1;
                self.line("}");
                self.line(format!("slate_lift_break_{}: ;", id.0));
                self.indent -= 1;
                self.line("}");
                Ok(())
            }
            Statement::Case {
                switch,
                start,
                end,
                body,
            } => {
                if self.switches.last() != Some(switch) {
                    return Err("case target is not the innermost switch".to_owned());
                }
                let start = self.case_constant(start)?;
                let end = end
                    .as_ref()
                    .map(|end| self.case_constant(end))
                    .transpose()?;
                let range = end.map(|end| format!(" ... {end}")).unwrap_or_default();
                self.line(format!("case {start}{range}: ;"));
                self.block(body)
            }
            Statement::Default { switch, body } => {
                if self.switches.last() != Some(switch) {
                    return Err("default target is not the innermost switch".to_owned());
                }
                self.line("default: ;");
                self.block(body)
            }
            Statement::Goto(id) => {
                self.line(format!("goto slate_lift_label_{};", id.0));
                Ok(())
            }
            Statement::ComputedGoto(value) => {
                let address = self.int(value)?;
                self.line(format!("goto *{address};"));
                Ok(())
            }
            Statement::Label { id, body, .. } => {
                if self.evaluation_depth > 0 {
                    return Err("label inside loop evaluation".to_owned());
                }
                self.line(format!("slate_lift_label_{}: ;", id.0));
                self.block(body)
            }
            Statement::Asm(_) => Err("asm".to_owned()),
            Statement::SehTry { .. } | Statement::SehLeave(_) => Err("seh".to_owned()),
            Statement::Defer(_) => Err("defer".to_owned()),
            Statement::OmpParallel(_) | Statement::OmpFor(_) => Err("openmp".to_owned()),
            Statement::NestedFunction(_) => Err("nested function".to_owned()),
        }
    }

    fn local(
        &mut self,
        id: BindingId,
        name: Option<&str>,
        t: &Type,
        alignment: Option<u64>,
        initializer: Option<&'m Value>,
    ) -> Lift<()> {
        let aligned = alignment
            .map(|align| format!("_Alignas({align}) "))
            .unwrap_or_default();
        if let Some(
            aggregate @ Value {
                node:
                    Span {
                        value: kind @ (ValueKind::Aggregate { .. } | ValueKind::CodeUnits(_)),
                        ..
                    },
                ..
            },
        ) = initializer
        {
            let zero_fill = matches!(
                kind,
                ValueKind::Aggregate {
                    zero_fill: true,
                    ..
                }
            );
            let name = self.bind(id, name);
            let declaration = self.declaration(t, &name)?;
            let empty = if zero_fill { " = {}" } else { "" };
            self.line(format!("{aligned}{declaration}{empty};"));
            return self.initialize(&name, aggregate, zero_fill);
        }
        let value = initializer.map(|value| self.int(value)).transpose()?;
        let name = self.bind(id, name);
        let declaration = self.declaration(t, &name)?;
        match value {
            Some(value) => self.line(format!("{aligned}{declaration} = {value};")),
            None => self.line(format!("{aligned}{declaration};")),
        }
        Ok(())
    }

    fn initialize(&mut self, target: &str, value: &'m Value, zeroed: bool) -> Lift<()> {
        if let ValueKind::CodeUnits(units) = &value.node.value {
            for (index, unit) in units.iter().enumerate() {
                self.line(format!("{target}[{index}] = {unit};"));
            }
            return Ok(());
        }
        let ValueKind::Aggregate { members, zero_fill } = &value.node.value else {
            let value = self.int(value)?;
            self.line(format!("{target} = {value};"));
            return Ok(());
        };
        if *zero_fill && !zeroed {
            self.zero(target, &value.ty)?;
        }
        let zeroed = zeroed || *zero_fill;
        for member in members {
            match member.target {
                AggregateTarget::Field(index) => {
                    let name = field_name(self.module, &value.ty, index)?;
                    self.initialize(&format!("{target}.{name}"), &member.value, zeroed)?;
                }
                AggregateTarget::Index(index) => {
                    self.initialize(&format!("{target}[{index}]"), &member.value, zeroed)?;
                }
                AggregateTarget::Range { start, end } => {
                    let once = match &member.value.node.value {
                        ValueKind::Aggregate { .. } => None,
                        _ => Some(self.int(&member.value)?),
                    };
                    self.temps += 1;
                    let index = format!("t{}", self.temps);
                    self.line(format!(
                        "for (uint64_t {index} = {start}; {index} <= {end}; {index}++) {{"
                    ));
                    self.indent += 1;
                    let element = format!("{target}[{index}]");
                    match once {
                        Some(value) => self.line(format!("{element} = {value};")),
                        None => self.initialize(&element, &member.value, zeroed)?,
                    }
                    self.indent -= 1;
                    self.line("}");
                }
            }
        }
        Ok(())
    }

    fn zero(&mut self, target: &str, t: &Type) -> Lift<()> {
        match t {
            Type::Defined(id) => {
                if let TypeDefinitionKind::Alias(aliased) = &definition(self.module, *id)?.kind {
                    return self.zero(target, aliased);
                }
                if let TypeDefinitionKind::Record { .. } = &definition(self.module, *id)?.kind {
                    self.temps += 1;
                    let zero = format!("t{}", self.temps);
                    let declaration = self.declaration(t, &zero)?;
                    self.line(format!("{declaration} = {{}};"));
                    self.line(format!("{target} = {zero};"));
                    return Ok(());
                }
                self.line(format!("{target} = 0;"));
            }
            Type::Array {
                element,
                length: Some(length),
            } => {
                self.temps += 1;
                let index = format!("t{}", self.temps);
                self.line(format!(
                    "for (uint64_t {index} = 0; {index} < {length}; {index}++) {{"
                ));
                self.indent += 1;
                self.zero(&format!("{target}[{index}]"), element)?;
                self.indent -= 1;
                self.line("}");
            }
            Type::Array { .. } | Type::VariableArray { .. } => {
                return Err("zero fill of an unsized array".to_owned());
            }
            _ => self.line(format!("{target} = 0;")),
        }
        Ok(())
    }

    fn case_constant(&self, value: &Value) -> Lift<String> {
        let ValueKind::Constant(number) = &value.node.value else {
            return Err("nonconstant case bound".to_owned());
        };
        let integer = match number {
            Number::Bool(value) => BigInt::from(*value as u8),
            Number::Integer(value) => BigInt::from(value.clone()),
            Number::SignedInteger(value) => value.clone(),
            _ => return Err("noninteger case bound".to_owned()),
        };
        literal(&Int::new(integer, ty(self.module, &value.ty)?))
    }

    fn constant_place(&mut self, place: &'m Place) -> Lift<String> {
        match &place.kind {
            PlaceKind::Binding(id) => {
                let global = self
                    .globals
                    .get(id)
                    .ok_or_else(|| format!("non-global %{} in a global initializer", id.0))?;
                self.used.insert(*id);
                Ok(global_name(global))
            }
            PlaceKind::Field { base, index, .. } => {
                let name = field_name(self.module, &base.ty, *index)?;
                Ok(format!("{}.{name}", self.constant_place(base)?))
            }
            PlaceKind::Index { base, index } => Ok(format!(
                "{}[{}]",
                self.constant(base)?,
                self.constant(index)?
            )),
            PlaceKind::Deref(pointer) => Ok(format!("(*{})", self.constant(pointer)?)),
            _ => Err("nonconstant place in a global initializer".to_owned()),
        }
    }

    fn constant(&mut self, value: &'m Value) -> Lift<String> {
        Ok(match &value.node.value {
            ValueKind::Constant(Number::FloatBits(bits)) => {
                let format = float_type(self.module, &value.ty).map_err(|e| e.to_string())?;
                hex_float(format, *bits)?
            }
            ValueKind::Constant(_) => self.int(value)?,
            ValueKind::Copy { operand, .. } => self.constant(operand)?,
            ValueKind::Null => {
                self.declaration(&value.ty, "")?;
                "((void *)0)".to_owned()
            }
            ValueKind::Aggregate { members, .. } => {
                let mut parts = Vec::new();
                for member in members {
                    let designator = match member.target {
                        AggregateTarget::Field(index) => {
                            format!(".{}", field_name(self.module, &value.ty, index)?)
                        }
                        AggregateTarget::Index(index) => format!("[{index}]"),
                        AggregateTarget::Range { start, end } => format!("[{start} ... {end}]"),
                    };
                    parts.push(format!("{designator} = {}", self.constant(&member.value)?));
                }
                format!("{{{}}}", parts.join(", "))
            }
            ValueKind::CodeUnits(units) => {
                let units: Vec<String> = units.iter().map(u32::to_string).collect();
                format!("{{{}}}", units.join(", "))
            }
            ValueKind::AddressOf(place) => format!("(&{})", self.constant_place(place)?),
            ValueKind::ArrayDecay { place, .. } => self.constant_place(place)?,
            ValueKind::FunctionDecay {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
            } => {
                let Some(function) = self.functions.get(id) else {
                    return Err(format!("decay of non-function %{}", id.0));
                };
                self.callees.insert(*id);
                function.name.clone()
            }
            ValueKind::Convert {
                kind: ConversionKind::PointerCast | ConversionKind::IntToPtr,
                operand,
                ..
            } => {
                let cast = self.declaration(&value.ty, "")?;
                format!("(({cast})({}))", self.constant(operand)?)
            }
            ValueKind::Convert {
                kind: ConversionKind::PtrToInt,
                ..
            } => return Err("pointer to integer in a global initializer".to_owned()),
            ValueKind::Convert { operand, .. } => {
                let target = c_scalar_type(scalar_ty(self.module, &value.ty)?)?;
                format!("(({target})({}))", self.constant(operand)?)
            }
            ValueKind::PointerOffset {
                pointer,
                amount,
                subtract,
                overflow: Overflow::Undefined,
                ..
            } => {
                let symbol = if *subtract { "-" } else { "+" };
                format!(
                    "({} {symbol} {})",
                    self.constant(pointer)?,
                    self.constant(amount)?
                )
            }
            ValueKind::Unary {
                op: op @ (UnaryArithOp::Neg | UnaryArithOp::Not),
                operand,
                ..
            } => {
                let target = c_scalar_type(scalar_ty(self.module, &value.ty)?)?;
                let symbol = if *op == UnaryArithOp::Neg { "-" } else { "~" };
                format!("(({target})({symbol}{}))", self.constant(operand)?)
            }
            ValueKind::Compare {
                op, left, right, ..
            } => {
                let target = c_scalar_type(scalar_ty(self.module, &value.ty)?)?;
                format!(
                    "(({target})({} {} {}))",
                    self.constant(left)?,
                    compare_symbol(*op),
                    self.constant(right)?
                )
            }
            _ => return Err("nonconstant global initializer".to_owned()),
        })
    }

    fn global(&mut self, global: &'m Global) -> Lift<LiftedGlobal> {
        let variable = &global.variable;
        if !global.definition && !global.common {
            return Err("no definition".to_owned());
        }
        if variable.storage != StorageDuration::Static {
            return Err("thread-local storage".to_owned());
        }
        let symbol = &global.symbol;
        if symbol.alias.is_some() || symbol.weakref.is_some() || symbol.ifunc.is_some() {
            return Err("aliased symbol".to_owned());
        }
        if variable.register.is_some() {
            return Err("register variable".to_owned());
        }
        if matches!(
            variable.ty,
            Type::Function { .. } | Type::VariableArray { .. } | Type::Array { length: None, .. }
        ) {
            return Err(format!("{} object", variable.ty));
        }
        let name = global_name(global);
        let readonly = variable.is_const || variable.constexpr;
        let quals = qualifiers(readonly, variable.access)?;
        let aligned = variable
            .alignment
            .map(|align| format!("_Alignas({align}) "))
            .unwrap_or_default();
        let declaration = format!(
            "static {aligned}{}",
            declarator(self.module, &mut self.records, &variable.ty, &quals, &name)?
        );
        let initializer = match &variable.initializer {
            Some(value) => format!(" = {}", self.constant(value)?),
            None => String::new(),
        };
        let pristine = if readonly {
            None
        } else {
            let twin = format!("slate_lift_init_{}", variable.id.0);
            let twin_declaration = declarator(
                self.module,
                &mut self.records,
                &variable.ty,
                "const ",
                &twin,
            )?;
            Some((
                format!("static {twin_declaration}{initializer};"),
                format!("memcpy((void *)&{name}, &{twin}, sizeof {name});"),
            ))
        };
        Ok(LiftedGlobal {
            definition: format!("{declaration}{initializer};"),
            declaration: format!("{declaration};"),
            pristine,
            callees: HashSet::new(),
            used: HashSet::new(),
            records: HashSet::new(),
        })
    }

    fn int(&mut self, value: &'m Value) -> Lift<String> {
        self.value(value)?
            .ok_or_else(|| "void value used".to_owned())
    }

    fn value(&mut self, value: &'m Value) -> Lift<Option<String>> {
        let t = || ty(self.module, &value.ty);
        let st = || scalar_ty(self.module, &value.ty);
        Ok(Some(match &value.node.value {
            ValueKind::Constant(number) => match number {
                Number::FloatBits(bits) => {
                    let format = float_type(self.module, &value.ty).map_err(|e| e.to_string())?;
                    float_from_bits_expr(format, *bits)?
                }
                Number::DecimalFloat(_) => return Err("decimal float constant".to_owned()),
                _ => {
                    let t = t()?;
                    let exact = match number {
                        Number::Bool(flag) => BigInt::from(*flag as u8),
                        Number::Integer(magnitude) => BigInt::from(magnitude.clone()),
                        Number::SignedInteger(signed) => signed.clone(),
                        Number::FloatBits(_) | Number::DecimalFloat(_) => {
                            return Err("floating constant".to_owned());
                        }
                    };
                    literal(&Int::new(exact, t))?
                }
            },
            ValueKind::Copy { operand, .. } => return self.value(operand),
            ValueKind::Void => return Ok(None),
            ValueKind::Read {
                place,
                ordering: None,
            } => {
                let place = self.place(place)?;
                self.temp_value(&value.ty, place)?
            }
            ValueKind::Store {
                place,
                value: stored,
                ordering: None,
            } => {
                let stored = self.int(stored)?;
                let place = self.place(place)?;
                self.line(format!("{place} = {stored};"));
                stored
            }
            ValueKind::Update {
                place,
                computation,
                postfix,
                ordering: None,
            } => {
                let name = self.place(place)?;
                let old = self.temp_value(&value.ty, name.clone())?;
                self.old.push(old.clone());
                let new = self.int(computation);
                self.old.pop();
                let new = new?;
                self.line(format!("{name} = {new};"));
                if *postfix { old } else { new }
            }
            ValueKind::OldValue => self
                .old
                .last()
                .cloned()
                .ok_or_else(|| "old value outside an update".to_owned())?,
            ValueKind::Conditional {
                condition,
                then_value,
                else_value,
            } => {
                let result = self.declare_value(&value.ty)?;
                let condition = self.int(condition)?;
                self.line(format!("if ({condition}) {{"));
                self.branch(&result, then_value)?;
                self.line("} else {");
                self.branch(&result, else_value)?;
                self.line("}");
                result
            }
            ValueKind::Logical { op, left, right } => {
                let result = self.declare(t()?)?;
                let left = self.int(left)?;
                let (taken, short) = match op {
                    LogicalOp::And => (format!("if ({left}) {{"), "0"),
                    LogicalOp::Or => (format!("if (!{left}) {{"), "1"),
                };
                self.line(taken);
                self.indent += 1;
                let right = self.int(right)?;
                self.line(format!("{result} = {right} != 0;"));
                self.indent -= 1;
                self.line("} else {");
                self.line(format!("    {result} = {short};"));
                self.line("}");
                result
            }
            ValueKind::Sequence { left, right } => {
                self.value(left)?;
                return self.value(right);
            }
            ValueKind::StatementExpression(evaluation) => {
                let result = match &evaluation.value.ty {
                    Type::Void => None,
                    _ => Some(self.declare_scalar(st()?)?),
                };
                self.line("{");
                self.indent += 1;
                self.block(&evaluation.statements)?;
                let value = self.value(&evaluation.value)?;
                if let (Some(result), Some(value)) = (&result, value) {
                    self.line(format!("{result} = {value};"));
                }
                self.indent -= 1;
                self.line("}");
                return Ok(result);
            }
            ValueKind::Call {
                callee: Callee::Direct(id),
                arguments,
                ..
            } => {
                let call = self.call(*id, arguments)?;
                if matches!(value.ty, Type::Void) {
                    self.line(format!("{call};"));
                    return Ok(None);
                }
                self.temp_value(&value.ty, call)?
            }
            ValueKind::Convert {
                kind:
                    kind @ (ConversionKind::PointerCast
                    | ConversionKind::PtrToInt
                    | ConversionKind::IntToPtr),
                operand,
                ..
            } => {
                let cast = self.declaration(&value.ty, "")?;
                let operand = self.int(operand)?;
                let expression = match kind {
                    ConversionKind::PointerCast => format!("({cast}){operand}"),
                    _ => format!("({cast})(uintptr_t){operand}"),
                };
                self.temp_value(&value.ty, expression)?
            }
            ValueKind::Convert { kind, operand, .. } => {
                let target = st()?;
                let source = scalar_ty(self.module, &operand.ty)?;
                let legal = match (kind, source, target) {
                    (
                        ConversionKind::FloatWiden | ConversionKind::FloatNarrow,
                        ScalarType::Float(_),
                        ScalarType::Float(_),
                    ) => true,
                    (ConversionKind::IntToFloat, ScalarType::Int(_), ScalarType::Float(_)) => true,
                    (ConversionKind::FloatToInt, ScalarType::Float(_), ScalarType::Int(_)) => true,
                    (kind, ScalarType::Int(from), ScalarType::Int(to)) if !to.boolean => match kind
                    {
                        ConversionKind::Widen => to.width >= from.width,
                        ConversionKind::Truncate => to.width <= from.width,
                        ConversionKind::Reinterpret => to.width == from.width,
                        ConversionKind::EnumToInt | ConversionKind::IntToEnum => true,
                        ConversionKind::FromBool => from.boolean,
                        _ => false,
                    },
                    _ => false,
                };
                if !legal {
                    return Err(format!("conversion {kind} from {source:?} to {}", value.ty));
                }
                let operand = self.int(operand)?;
                self.temp_scalar(target, format!("({}){operand}", c_scalar_type(target)?))?
            }
            ValueKind::Arith {
                op,
                left,
                right,
                semantics,
            } => {
                let target = st()?;
                let left = self.int(left)?;
                let right = self.int(right)?;
                match (target, semantics) {
                    (ScalarType::Float(format), ArithSema::Floating { .. }) => {
                        let ct = c_float_type(format)?;
                        let expr = match op {
                            ArithOp::Add => format!("({ct})({left} + {right})"),
                            ArithOp::Sub => format!("({ct})({left} - {right})"),
                            ArithOp::Mul => format!("({ct})({left} * {right})"),
                            ArithOp::Div => format!("({ct})({left} / {right})"),
                            _ => return Err(format!("float op {op}")),
                        };
                        self.temp_scalar(target, expr)?
                    }
                    (ScalarType::Int(t), _) => self.arith(t, *op, &left, &right, *semantics)?,
                    _ => return Err(format!("{op} with {semantics:?}")),
                }
            }
            ValueKind::Unary {
                op,
                operand,
                semantics,
            } => {
                let target = st()?;
                let operand = self.int(operand)?;
                match (target, op, semantics) {
                    (
                        ScalarType::Float(format),
                        UnaryArithOp::Neg,
                        ArithSema::Exact | ArithSema::Floating { .. },
                    ) => self
                        .temp_scalar(target, format!("({})(-{operand})", c_float_type(format)?))?,
                    (ScalarType::Int(t), UnaryArithOp::Not, ArithSema::Exact) => {
                        self.temp(t, format!("({})(~{operand})", c_type(t)?))?
                    }
                    (
                        ScalarType::Int(t),
                        UnaryArithOp::Neg,
                        ArithSema::Integer {
                            overflow: Overflow::Undefined,
                        },
                    ) if t.signed && !promotes(t) => {
                        self.temp(t, format!("({})(-{operand})", c_type(t)?))?
                    }
                    (ScalarType::Int(t), UnaryArithOp::Neg, ArithSema::Integer { overflow }) => {
                        let zero = format!("({})0", c_type(t)?);
                        self.overflowing(t, ArithOp::Sub, &zero, &operand, *overflow)?
                    }
                    _ => return Err(format!("{op} with {semantics:?}")),
                }
            }
            ValueKind::FloatClass { test, operand } => {
                let t = t()?;
                let operand = self.int(operand)?;
                let expr = match test {
                    FloatClassTest::Nan => format!("__builtin_isnan({operand})"),
                    FloatClassTest::Infinite => format!("__builtin_isinf({operand}) != 0"),
                    FloatClassTest::Finite => format!("__builtin_isfinite({operand})"),
                    FloatClassTest::Normal => format!("__builtin_isnormal({operand})"),
                    FloatClassTest::Subnormal => {
                        format!("(__builtin_fpclassify(0, 1, 2, 3, 4, {operand}) == 3)")
                    }
                    FloatClassTest::Zero => {
                        format!("(__builtin_fpclassify(0, 1, 2, 3, 4, {operand}) == 4)")
                    }
                    FloatClassTest::Signaling => return Err("signaling nan class".to_owned()),
                    FloatClassTest::SignBit => format!("__builtin_signbit({operand}) != 0"),
                };
                self.temp(t, format!("({})({expr})", c_type(t)?))?
            }
            ValueKind::Compare {
                op, left, right, ..
            } => {
                let t = t()?;
                let left = self.int(left)?;
                let right = self.int(right)?;
                let symbol = compare_symbol(*op);
                self.temp(t, format!("({})({left} {symbol} {right})", c_type(t)?))?
            }
            ValueKind::Store { .. }
            | ValueKind::Update { .. }
            | ValueKind::Read { .. }
            | ValueKind::CompareExchange { .. }
            | ValueKind::Fence { .. } => return Err("atomic access".to_owned()),
            ValueKind::LayoutQuery { .. } => return Err("layout query".to_owned()),
            ValueKind::LabelAddress(id) => {
                self.declaration(&value.ty, "")?;
                format!("&&slate_lift_label_{}", id.0)
            }
            ValueKind::Null => {
                self.declaration(&value.ty, "")?;
                "((void *)0)".to_owned()
            }
            ValueKind::AddressOf(place) => {
                let place = self.place(place)?;
                self.temp_value(&value.ty, format!("&{place}"))?
            }
            ValueKind::ArrayDecay { place, .. } => {
                let place = self.place(place)?;
                self.temp_value(&value.ty, place)?
            }
            ValueKind::FunctionDecay {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
            } => {
                let Some(function) = self.functions.get(id) else {
                    return Err(format!("decay of non-function %{}", id.0));
                };
                self.callees.insert(*id);
                self.temp_value(&value.ty, function.name.clone())?
            }
            ValueKind::FunctionDecay { .. } => return Err("function place".to_owned()),
            ValueKind::PointerOffset {
                pointer,
                amount,
                subtract,
                element,
                overflow,
            } => {
                let pointer = self.int(pointer)?;
                let amount = self.int(amount)?;
                let symbol = if *subtract { "-" } else { "+" };
                let expression = match overflow {
                    Overflow::Undefined => format!("{pointer} {symbol} {amount}"),
                    Overflow::Wrap => {
                        let cast = self.declaration(&value.ty, "")?;
                        let size = self.declaration(element, "")?;
                        format!(
                            "({cast})((uintptr_t){pointer} {symbol} (uintptr_t){amount} * sizeof({size}))"
                        )
                    }
                    Overflow::Trap => return Err("trapping pointer offset".to_owned()),
                };
                self.temp_value(&value.ty, expression)?
            }
            ValueKind::PointerDifference { left, right, .. } => {
                let cast = self.declaration(&value.ty, "")?;
                let left = self.int(left)?;
                let right = self.int(right)?;
                self.temp_value(&value.ty, format!("({cast})({left} - {right})"))?
            }
            ValueKind::Aggregate { .. } => {
                let name = self.declare_value(&value.ty)?;
                self.initialize(&name, value, false)?;
                name
            }
            ValueKind::Call { .. } => return Err("indirect call".to_owned()),
            ValueKind::Seh(_) => return Err("seh".to_owned()),
            ValueKind::CodeUnits(_) => return Err("code units".to_owned()),
            ValueKind::Assert { .. } => return Err("assert".to_owned()),
            ValueKind::Overflow { .. } => return Err("overflow builtin".to_owned()),
            ValueKind::VaArg { .. }
            | ValueKind::VaStart { .. }
            | ValueKind::VaEnd { .. }
            | ValueKind::VaCopy { .. } => return Err("varargs".to_owned()),
            ValueKind::Block(_) | ValueKind::Capture { .. } => return Err("block".to_owned()),
            ValueKind::Lane { .. } | ValueKind::Shuffle { .. } => {
                return Err("vector".to_owned());
            }
            ValueKind::Intrinsic { name, .. } => return Err(format!("intrinsic {name}")),
        }))
    }

    fn call(&mut self, id: BindingId, arguments: &'m [Value]) -> Lift<String> {
        let Some(function) = self.functions.get(&id) else {
            return Err(format!("call to non-function %{}", id.0));
        };
        self.callees.insert(id);
        let arguments = arguments
            .iter()
            .map(|argument| self.int(argument))
            .collect::<Lift<Vec<_>>>()?
            .join(", ");
        Ok(format!("{}({arguments})", function.name))
    }

    fn branch(&mut self, result: &str, value: &'m Value) -> Lift<()> {
        self.indent += 1;
        let value = self.int(value)?;
        self.line(format!("{result} = {value};"));
        self.indent -= 1;
        Ok(())
    }

    fn overflowing(
        &mut self,
        t: IntType,
        op: ArithOp,
        left: &str,
        right: &str,
        overflow: Overflow,
    ) -> Lift<String> {
        let (symbol, builtin) = match op {
            ArithOp::Add => ("+", "add"),
            ArithOp::Sub => ("-", "sub"),
            _ => ("*", "mul"),
        };
        let c = c_type(t)?;
        match overflow {
            Overflow::Wrap if !t.signed && !promotes(t) => {
                self.temp(t, format!("({c})({left} {symbol} {right})"))
            }
            Overflow::Wrap => {
                let wide = unsigned_wide(t)?;
                self.temp(t, format!("({c})(({wide}){left} {symbol} ({wide}){right})"))
            }
            Overflow::Undefined if t.signed && !promotes(t) => {
                self.temp(t, format!("({c})({left} {symbol} {right})"))
            }
            Overflow::Undefined if promotes(t) => {
                let result = self.declare(t)?;
                self.line(format!(
                    "if (__builtin_{builtin}_overflow({left}, {right}, &{result})) __builtin_unreachable();"
                ));
                Ok(result)
            }
            Overflow::Undefined => Err(format!("ub {op} on {c}")),
            Overflow::Trap => {
                let result = self.declare(t)?;
                self.line(format!(
                    "if (__builtin_{builtin}_overflow({left}, {right}, &{result})) __builtin_trap();"
                ));
                Ok(result)
            }
        }
    }

    fn arith(
        &mut self,
        t: IntType,
        op: ArithOp,
        left: &str,
        right: &str,
        semantics: ArithSema,
    ) -> Lift<String> {
        let c = c_type(t)?;
        if promotes(t) {
            match (op, semantics) {
                (ArithOp::Div | ArithOp::Rem, ArithSema::Division { min_by_neg_one, .. }) => {
                    if t.signed && min_by_neg_one.is_some() {
                        let min = -(1_i64 << (t.width - 1));
                        self.line(format!(
                            "if ({left} == {min} && {right} == -1) __builtin_unreachable();"
                        ));
                    }
                    let symbol = if op == ArithOp::Div { "/" } else { "%" };
                    return self.temp(t, format!("({c})({left} {symbol} {right})"));
                }
                (
                    ArithOp::Shl,
                    ArithSema::ShiftLeft {
                        overflow,
                        negative_left,
                        ..
                    },
                ) => {
                    self.line(format!(
                        "if ((uint64_t){right} >= {}) __builtin_unreachable();",
                        t.width
                    ));
                    if t.signed && negative_left.is_some() {
                        self.line(format!("if ({left} < 0) __builtin_unreachable();"));
                    }
                    if overflow != Overflow::Wrap {
                        let low = if t.signed {
                            -(1_i64 << (t.width - 1))
                        } else {
                            0
                        };
                        let high = if t.signed {
                            (1_i64 << (t.width - 1)) - 1
                        } else {
                            (1_i64 << t.width) - 1
                        };
                        let result = self.temp_scalar(
                            ScalarType::Int(IntType {
                                width: 64,
                                signed: true,
                                boolean: false,
                                bit_precise: false,
                            }),
                            format!("(int64_t){left} * (1LL << {right})"),
                        )?;
                        let action = if overflow == Overflow::Trap {
                            "__builtin_trap()"
                        } else {
                            "__builtin_unreachable()"
                        };
                        self.line(format!(
                            "if ({result} < {low} || {result} > {high}) {action};"
                        ));
                        return self.temp(t, format!("({c}){result}"));
                    }
                    return self.temp(t, format!("({c})((uint32_t){left} << {right})"));
                }
                (ArithOp::Shr, ArithSema::ShiftRight { fill, .. }) => {
                    self.line(format!(
                        "if ((uint64_t){right} >= {}) __builtin_unreachable();",
                        t.width
                    ));
                    let input = match fill {
                        ShiftFill::ZeroExtend => unsigned_same(t)?,
                        ShiftFill::SignExtend => c_type(IntType { signed: true, ..t })?,
                    };
                    return self.temp(t, format!("({c})(({input}){left} >> {right})"));
                }
                _ => {}
            }
        }
        let expression = match (op, semantics) {
            (ArithOp::Add | ArithOp::Sub | ArithOp::Mul, ArithSema::Integer { overflow }) => {
                return self.overflowing(t, op, left, right, overflow);
            }
            (
                ArithOp::Div | ArithOp::Rem,
                ArithSema::Division {
                    min_by_neg_one: None,
                    ..
                },
            ) if t.signed => {
                let wide = unsigned_same(t)?;
                if op == ArithOp::Div {
                    format!("{right} == -1 ? ({c})(({wide})0 - ({wide}){left}) : {left} / {right}")
                } else {
                    format!("{right} == -1 ? ({c})0 : {left} % {right}")
                }
            }
            (ArithOp::Div, ArithSema::Division { .. }) => format!("{left} / {right}"),
            (ArithOp::Rem, ArithSema::Division { .. }) => format!("{left} % {right}"),
            (ArithOp::And, ArithSema::Exact) => format!("{left} & {right}"),
            (ArithOp::Or, ArithSema::Exact) => format!("{left} | {right}"),
            (ArithOp::Xor, ArithSema::Exact) => format!("{left} ^ {right}"),
            (
                ArithOp::Shl,
                ArithSema::ShiftLeft {
                    overflow,
                    negative_left,
                    ..
                },
            ) => match (t.signed, overflow, negative_left) {
                (false, Overflow::Wrap, _) | (true, Overflow::Undefined, Some(_)) => {
                    format!("{left} << {right}")
                }
                (true, Overflow::Wrap, None) => {
                    format!("({})({left}) << {right}", unsigned_same(t)?)
                }
                _ => return Err(format!("shl with {semantics:?}")),
            },
            (ArithOp::Shr, ArithSema::ShiftRight { fill, .. }) => match (t.signed, fill) {
                (true, ShiftFill::SignExtend) | (false, ShiftFill::ZeroExtend) => {
                    format!("{left} >> {right}")
                }
                (true, ShiftFill::ZeroExtend) => {
                    format!("({})({left}) >> {right}", unsigned_same(t)?)
                }
                (false, ShiftFill::SignExtend) => {
                    return Err("sign-extending shr on an unsigned type".to_owned());
                }
            },
            _ => return Err(format!("{op} with {semantics:?}")),
        };
        self.temp(t, format!("({c})({expression})"))
    }
}

fn print_result(module: &Module, function: &Function, call: &str) -> Lift<Vec<String>> {
    let name = &function.name;
    let returns = match &function.return_type {
        None | Some(Type::Void) => {
            return Ok(vec![
                format!("{call};"),
                format!("printf(\"@{name}: return void\\n\");"),
            ]);
        }
        Some(t) => scalar_ty(module, t)?,
    };
    let returns = match returns {
        ScalarType::Int(int_ty) => int_ty,
        ScalarType::Float(format) => {
            let ct = c_float_type(format)?;
            let n = float_value_bytes(format);
            let helper = match format {
                FloatType::BF16 => "bf16",
                FloatType::F16 => "f16",
                FloatType::F32 => "f32",
                FloatType::F64 => "f64",
                FloatType::F80 => "f80",
                FloatType::F128 => "f128",
                FloatType::D32 | FloatType::D64 | FloatType::D128 => {
                    return Err(format!("decimal float {format}"));
                }
            };
            return Ok(vec![
                format!("{ct} _fr = {call};"),
                format!("printf(\"@{name}: return {helper} \");"),
                format!("fuzz_print_float(\"{helper}\", &_fr, {n}, _fr != _fr);"),
            ]);
        }
    };
    let label = if returns.boolean {
        "bool".to_owned()
    } else {
        format!(
            "{}{}",
            if returns.signed { 'i' } else { 'u' },
            returns.width
        )
    };
    Ok(match (returns.boolean, returns.width, returns.signed) {
        (true, _, _) => vec![format!(
            "printf(\"@{name}: return {label} %d\\n\", (int){call});"
        )],
        (_, 0..=64, true) => vec![format!(
            "printf(\"@{name}: return {label} %lld\\n\", (long long){call});"
        )],
        (_, 0..=64, false) => vec![format!(
            "printf(\"@{name}: return {label} %llu\\n\", (unsigned long long){call});"
        )],
        (_, 65..=128, signed) => vec![
            format!("printf(\"@{name}: return {label} \");"),
            format!("fuzz_print_128({signed}, (unsigned __int128){call});"),
        ],
        (_, width, signed) if returns.bit_precise => {
            let c = c_type(returns)?;
            let unsigned = unsigned_same(returns)?;
            let mut lines = vec![
                format!("{c} _wide_result = {call};"),
                format!("{unsigned} _wide_magnitude = ({unsigned})_wide_result;"),
                format!("printf(\"@{name}: return {label} \");"),
            ];
            if signed {
                lines.push(
                    "if (_wide_result < 0) { putchar('-'); _wide_magnitude = -_wide_magnitude; }"
                        .to_owned(),
                );
            }
            lines.extend([
                format!("char _wide_digits[{}];", width + 1),
                "unsigned _wide_index = 0;".to_owned(),
                "do { _wide_digits[_wide_index++] = (char)('0' + (int)(_wide_magnitude % 10)); _wide_magnitude /= 10; } while (_wide_magnitude);".to_owned(),
                "while (_wide_index) putchar(_wide_digits[--_wide_index]);".to_owned(),
                "putchar('\\n');".to_owned(),
            ]);
            lines
        }
        (_, width, _) => return Err(format!("{width}-bit result")),
    })
}

const PRINT_128: &str = "static void fuzz_print_128(int is_signed, unsigned __int128 v) {
    char digits[48];
    int i = 47;
    digits[i] = 0;
    if (is_signed && (__int128)v < 0) {
        putchar('-');
        v = -v;
    }
    do {
        digits[--i] = (char)('0' + (int)(v % 10));
        v /= 10;
    } while (v);
    printf(\"%s\\n\", digits + i);
}";

const PRINT_FLOAT: &str =
    "static void fuzz_print_float(const char *tag, const void *ptr, int n, int is_nan) {
    (void)tag;
    if (is_nan) {
        printf(\"nan\\n\");
        return;
    }
    const unsigned char *b = (const unsigned char *)ptr;
    printf(\"0x\");
    for (int i = n - 1; i >= 0; --i) printf(\"%02x\", b[i]);
    putchar('\\n');
}";

struct LiftedFunction<'m> {
    function: &'m Function,
    signature: String,
    text: String,
    callees: HashSet<BindingId>,
    used: HashSet<BindingId>,
    records: HashSet<TypeId>,
}

struct LiftedGlobal {
    declaration: String,
    definition: String,
    pristine: Option<(String, String)>,
    callees: HashSet<BindingId>,
    used: HashSet<BindingId>,
    records: HashSet<TypeId>,
}

fn sorted(ids: &HashSet<BindingId>) -> Vec<BindingId> {
    let mut ids: Vec<BindingId> = ids.iter().copied().collect();
    ids.sort_by_key(|id| id.0);
    ids
}

pub fn lift(module: &Module, entries: Option<&[Entry]>) -> String {
    let functions: HashMap<BindingId, &Function> = module
        .functions
        .iter()
        .map(|function| (function.value.id, &function.value))
        .collect();
    let globals: HashMap<BindingId, &Global> = module
        .globals
        .iter()
        .map(|global| (global.value.variable.id, &global.value))
        .collect();
    let printer = || Printer {
        module,
        records: HashSet::new(),
        functions: &functions,
        globals: &globals,
        used: HashSet::new(),
        names: HashMap::new(),
        lines: Vec::new(),
        indent: 0,
        temps: 0,
        old: Vec::new(),
        loops: Vec::new(),
        targets: Vec::new(),
        switches: Vec::new(),
        evaluation_depth: 0,
        callees: HashSet::new(),
    };
    let mut lifted: Vec<LiftedFunction> = Vec::new();
    let mut skipped: Vec<(String, String)> = Vec::new();
    for function in module.functions.iter().map(|function| &function.value) {
        if function.body.is_none() {
            continue;
        }
        let mut printer = printer();
        match printer.function(function) {
            Ok((signature, text)) => lifted.push(LiftedFunction {
                function,
                signature,
                text,
                callees: printer.callees,
                used: printer.used,
                records: printer.records,
            }),
            Err(reason) => skipped.push((function.name.clone(), reason)),
        }
    }
    let mut lifted_globals: HashMap<BindingId, LiftedGlobal> = HashMap::new();
    let mut failed_globals: HashMap<BindingId, String> = HashMap::new();
    for global in module.globals.iter().map(|global| &global.value) {
        let id = global.variable.id;
        let mut printer = printer();
        match printer.global(global) {
            Ok(global) => {
                lifted_globals.insert(
                    id,
                    LiftedGlobal {
                        callees: printer.callees,
                        used: printer.used,
                        records: printer.records,
                        ..global
                    },
                );
            }
            Err(reason) => {
                failed_globals.insert(id, reason);
            }
        }
    }
    loop {
        let present: HashSet<BindingId> = lifted.iter().map(|f| f.function.id).collect();
        let broken = |callees: &HashSet<BindingId>, used: &HashSet<BindingId>| {
            if let Some(id) = sorted(used)
                .into_iter()
                .find(|id| !lifted_globals.contains_key(id))
            {
                let reason = failed_globals
                    .get(&id)
                    .map(String::as_str)
                    .unwrap_or("not lifted");
                return Some(format!("global {}: {reason}", globals[&id].variable.name));
            }
            (!callees.is_subset(&present)).then(|| "calls a function that is not lifted".to_owned())
        };
        if let Some((id, reason)) = sorted(&lifted_globals.keys().copied().collect())
            .into_iter()
            .find_map(|id| {
                let global = &lifted_globals[&id];
                broken(&global.callees, &global.used).map(|reason| (id, reason))
            })
        {
            lifted_globals.remove(&id);
            failed_globals.insert(id, reason);
            continue;
        }
        let Some((index, reason)) = lifted
            .iter()
            .enumerate()
            .find_map(|(index, f)| broken(&f.callees, &f.used).map(|reason| (index, reason)))
        else {
            break;
        };
        let function = lifted.remove(index).function;
        skipped.push((function.name.clone(), reason));
    }
    let emitted: Vec<&LiftedGlobal> = module
        .globals
        .iter()
        .filter_map(|global| lifted_globals.get(&global.value.variable.id))
        .collect();
    for global in module.globals.iter().map(|global| &global.value) {
        if let Some(reason) = failed_globals.get(&global.variable.id)
            && global.definition
        {
            skipped.push((format!("global {}", global.variable.name), reason.clone()));
        }
    }
    let resets: Vec<&str> = emitted
        .iter()
        .filter_map(|global| global.pristine.as_ref().map(|(_, reset)| reset.as_str()))
        .collect();
    let mut main = Vec::new();
    let mut wide = false;
    let mut floats = false;
    let calls: Vec<(&Function, String, bool)> = match entries {
        Some(entries) => entries
            .iter()
            .filter_map(|entry| {
                let function = lifted
                    .iter()
                    .find(|f| f.function.name == entry.function)?
                    .function;
                let arguments: Lift<Vec<String>> =
                    entry.arguments.iter().map(scalar_literal).collect();
                match arguments {
                    Ok(arguments) => Some((
                        function,
                        format!("{}({})", function.name, arguments.join(", ")),
                        false,
                    )),
                    Err(reason) => {
                        skipped.push((entry.function.clone(), reason));
                        None
                    }
                }
            })
            .collect(),
        None => lifted
            .iter()
            .map(|f| f.function)
            .filter(|function| {
                matches!(&function.parameters, Parameters::Prototype { fixed, .. } if fixed.is_empty())
            })
            .map(|function| (function, format!("{}()", function.name), true))
            .collect(),
    };
    for (function, call, selectable) in calls {
        match print_result(module, function, &call) {
            Ok(mut lines) => {
                if !resets.is_empty() {
                    lines.insert(0, "slate_lift_reset();".to_owned());
                }
                wide |= lines.iter().any(|line| line.contains("fuzz_print_128"));
                floats |= lines.iter().any(|line| line.contains("fuzz_print_float"));
                if selectable {
                    main.push(format!(
                        "    if (!only || !strcmp(only, \"{}\")) {{",
                        function.name
                    ));
                    main.extend(lines.into_iter().map(|line| format!("        {line}")));
                    main.push("    }".to_owned());
                } else {
                    main.extend(lines.into_iter().map(|line| format!("    {line}")));
                }
            }
            Err(reason) => skipped.push((function.name.clone(), reason)),
        }
    }
    let mut out = vec![
        "#include <stdint.h>".to_owned(),
        "#include <stdio.h>".to_owned(),
        "#include <string.h>".to_owned(),
        "#pragma STDC FP_CONTRACT OFF".to_owned(),
        String::new(),
    ];
    out.extend(
        skipped
            .iter()
            .map(|(name, reason)| format!("// @{name}: not lifted: {reason}")),
    );
    if !skipped.is_empty() {
        out.push(String::new());
    }
    let records: HashSet<TypeId> = lifted
        .iter()
        .flat_map(|f| f.records.iter().copied())
        .chain(emitted.iter().flat_map(|g| g.records.iter().copied()))
        .collect();
    out.extend(
        record_declarations(module, &records)
            .unwrap_or_else(|reason| vec![format!("#error lifted C: {reason}")]),
    );
    out.extend(lifted.iter().map(|f| format!("{};", f.signature)));
    if !emitted.is_empty() {
        out.push(String::new());
        out.extend(emitted.iter().map(|g| g.declaration.clone()));
        out.push(String::new());
        for global in &emitted {
            out.push(global.definition.clone());
            if let Some((pristine, _)) = &global.pristine {
                out.push(pristine.clone());
            }
        }
    }
    if !resets.is_empty() {
        out.push(String::new());
        out.push("static void slate_lift_reset(void) {".to_owned());
        out.extend(resets.iter().map(|reset| format!("    {reset}")));
        out.push("}".to_owned());
    }
    for f in &lifted {
        out.push(String::new());
        out.push(f.text.clone());
    }
    if wide {
        out.push(String::new());
        out.push(PRINT_128.to_owned());
    }
    if floats {
        out.push(String::new());
        out.push(PRINT_FLOAT.to_owned());
    }
    out.push(String::new());
    out.push("int main(int argc, char **argv) {".to_owned());
    out.push("    const char *only = argc > 1 ? argv[1] : 0;".to_owned());
    out.push("    (void)only;".to_owned());
    out.extend(main);
    out.push("    return 0;".to_owned());
    out.push("}".to_owned());
    let max_width = out
        .iter()
        .flat_map(|line| line.split("_BitInt(").skip(1))
        .filter_map(|rest| rest.split(')').next()?.parse::<u32>().ok())
        .max()
        .unwrap_or(0);
    if max_width > 128 {
        out.splice(
            0..0,
            [
                format!("#if !defined(__BITINT_MAXWIDTH__) || __BITINT_MAXWIDTH__ < {max_width}"),
                format!("#error lifted C requires _BitInt({max_width}) support"),
                "#endif".to_owned(),
                String::new(),
            ],
        );
    }
    if out
        .iter()
        .any(|line| line.contains("goto *") || line.contains("&&slate_lift_label_"))
    {
        out.splice(
            0..0,
            [
                "#if !defined(__GNUC__) && !defined(__clang__)".to_owned(),
                "#error lifted C requires GNU labels as values support".to_owned(),
                "#endif".to_owned(),
                String::new(),
            ],
        );
    }
    out.join("\n") + "\n"
}
