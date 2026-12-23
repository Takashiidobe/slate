use crate::counted_loops::{for_each_let, plain_local};
use crate::def_use::DefUse;
use crate::identity::Known;
use crate::printf::PrintfFormat;
use foldhash::{HashMap, HashMapExt, HashSet};
use slate_ir::*;
use slate_parser::ast::{MacroExpansionId, NodeId};

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ConstantString {
    pub bytes: Vec<u8>,
    pub readers: Vec<Known>,
    pub only_read_as_string: bool,
}

impl Known {
    pub fn string_arguments(self) -> Option<(&'static [usize], usize)> {
        Some(match self {
            Known::StrLen | Known::Atoi | Known::Atol | Known::Atoll | Known::Atof => (&[0], 1),
            Known::StrNLen => (&[0], 2),
            Known::StrCmp | Known::StrSpn | Known::StrCSpn => (&[0, 1], 2),
            Known::StrNCmp => (&[0, 1], 3),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only these functions read their arguments as strings and nothing else"
            )]
            _ => return None,
        })
    }
}

pub(crate) fn literals(module: &Module) -> HashMap<BindingId, Vec<u8>> {
    module
        .globals
        .iter()
        .filter_map(|global| {
            let variable = &global.value.variable;
            let content = literal_code_units(variable)?;
            let bytes = content
                .iter()
                .map(|unit| u8::try_from(*unit).ok())
                .collect::<Option<Vec<u8>>>()?;
            Some((variable.id, bytes))
        })
        .collect()
}

pub(crate) fn literal_code_units(variable: &slate_ir::Variable) -> Option<&[u32]> {
    let ValueKind::CodeUnits(units) = &variable.initializer.as_ref()?.node.value else {
        return None;
    };
    if !variable.name.starts_with('.')
        || !matches!(
            &variable.ty,
            Type::Array { element, .. }
                if matches!(**element, Type::Numeric(NumericType::Integer { width: 8, .. }))
        )
    {
        return None;
    }
    let (0, content) = units.split_last()? else {
        return None;
    };
    Some(content)
}

fn c_string_global(module: &Module, global: &Global) -> Option<Vec<u8>> {
    let variable = &global.variable;
    let initializer = variable.initializer.as_ref()?;
    if !matches!(global.linkage, Linkage::Internal)
        || !global.definition
        || global.common
        || global.symbol != SymbolAttributes::default()
        || !variable.is_const
        || !matches!(variable.storage, StorageDuration::Static)
        || variable.alignment.is_some()
        || variable.access.atomic
        || variable.name.starts_with('.')
        || module.macro_values.contains_key(&initializer.node.id)
    {
        return None;
    }
    let ValueKind::CodeUnits(units) = &initializer.node.value else {
        return None;
    };
    let types = &module.c_types.types;
    let c = module.c_types.value(initializer)?;
    let (element, _) = types.element(c)?;
    if !matches!(
        types.canonical_kind(element),
        slate_ir::ctype::CTypeKind::Char
    ) {
        return None;
    }
    let (0, content) = units.split_last()? else {
        return None;
    };
    content
        .iter()
        .map(|unit| u8::try_from(*unit).ok().filter(|byte| *byte != 0))
        .collect()
}

pub(crate) fn global_strings(module: &Module) -> HashMap<BindingId, Vec<u8>> {
    module
        .globals
        .iter()
        .filter_map(|global| {
            Some((
                global.value.variable.id,
                c_string_global(module, &global.value)?,
            ))
        })
        .collect()
}

pub(crate) fn analyze_globals(
    module: &Module,
    candidates: &HashMap<BindingId, Vec<u8>>,
    context: &Context,
) -> HashMap<BindingId, ConstantString> {
    if candidates.is_empty() {
        return HashMap::new();
    }
    let mut uses = GlobalUses {
        context,
        candidates,
        depth: 0,
        places: HashMap::new(),
        passed: HashMap::new(),
        calls: Vec::new(),
    };
    for function in &module.functions {
        if let Some(body) = &function.value.body {
            walk_body_with_macros(&mut body.clone(), &module.macro_values, &mut uses);
        }
    }
    for global in &module.globals {
        if let Some(initializer) = &global.value.variable.initializer {
            walk_value_with_macros(&mut initializer.clone(), &module.macro_values, &mut uses);
        }
    }
    let GlobalUses {
        places,
        passed,
        calls,
        ..
    } = uses;
    let qualified: HashSet<BindingId> = candidates
        .keys()
        .copied()
        .filter(|binding| {
            places
                .get(binding)
                .is_some_and(|count| passed.get(binding) == Some(count))
        })
        .collect();
    let lifted = lifted_reads(&calls, &qualified);
    qualified
        .into_iter()
        .map(|binding| {
            let (count, readers) = lifted.get(&binding).cloned().unwrap_or_default();
            (
                binding,
                ConstantString {
                    bytes: candidates[&binding].clone(),
                    readers,
                    only_read_as_string: Some(&count) == places.get(&binding),
                },
            )
        })
        .collect()
}

struct GlobalUses<'a> {
    context: &'a Context<'a>,
    candidates: &'a HashMap<BindingId, Vec<u8>>,
    depth: u32,
    places: HashMap<BindingId, usize>,
    passed: HashMap<BindingId, usize>,
    calls: Vec<(Known, Vec<Argument>)>,
}

impl GlobalUses<'_> {
    fn decayed(&self, value: &Value) -> Option<BindingId> {
        match &value.node.value {
            ValueKind::Copy { operand, .. }
            | ValueKind::Convert {
                kind: ConversionKind::PointerCast,
                operand,
                ..
            } => self.decayed(operand),
            ValueKind::ArrayDecay {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                ..
            } if self.candidates.contains_key(id) => Some(*id),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only a decayed candidate passes its string on"
            )]
            _ => None,
        }
    }

    fn pass(&mut self, value: &Value) {
        if let ValueKind::Conditional {
            then_value,
            else_value,
            ..
        } = &value.node.value
        {
            self.pass(then_value);
            self.pass(else_value);
        } else if let Some(binding) = self.decayed(value) {
            *self.passed.entry(binding).or_default() += 1;
        }
    }

    fn argument(&self, value: &Value) -> Argument {
        argument(self.context, value, &|kind| match kind {
            ValueKind::ArrayDecay {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                ..
            } if self.candidates.contains_key(id) => Some(*id),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only a decayed candidate global is a lifted argument"
            )]
            _ => None,
        })
    }
}

impl Visitor for GlobalUses<'_> {
    fn enter_expansion(&mut self, _expansion: MacroExpansionId) {
        self.depth += 1;
    }

    fn leave_expansion(&mut self, _expansion: MacroExpansionId) {
        self.depth -= 1;
    }

    fn statement(&mut self, statement: &Statement) {
        if self.depth > 0 {
            return;
        }
        if let Some(plan) = self.context.printed_by(statement) {
            self.calls.extend(printed(plan, self.candidates));
        }
        match statement {
            Statement::Let(Variable {
                initializer: Some(value),
                ..
            })
            | Statement::Temporary {
                initializer: Some(value),
                ..
            }
            | Statement::Write { value, .. }
            | Statement::Return(Some(value)) => self.pass(value),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only a stored or returned pointer passes the string on"
            )]
            _ => {}
        }
    }

    fn place_kind(&mut self, kind: &PlaceKind) {
        if let PlaceKind::Binding(id) = kind
            && self.candidates.contains_key(id)
        {
            *self.places.entry(*id).or_default() += 1;
        }
    }

    fn value_kind(&mut self, kind: &ValueKind) {
        if self.depth > 0 {
            return;
        }
        match kind {
            ValueKind::Call {
                callee, arguments, ..
            } => {
                for (index, argument) in arguments.iter().enumerate() {
                    let borrowed = matches!(callee, Callee::Direct(id)
                        if self.context.borrowed_parameters.contains(&(*id, index)));
                    if !borrowed {
                        self.pass(argument);
                    }
                }
                if let Callee::Direct(id) = callee
                    && let Some(&known) = self.context.callees.get(id)
                    && let Some((strings, arity)) = known.string_arguments()
                    && arguments.len() == arity
                {
                    let arguments = strings
                        .iter()
                        .map(|&index| self.argument(&arguments[index]))
                        .collect();
                    self.calls.push((known, arguments));
                }
            }
            ValueKind::Store { value, .. } => self.pass(value),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only calls and stores pass a decayed string on"
            )]
            _ => {}
        }
    }
}

pub(crate) fn known_callees(
    module: &Module,
    identity: impl Fn(BindingId) -> Option<Known>,
    accept: impl Fn(Known) -> bool,
) -> HashMap<BindingId, Known> {
    module
        .functions
        .iter()
        .filter_map(|function| {
            let known = identity(function.value.id)?;
            (function.name.trim_start_matches("__builtin_") == known.symbol() && accept(known))
                .then_some((function.value.id, known))
        })
        .collect()
}

pub(crate) struct Context<'a> {
    pub literals: &'a HashMap<BindingId, Vec<u8>>,
    pub callees: &'a HashMap<BindingId, Known>,
    pub c_strings: &'a HashSet<BindingId>,
    pub c_arrays: &'a HashSet<BindingId>,
    pub string_globals: &'a HashSet<BindingId>,
    pub borrowed_parameters: &'a HashSet<(BindingId, usize)>,
    pub macro_values: &'a MacroValues,
    pub printed: &'a HashMap<NodeId, PrintfFormat>,
}

impl Context<'_> {
    fn printed_by(&self, statement: &Statement) -> Option<&PrintfFormat> {
        match statement {
            Statement::Expression(call) => self.printed.get(&call.node.id),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only an expression statement becomes a print macro"
            )]
            _ => None,
        }
    }
}

fn printed(
    plan: &PrintfFormat,
    candidates: &HashMap<BindingId, Vec<u8>>,
) -> impl Iterator<Item = (Known, Vec<Argument>)> {
    plan.named_strings()
        .into_iter()
        .filter(|binding| candidates.contains_key(binding))
        .map(|binding| (Known::Printf, vec![Argument::Local(binding)]))
}

pub(crate) fn local_strings(
    function: &Function,
    literals: &HashMap<BindingId, Vec<u8>>,
    macro_values: &MacroValues,
) -> HashMap<BindingId, Vec<u8>> {
    let Some(body) = &function.body else {
        return HashMap::new();
    };
    let def_use = DefUse::of(body);
    let mut initializers = HashMap::new();
    for_each_let(body, &mut |variable| {
        if plain_local(variable)
            && matches!(variable.ty, Type::Pointer { .. })
            && let Some(initializer) = &variable.initializer
            && def_use.written_once(variable.id)
        {
            initializers.insert(variable.id, initializer);
        }
    });
    initializers
        .iter()
        .filter_map(|(&binding, initializer)| {
            let bytes = resolve(initializer, literals, macro_values, &initializers, 0)?;
            Some((binding, bytes))
        })
        .collect()
}

pub(crate) fn analyze(
    function: &Function,
    candidates: &HashMap<BindingId, Vec<u8>>,
    context: &Context,
    out: &mut HashMap<BindingId, ConstantString>,
) {
    let Some(body) = function.body.as_ref().filter(|_| !candidates.is_empty()) else {
        return;
    };
    let mut uses = Uses {
        context,
        candidates,
        depth: 0,
        reads: HashMap::new(),
        calls: Vec::new(),
    };
    walk_function_body_with_macros_ref(body, context.macro_values, &mut uses);
    let Uses { reads, calls, .. } = uses;
    let mut viewable: HashSet<BindingId> = candidates.keys().copied().collect();
    loop {
        let lifted = lifted_reads(&calls, &viewable);
        let only_lifted = |binding: &BindingId| {
            lifted
                .get(binding)
                .is_some_and(|(count, _)| Some(count) == reads.get(binding))
        };
        let before = viewable.len();
        viewable.retain(|binding| !candidates[binding].contains(&0) || only_lifted(binding));
        if viewable.len() == before {
            for binding in viewable {
                let Some((_, readers)) = lifted.get(&binding) else {
                    continue;
                };
                out.insert(
                    binding,
                    ConstantString {
                        bytes: candidates[&binding].clone(),
                        readers: readers.clone(),
                        only_read_as_string: only_lifted(&binding),
                    },
                );
            }
            return;
        }
    }
}

fn lifted_reads(
    calls: &[(Known, Vec<Argument>)],
    viewable: &HashSet<BindingId>,
) -> HashMap<BindingId, (usize, Vec<Known>)> {
    let mut lifted: HashMap<BindingId, (usize, Vec<Known>)> = HashMap::new();
    for (known, arguments) in calls {
        let liftable = arguments.iter().all(|argument| match argument {
            Argument::Local(binding) => viewable.contains(binding),
            Argument::Viewed => true,
            Argument::Other => false,
        });
        if !liftable {
            continue;
        }
        for argument in arguments {
            if let Argument::Local(binding) = argument {
                let (count, readers) = lifted.entry(*binding).or_default();
                *count += 1;
                if !readers.contains(known) {
                    readers.push(*known);
                }
            }
        }
    }
    lifted
}

enum Argument {
    Local(BindingId),
    Viewed,
    Other,
}

struct Uses<'a> {
    context: &'a Context<'a>,
    candidates: &'a HashMap<BindingId, Vec<u8>>,
    depth: u32,
    reads: HashMap<BindingId, usize>,
    calls: Vec<(Known, Vec<Argument>)>,
}

fn argument(
    context: &Context,
    value: &Value,
    local: &dyn Fn(&ValueKind) -> Option<BindingId>,
) -> Argument {
    if context.macro_values.contains_key(&value.node.id) {
        return Argument::Other;
    }
    if let Some(binding) = local(&value.node.value) {
        return Argument::Local(binding);
    }
    match &value.node.value {
        ValueKind::Copy { operand, .. }
        | ValueKind::Convert {
            kind: ConversionKind::PointerCast,
            operand,
            ..
        } => argument(context, operand, local),
        ValueKind::ArrayDecay {
            place:
                Place {
                    kind: PlaceKind::Binding(id),
                    ..
                },
            ..
        } if context.literals.contains_key(id)
            || context.c_arrays.contains(id)
            || context.string_globals.contains(id) =>
        {
            Argument::Viewed
        }
        ValueKind::Read {
            place:
                Place {
                    kind: PlaceKind::Binding(id),
                    ..
                },
            ordering: None,
        } if context.c_strings.contains(id) => Argument::Viewed,
        #[expect(
            slate::sensitive_wildcard,
            reason = "only literals, constant-string locals and globals, and C-string parameters have a string view"
        )]
        _ => Argument::Other,
    }
}

impl Uses<'_> {
    fn argument(&self, value: &Value) -> Argument {
        argument(self.context, value, &|kind| match kind {
            ValueKind::Read {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                ordering: None,
            } if self.candidates.contains_key(id) => Some(*id),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only a read of a candidate local is a lifted argument"
            )]
            _ => None,
        })
    }
}

impl ReadVisitor for Uses<'_> {
    fn enter_expansion(&mut self, _expansion: MacroExpansionId) {
        self.depth += 1;
    }

    fn leave_expansion(&mut self, _expansion: MacroExpansionId) {
        self.depth -= 1;
    }

    fn statement(&mut self, statement: &Statement) {
        if self.depth == 0
            && let Some(plan) = self.context.printed_by(statement)
        {
            self.calls.extend(printed(plan, self.candidates));
        }
    }

    fn value(&mut self, value: &Value) {
        match &value.node.value {
            ValueKind::Read {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                ..
            } if self.candidates.contains_key(id) => *self.reads.entry(*id).or_default() += 1,
            ValueKind::Call {
                callee: Callee::Direct(id),
                arguments,
                ..
            } if self.depth == 0
                && let Some(&known) = self.context.callees.get(id)
                && let Some((strings, arity)) = known.string_arguments()
                && arguments.len() == arity =>
            {
                let arguments = strings
                    .iter()
                    .map(|&index| self.argument(&arguments[index]))
                    .collect();
                self.calls.push((known, arguments));
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only reads of candidates and string-reading calls matter"
            )]
            _ => {}
        }
    }
}

fn resolve(
    value: &Value,
    literals: &HashMap<BindingId, Vec<u8>>,
    macro_values: &MacroValues,
    initializers: &HashMap<BindingId, &Value>,
    depth: usize,
) -> Option<Vec<u8>> {
    if depth > 8 || macro_values.contains_key(&value.node.id) {
        return None;
    }
    match &value.node.value {
        ValueKind::Copy { operand, .. }
        | ValueKind::Convert {
            kind: ConversionKind::PointerCast,
            operand,
            ..
        } => resolve(operand, literals, macro_values, initializers, depth),
        ValueKind::ArrayDecay {
            place:
                Place {
                    kind: PlaceKind::Binding(id),
                    ..
                },
            ..
        } => literals.get(id).cloned(),
        ValueKind::Read {
            place:
                Place {
                    kind: PlaceKind::Binding(id),
                    ..
                },
            ordering: None,
        } => resolve(
            initializers.get(id)?,
            literals,
            macro_values,
            initializers,
            depth + 1,
        ),
        _ => None,
    }
}
