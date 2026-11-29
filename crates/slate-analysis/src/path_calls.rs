use crate::identity::Known;
use crate::program::{FunctionEntry, FunctionId, ProgramBinding, ProgramUnit, UnitId};
use foldhash::{HashMap, HashMapExt, HashSet, HashSetExt};
use slate_parser::ast::Span;
use slate_parser::ir::{
    self, FloatType, Function, NumericType, Parameters, Type, TypeDefinition, TypeDefinitionKind,
    TypeId,
};
use std::fmt::Write;

const RUNTIME_SYMBOLS: &[&str] = &["bcmp", "open", "read", "write", "close"];
const PATH_KEYWORDS: &[&str] = &["crate", "self", "Self", "super"];

pub(crate) fn path_callable(
    units: &[ProgramUnit<'_>],
    functions: &[FunctionEntry<'_>],
    resolved: &HashMap<ProgramBinding, FunctionId>,
    exported: &[bool],
) -> Vec<bool> {
    let types = Types::new(units);
    let records = Records::new(units, &types);
    let renamed: HashSet<&str> = units
        .iter()
        .flat_map(|unit| &unit.module.functions)
        .filter_map(|function| Some((function, function.symbol.asm_name.as_deref()?)))
        .flat_map(|(function, symbol)| [function.name.as_str(), symbol])
        .collect();
    let mut callable = vec![true; functions.len()];
    for (unit, ProgramUnit { module, .. }) in (0u32..).map(UnitId).zip(units) {
        for declaration in module.functions.iter().filter(|f| f.body.is_none()) {
            let Some(&FunctionId(id)) = resolved.get(&ProgramBinding {
                unit,
                binding: declaration.value.id,
            }) else {
                continue;
            };
            let id = id as usize;
            let definition = &functions[id];
            callable[id] = callable[id]
                && exported[id]
                && unit != definition.unit
                && keeps_name(&definition.function.value, &renamed)
                && plain_declaration(declaration)
                && records.same_signature(
                    &types,
                    (definition.unit, &definition.function.value),
                    (unit, &declaration.value),
                );
        }
    }
    callable
}

fn keeps_name(definition: &Function, renamed: &HashSet<&str>) -> bool {
    let name = definition.name.as_str();
    name != "main"
        && !renamed.contains(name)
        && !RUNTIME_SYMBOLS.contains(&name)
        && !PATH_KEYWORDS.contains(&name)
        && Known::from_symbol(name).is_none()
}

fn plain_declaration(declaration: &Span<Function>) -> bool {
    let symbol = &declaration.symbol;
    declaration.provenance.system_header.is_none()
        && !symbol.weak
        && symbol.alias.is_none()
        && symbol.weakref.is_none()
        && symbol.ifunc.is_none()
        && symbol.fallback.is_none()
        && declaration
            .abi
            .as_ref()
            .is_none_or(|abi| !abi.has_nontrivial_pass())
}

struct Types<'m> {
    definitions: HashMap<(UnitId, TypeId), &'m TypeDefinition>,
    records: HashMap<(UnitId, TypeId), usize>,
    uniform_f80: bool,
}

impl<'m> Types<'m> {
    fn new(units: &[ProgramUnit<'m>]) -> Self {
        let f80_alignment = |unit: &ProgramUnit<'_>| {
            unit.module
                .target
                .storage_of(Type::Numeric(NumericType::Float(FloatType::F80)))
                .ok()
                .map(|layout| layout.alignment_bytes)
        };
        let uniform_f80 = units
            .windows(2)
            .all(|pair| f80_alignment(&pair[0]) == f80_alignment(&pair[1]));
        let mut definitions = HashMap::new();
        let mut records = HashMap::new();
        for (unit, ProgramUnit { module, .. }) in (0u32..).map(UnitId).zip(units) {
            for definition in &module.types {
                let key = (unit, definition.value.id);
                definitions.insert(key, &definition.value);
                if matches!(definition.kind, TypeDefinitionKind::Record { .. }) {
                    records.insert(key, records.len());
                }
            }
        }
        Self {
            definitions,
            records,
            uniform_f80,
        }
    }

    fn passes_f80(&self, unit: UnitId, ty: &Type) -> bool {
        match ty {
            Type::Numeric(NumericType::Float(FloatType::F80))
            | Type::Complex(NumericType::Float(FloatType::F80)) => true,
            Type::Array { element, .. } => self.passes_f80(unit, element),
            Type::Defined(id) => match self.definitions.get(&(unit, *id)).map(|d| &d.kind) {
                Some(TypeDefinitionKind::Alias(inner)) => self.passes_f80(unit, inner),
                Some(TypeDefinitionKind::Record { fields, .. }) => fields
                    .iter()
                    .flatten()
                    .any(|field| self.passes_f80(unit, &field.value.ty)),
                Some(TypeDefinitionKind::Enum { .. }) | None => false,
            },
            Type::Void
            | Type::Bool
            | Type::Numeric(_)
            | Type::Complex(_)
            | Type::Imaginary(_)
            | Type::FixedPoint(_)
            | Type::Vector { .. }
            | Type::VaList
            | Type::Sizeless(_)
            | Type::Pointer { .. }
            | Type::BlockPointer { .. }
            | Type::VariableArray { .. }
            | Type::Function { .. } => false,
        }
    }

    fn describe(
        &self,
        unit: UnitId,
        ty: &Type,
        out: &mut String,
        refs: &mut Vec<usize>,
    ) -> Option<()> {
        match ty {
            Type::Numeric(NumericType::Float(FloatType::F80))
            | Type::Complex(NumericType::Float(FloatType::F80))
                if !self.uniform_f80 =>
            {
                None
            }
            Type::Imaginary(_)
            | Type::FixedPoint(_)
            | Type::Vector { .. }
            | Type::VaList
            | Type::Sizeless(_)
            | Type::BlockPointer { .. }
            | Type::VariableArray { .. } => None,
            Type::Void | Type::Bool | Type::Numeric(_) | Type::Complex(_) => {
                write!(out, "{ty:?};").ok()
            }
            Type::Defined(id) => match &self.definitions.get(&(unit, *id))?.kind {
                TypeDefinitionKind::Alias(inner)
                | TypeDefinitionKind::Enum {
                    underlying: Some(inner),
                    ..
                } => self.describe(unit, inner, out, refs),
                TypeDefinitionKind::Enum {
                    underlying: None, ..
                } => self.describe(
                    unit,
                    &Type::Numeric(NumericType::integer(32, true)),
                    out,
                    refs,
                ),
                TypeDefinitionKind::Record { .. } => {
                    refs.push(*self.records.get(&(unit, *id))?);
                    out.write_str("record;").ok()
                }
            },
            Type::Pointer {
                pointee,
                is_const,
                access: _,
                space,
            } => {
                write!(out, "pointer {is_const} {space:?} ").ok()?;
                self.describe(unit, pointee, out, refs)
            }
            Type::Array { element, length } => {
                write!(out, "array {length:?} ").ok()?;
                self.describe(unit, element, out, refs)
            }
            Type::Function {
                return_type,
                parameters,
                variadic,
                prototyped,
                convention,
            } => {
                write!(
                    out,
                    "function {} {variadic} {prototyped} {convention:?} ",
                    parameters.len()
                )
                .ok()?;
                for parameter in parameters {
                    self.describe(unit, parameter, out, refs)?;
                }
                self.describe(
                    unit,
                    return_type.as_deref().unwrap_or(&Type::Void),
                    out,
                    refs,
                )
            }
        }
    }

    fn signature(&self, unit: UnitId, function: &Function) -> Option<(String, Vec<usize>)> {
        let Parameters::Prototype {
            fixed,
            variadic: false,
        } = &function.parameters
        else {
            return None;
        };
        if fixed
            .iter()
            .map(|parameter| &parameter.value.ty)
            .chain(&function.return_type)
            .any(|ty| self.passes_f80(unit, ty))
        {
            return None;
        }
        let mut out = String::new();
        let mut refs = Vec::new();
        for parameter in fixed {
            self.describe(unit, &parameter.value.ty, &mut out, &mut refs)?;
        }
        out.push_str("-> ");
        self.describe(
            unit,
            function.return_type.as_ref().unwrap_or(&Type::Void),
            &mut out,
            &mut refs,
        )?;
        Some((out, refs))
    }
}

struct Record<'m> {
    name: Option<&'m str>,
    system: bool,
    opaque: bool,
    shape: Option<(String, Vec<usize>)>,
}

impl<'m> Record<'m> {
    fn new(
        types: &Types<'m>,
        unit: UnitId,
        definition: &'m Span<TypeDefinition>,
        repeated: &HashSet<&str>,
    ) -> Option<Self> {
        let TypeDefinitionKind::Record {
            kind,
            fields,
            layout,
        } = &definition.kind
        else {
            return None;
        };
        let name = definition.name.as_deref();
        let system = definition.provenance.system_header.is_some();
        let fields = fields.as_deref().unwrap_or_default();
        let opaque = layout.is_none() && fields.is_empty();
        let shape = || {
            if name.is_some_and(|name| repeated.contains(name))
                || opaque && name.is_none()
                || layout.is_none() && !opaque
            {
                return None;
            }
            let mut out = String::new();
            let mut refs = Vec::new();
            write!(out, "{kind:?} {name:?} {system} {layout:?} ").ok()?;
            for field in fields {
                let ir::Field {
                    name,
                    ty,
                    is_const: _,
                    access,
                    bit_width,
                } = &field.value;
                write!(out, "{name:?} {access:?} {bit_width:?} ").ok()?;
                types.describe(unit, ty, &mut out, &mut refs)?;
            }
            Some((out, refs))
        };
        Some(Self {
            name,
            system,
            opaque,
            shape: shape(),
        })
    }
}

struct Records {
    class: Vec<usize>,
    shareable: Vec<bool>,
}

impl Records {
    fn new(units: &[ProgramUnit<'_>], types: &Types<'_>) -> Self {
        let mut records = Vec::with_capacity(types.records.len());
        for (unit, ProgramUnit { module, .. }) in (0u32..).map(UnitId).zip(units) {
            let mut seen = HashSet::new();
            let repeated: HashSet<&str> = module
                .types
                .iter()
                .filter(|definition| matches!(definition.kind, TypeDefinitionKind::Record { .. }))
                .filter_map(|definition| definition.name.as_deref())
                .filter(|name| !seen.insert(*name))
                .collect();
            records.extend(
                module
                    .types
                    .iter()
                    .filter_map(|definition| Record::new(types, unit, definition, &repeated)),
            );
        }

        let mut redirect: Vec<usize> = (0..records.len()).collect();
        let mut complete: HashMap<&str, Vec<usize>> = HashMap::new();
        for (id, record) in records.iter().enumerate() {
            if let Some(name) = record.name.filter(|_| !record.opaque) {
                complete.entry(name).or_default().push(id);
            }
        }
        let mut ambiguous = Vec::new();
        for (id, record) in records.iter().enumerate().filter(|(_, r)| r.opaque) {
            let Some(copies) = record.name.and_then(|name| complete.get(name)) else {
                continue;
            };
            if copies
                .iter()
                .all(|&copy| records[copy].shape.is_some() && records[copy].system == record.system)
            {
                redirect[id] = copies[0];
            } else {
                ambiguous.push(id);
            }
        }
        let refined = loop {
            for id in ambiguous.drain(..) {
                redirect[id] = id;
                records[id].shape = None;
            }
            let refined = refine(&records, &redirect);
            ambiguous.extend((0..records.len()).filter(|&id| {
                redirect[id] != id
                    && records[id]
                        .name
                        .and_then(|name| complete.get(name))
                        .is_some_and(|copies| {
                            copies
                                .iter()
                                .any(|&copy| refined[copy] != refined[redirect[id]])
                        })
            }));
            if ambiguous.is_empty() {
                break refined;
            }
        };
        let mut users: Vec<Vec<usize>> = vec![Vec::new(); records.len()];
        let mut shareable: Vec<bool> = records.iter().map(|r| r.shape.is_some()).collect();
        for (id, record) in records.iter().enumerate() {
            if redirect[id] != id {
                users[redirect[id]].push(id);
            }
            for &used in record.shape.iter().flat_map(|(_, refs)| refs) {
                users[redirect[used]].push(id);
            }
        }
        let mut pending: Vec<usize> = (0..records.len()).filter(|&id| !shareable[id]).collect();
        while let Some(id) = pending.pop() {
            for &user in &users[id] {
                if std::mem::replace(&mut shareable[user], false) {
                    pending.push(user);
                }
            }
        }
        Self {
            class: redirect.iter().map(|&id| refined[id]).collect(),
            shareable,
        }
    }

    fn same_signature(
        &self,
        types: &Types<'_>,
        (definition_unit, definition): (UnitId, &Function),
        (declaration_unit, declaration): (UnitId, &Function),
    ) -> bool {
        let (Some((left, left_records)), Some((right, right_records))) = (
            types.signature(definition_unit, definition),
            types.signature(declaration_unit, declaration),
        ) else {
            return false;
        };
        left == right
            && left_records
                .iter()
                .zip(&right_records)
                .all(|(&left, &right)| {
                    self.class[left] == self.class[right]
                        && self.shareable[left]
                        && self.shareable[right]
                })
    }
}

fn refine(records: &[Record<'_>], redirect: &[usize]) -> Vec<usize> {
    let mut shapes: HashMap<&str, usize> = HashMap::new();
    let mut classes: Vec<usize> = records
        .iter()
        .enumerate()
        .map(|(id, record)| match &record.shape {
            Some((shape, _)) => *shapes.entry(shape).or_insert(id),
            None => id,
        })
        .collect();
    let mut count = classes.iter().collect::<HashSet<_>>().len();
    loop {
        let mut table: HashMap<(usize, Vec<usize>), usize> = HashMap::new();
        classes = records
            .iter()
            .enumerate()
            .map(|(id, record)| {
                let refs = record.shape.iter().flat_map(|(_, refs)| refs);
                let key = (
                    classes[id],
                    refs.map(|&used| classes[redirect[used]]).collect(),
                );
                *table.entry(key).or_insert(id)
            })
            .collect();
        if table.len() == count {
            return classes;
        }
        count = table.len();
    }
}
