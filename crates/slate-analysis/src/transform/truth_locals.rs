use super::PassContext;
use crate::counted_loops::plain_access;
use foldhash::{HashMap, HashSet};
use slate_ir::*;
use slate_parser::ast::MacroExpansionId;

pub(super) fn transform(function: &mut Function, cx: &mut PassContext) {
    let Some(body) = &mut function.body else {
        return;
    };
    let macro_values = &cx.module.macro_values;
    let mut scan = Scan {
        macro_values,
        depth: 0,
        locals: HashMap::default(),
        tainted: HashSet::default(),
    };
    walk_function_body_with_macros(body, macro_values, &mut scan);
    let truth = scan.truth_locals();
    if !truth.is_empty() {
        walk_function_body(body, &mut Retype { truth });
    }
}

#[derive(Default)]
struct Usage {
    places: usize,
    reads: usize,
    writes: usize,
    truth_uses: usize,
    copies: Vec<BindingId>,
    definitions: Vec<Option<Vec<BindingId>>>,
}

impl Usage {
    fn pays(&self, truth: &HashSet<BindingId>) -> bool {
        let truth_uses = self.truth_uses
            + self
                .copies
                .iter()
                .filter(|target| truth.contains(*target))
                .count();
        truth_uses * 2 > self.reads
    }
}

struct Scan<'a> {
    macro_values: &'a MacroValues,
    depth: usize,
    locals: HashMap<BindingId, Usage>,
    tainted: HashSet<BindingId>,
}

impl Scan<'_> {
    fn truth_locals(self) -> HashSet<BindingId> {
        let mut truth: HashSet<BindingId> = self
            .locals
            .iter()
            .filter(|(id, usage)| {
                !self.tainted.contains(*id)
                    && usage.places == usage.reads + usage.writes
                    && usage.definitions.iter().all(Option::is_some)
            })
            .map(|(id, _)| *id)
            .collect();
        loop {
            let dropped: Vec<BindingId> = truth
                .iter()
                .filter(|id| {
                    let usage = &self.locals[*id];
                    !usage.pays(&truth)
                        || usage
                            .definitions
                            .iter()
                            .flatten()
                            .flatten()
                            .any(|source| !truth.contains(source))
                })
                .copied()
                .collect();
            if dropped.is_empty() {
                break;
            }
            for id in dropped {
                truth.remove(&id);
            }
        }
        truth
    }

    fn define(&mut self, id: BindingId, definition: &Value) {
        if self.locals.contains_key(&id)
            && let Some(source) = read_binding(definition)
            && let Some(usage) = self.locals.get_mut(&source)
        {
            usage.copies.push(id);
        }
        if let Some(usage) = self.locals.get_mut(&id) {
            let mut sources = Vec::new();
            let proven = zero_or_one(definition, self.macro_values, &mut sources);
            usage.definitions.push(proven.then_some(sources));
        }
    }
}

fn zero_or_one(value: &Value, macro_values: &MacroValues, sources: &mut Vec<BindingId>) -> bool {
    if macro_values.contains_key(&value.node.id) {
        return false;
    }
    match &value.node.value {
        ValueKind::Constant(number) => constant(number).is_some_and(|n| n <= 1),
        ValueKind::Convert {
            kind: ConversionKind::FromBool,
            ..
        } => true,
        ValueKind::Read {
            place:
                Place {
                    kind: PlaceKind::Binding(source),
                    access,
                    ..
                },
            ordering: None,
        } if plain_access(access) => {
            sources.push(*source);
            true
        }
        ValueKind::Conditional {
            then_value,
            else_value,
            ..
        } => {
            zero_or_one(then_value, macro_values, sources)
                && zero_or_one(else_value, macro_values, sources)
        }
        _ => false,
    }
}

fn constant(number: &Number) -> Option<u8> {
    match number {
        Number::Integer(n) => u8::try_from(n).ok(),
        Number::SignedInteger(n) => u8::try_from(n).ok(),
        _ => None,
    }
}

fn read_binding(value: &Value) -> Option<BindingId> {
    match &value.node.value {
        ValueKind::Read {
            place:
                Place {
                    kind: PlaceKind::Binding(id),
                    access,
                    ..
                },
            ordering: None,
        } if plain_access(access) => Some(*id),
        _ => None,
    }
}

fn is_zero(value: &Value) -> bool {
    matches!(&value.node.value, ValueKind::Constant(number) if constant(number) == Some(0))
}

fn tested_against_zero<'v>(left: &'v Value, right: &'v Value) -> Option<&'v Value> {
    match (is_zero(left), is_zero(right)) {
        (false, true) => Some(left),
        (true, false) => Some(right),
        _ => None,
    }
}

fn nests(statement: &Statement) -> bool {
    matches!(statement, Statement::OmpParallel(_) | Statement::OmpFor(_))
}

impl Visitor for Scan<'_> {
    fn enter_expansion(&mut self, _expansion: MacroExpansionId) {
        self.depth += 1;
    }

    fn leave_expansion(&mut self, _expansion: MacroExpansionId) {
        self.depth -= 1;
    }

    fn enter_value_hole(&mut self, _expansion: MacroExpansionId) {
        self.depth += 1;
    }

    fn leave_value_hole(&mut self, _expansion: MacroExpansionId) {
        self.depth -= 1;
    }

    fn enter_place_hole(&mut self, _expansion: MacroExpansionId, _place: &Place) {
        self.depth += 1;
    }

    fn leave_place_hole(&mut self, _expansion: MacroExpansionId) {
        self.depth -= 1;
    }

    fn statement(&mut self, statement: &Statement) {
        if nests(statement) {
            self.depth += 1;
        }
        match statement {
            Statement::Let(variable)
                if self.depth == 0
                    && variable.storage == StorageDuration::Automatic
                    && matches!(variable.ty, Type::Numeric(NumericType::Integer { .. }))
                    && plain_access(&variable.access)
                    && variable.register.is_none()
                    && variable.cleanup.is_none()
                    && !variable.byref =>
            {
                let mut usage = Usage::default();
                if variable.initializer.is_none() {
                    usage
                        .definitions
                        .push((variable.auto_init == Some(AutoInit::Zero)).then(Vec::new));
                }
                self.locals.insert(variable.id, usage);
                if let Some(initializer) = &variable.initializer {
                    self.define(variable.id, initializer);
                }
            }
            Statement::Write {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        access,
                        ..
                    },
                value,
                ordering: None,
                ..
            } if plain_access(access) => {
                if let Some(usage) = self.locals.get_mut(id) {
                    usage.writes += 1;
                }
                self.define(*id, value);
            }
            _ => {}
        }
    }

    fn rewrite_statement(&mut self, statement: &mut Statement) {
        if nests(statement) {
            self.depth -= 1;
        }
    }

    fn value_kind(&mut self, kind: &ValueKind) {
        match kind {
            ValueKind::Read {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        access,
                        ..
                    },
                ordering: None,
            } if plain_access(access) => {
                if let Some(usage) = self.locals.get_mut(id) {
                    usage.reads += 1;
                }
            }
            ValueKind::Compare {
                op: CompareOp::Eq | CompareOp::Ne,
                left,
                right,
                ..
            } => {
                if let Some(id) = tested_against_zero(left, right).and_then(read_binding)
                    && let Some(usage) = self.locals.get_mut(&id)
                {
                    usage.truth_uses += 1;
                }
            }
            _ => {}
        }
    }

    fn binding(&mut self, binding: BindingId) {
        if let Some(usage) = self.locals.get_mut(&binding) {
            usage.places += 1;
        }
        if self.depth > 0 {
            self.tainted.insert(binding);
        }
    }

    fn capture(&mut self, binding: BindingId, _kind: CaptureKind) {
        self.tainted.insert(binding);
    }
}

struct Retype {
    truth: HashSet<BindingId>,
}

impl Retype {
    fn bool_read(&self, value: &Value) -> Option<()> {
        match &value.node.value {
            ValueKind::Convert {
                kind: ConversionKind::FromBool,
                operand,
                ..
            } if operand.ty == Type::Bool => {
                read_binding(operand).filter(|id| self.truth.contains(id))?;
                Some(())
            }
            _ => None,
        }
    }
}

impl Visitor for Retype {
    fn rewrite_place(&mut self, place: &mut Place) {
        if let PlaceKind::Binding(id) = place.kind
            && self.truth.contains(&id)
        {
            place.ty = Type::Bool;
        }
    }

    fn rewrite_value(&mut self, value: &mut Value) {
        if value.ty != Type::Bool && read_binding(value).is_some_and(|id| self.truth.contains(&id))
        {
            let kind = std::mem::replace(&mut value.node.value, ValueKind::Void);
            let read = Value {
                ty: Type::Bool,
                node: value.node.derive(kind),
            };
            value.node.value = ValueKind::Convert {
                kind: ConversionKind::FromBool,
                operand: Box::new(read),
                reason: ConversionReason::Assign,
                semantics: ConversionSema::Exact,
            };
            return;
        }
        let ValueKind::Compare {
            op: op @ (CompareOp::Eq | CompareOp::Ne),
            left,
            right,
            ..
        } = &mut value.node.value
        else {
            return;
        };
        let op = *op;
        let tested = match (is_zero(left), is_zero(right)) {
            (false, true) => left,
            (true, false) => right,
            _ => return,
        };
        if self.bool_read(tested).is_none() {
            return;
        }
        let ValueKind::Convert { operand, .. } =
            std::mem::replace(&mut tested.node.value, ValueKind::Void)
        else {
            return;
        };
        let read = *operand;
        value.node.value = match op {
            CompareOp::Ne => read.node.value,
            _ => ValueKind::Unary {
                op: UnaryArithOp::Not,
                operand: Box::new(read),
                semantics: ArithSema::Exact,
            },
        };
    }

    fn rewrite_statement(&mut self, statement: &mut Statement) {
        match statement {
            Statement::Let(variable) if self.truth.contains(&variable.id) => {
                variable.ty = Type::Bool;
                if let Some(initializer) = &mut variable.initializer {
                    to_bool(initializer);
                }
            }
            Statement::Write {
                place:
                    Place {
                        kind: PlaceKind::Binding(id),
                        ..
                    },
                value,
                ..
            } if self.truth.contains(id) => to_bool(value),
            _ => {}
        }
    }
}

fn to_bool(value: &mut Value) {
    if matches!(
        value.node.value,
        ValueKind::Convert {
            kind: ConversionKind::FromBool,
            ..
        }
    ) {
        let ValueKind::Convert { operand, .. } =
            std::mem::replace(&mut value.node.value, ValueKind::Void)
        else {
            return;
        };
        *value = *operand;
        return;
    }
    value.ty = Type::Bool;
    match &mut value.node.value {
        ValueKind::Constant(number) => {
            let one = constant(number) == Some(1);
            *number = Number::Bool(one);
        }
        ValueKind::Conditional {
            then_value,
            else_value,
            ..
        } => {
            to_bool(then_value);
            to_bool(else_value);
        }
        _ => {}
    }
}

#[cfg(test)]
#[expect(
    clippy::expect_used,
    clippy::panic,
    reason = "unit tests fail loudly on unexpected fixtures"
)]
mod tests {
    use super::super::{Passes, Slot};
    use slate_ir::parse::parse_module;
    use slate_ir::{Module, Statement, ValueKind};

    fn run_truth_locals(module: &mut Module) {
        Passes::named("truth-locals")
            .expect("pass exists")
            .run(module, Slot::AfterMacroStrip);
    }

    fn base_module(body: &str) -> String {
        format!(
            r#"module {{
    target "x86_64-unknown-linux-gnu" {{
        endian = little;
        pointer [size=8, align=8];
        stack_alignment = 16;
        long_double = f80;
        storage bool [size=1, align=1];
        storage i8, u8 [size=1, align=1];
        storage i16, u16 [size=2, align=2];
        storage i32, u32 [size=4, align=4];
        storage i64, u64 [size=8, align=8];
        storage i128, u128 [size=16, align=16];
        storage bf16 [size=2, align=2];
        storage f16 [size=2, align=2];
        storage f32 [size=4, align=4];
        storage f64 [size=8, align=8];
        storage f80 [size=16, align=16];
        storage f128 [size=16, align=16];
        storage d32 [size=4, align=4];
        storage d64 [size=8, align=8];
        storage d128 [size=16, align=16];
    }}
    atomic_layout = unchanged;
    fn %0 @test(%1 x: u16) -> u16 [linkage=external] [fallthrough=ub_if_used] {{
{body}
    }}
}}"#
        )
    }

    #[test]
    fn plain_i16_local_still_retypes_to_bool() {
        let ir = base_module(
            "        let %2 acc: u16 [storage=automatic];
        let %3 f3: i16 [storage=automatic] = const<i16>(0);
        write<i16>(%3, const<i16>(1));
        write<u16>(%2, from_bool<u16, reason=promotion>(eq<i16>(read<i16>(%3), const<i16>(0))));
        return read<u16>(%2);",
        );
        let mut module = parse_module(&ir).expect("valid IR");
        run_truth_locals(&mut module);
        let printed = module.display(false).to_string();
        assert!(
            printed.contains("let %3 f3: bool [storage=automatic] = const<bool>(false);"),
            "expected plain truth local to retype to bool:\n{printed}"
        );
        assert!(
            printed.contains("write<bool>(%3, const<bool>(true));"),
            "expected plain write to retype to bool:\n{printed}"
        );
        assert!(
            printed.contains("read<bool>(%3)"),
            "expected plain read to retype to bool:\n{printed}"
        );
    }

    #[test]
    fn volatile_or_atomic_write_keeps_local_width() {
        for qual in ["volatile", "atomic=seq_cst"] {
            let ir = base_module(&format!(
                "        let %2 acc: u16 [storage=automatic];
        let %3 f3: i16 [storage=automatic] = const<i16>(0);
        write<i16, {qual}>(%3, const<i16>(0));
        write<u16>(%2, from_bool<u16, reason=promotion>(eq<i16>(read<i16>(%3), const<i16>(0))));
        return read<u16>(%2);"
            ));
            let mut module = parse_module(&ir).expect("valid IR");
            run_truth_locals(&mut module);
            let printed = module.display(false).to_string();
            assert!(
                printed.contains("let %3 f3: i16 [storage=automatic] = const<i16>(0);"),
                "{qual} write narrowed local to bool:\n{printed}"
            );
            assert!(
                printed.contains(&format!("write<i16, {qual}>(%3, const<i16>(0));")),
                "{qual} write changed width:\n{printed}"
            );
        }
    }

    #[test]
    fn volatile_or_atomic_read_keeps_local_width() {
        for qual in ["volatile", "atomic=seq_cst"] {
            let ir = base_module(&format!(
                "        let %2 acc: u16 [storage=automatic];
        let %3 f3: u16 [storage=automatic] = const<u16>(0);
        write<u16>(%2, from_bool<u16, reason=promotion>(eq<u16>(read<u16, {qual}>(%3), const<u16>(0))));
        return const<u16>(0);"
            ));
            let mut module = parse_module(&ir).expect("valid IR");
            run_truth_locals(&mut module);
            let printed = module.display(false).to_string();
            assert!(
                printed.contains("let %3 f3: u16 [storage=automatic] = const<u16>(0);"),
                "{qual} read narrowed local to bool:\n{printed}"
            );
            assert!(
                printed.contains(&format!("read<u16, {qual}>(%3)")),
                "{qual} read changed width:\n{printed}"
            );
        }
    }

    #[test]
    fn atomic_flag_without_ordering_keeps_local_width() {
        let write_ir = base_module(
            "        let %2 acc: u16 [storage=automatic];
        let %3 f3: i16 [storage=automatic] = const<i16>(0);
        write<i16>(%3, const<i16>(0));
        write<u16>(%2, from_bool<u16, reason=promotion>(eq<i16>(read<i16>(%3), const<i16>(0))));
        return read<u16>(%2);",
        );
        let mut module = parse_module(&write_ir).expect("valid IR");
        let body = module.functions[0].value.body.as_mut().expect("body");
        let Statement::Write { place, .. } = &mut body[2].value else {
            panic!("expected write");
        };
        place.access.atomic = true;
        run_truth_locals(&mut module);
        let printed = module.display(false).to_string();
        assert!(
            printed.contains("let %3 f3: i16 [storage=automatic] = const<i16>(0);"),
            "atomic write without ordering narrowed local to bool:\n{printed}"
        );

        let read_ir = base_module(
            "        let %2 acc: u16 [storage=automatic];
        let %3 f3: u16 [storage=automatic] = const<u16>(0);
        write<u16>(%2, from_bool<u16, reason=promotion>(eq<u16>(read<u16>(%3), const<u16>(0))));
        return const<u16>(0);",
        );
        let mut module = parse_module(&read_ir).expect("valid IR");
        let body = module.functions[0].value.body.as_mut().expect("body");
        let Statement::Write { value, .. } = &mut body[2].value else {
            panic!("expected write");
        };
        let ValueKind::Convert { operand, .. } = &mut value.node.value else {
            panic!("expected convert");
        };
        let ValueKind::Compare { left, .. } = &mut operand.node.value else {
            panic!("expected compare");
        };
        let ValueKind::Read { place, .. } = &mut left.node.value else {
            panic!("expected read");
        };
        place.access.atomic = true;
        run_truth_locals(&mut module);
        let printed = module.display(false).to_string();
        assert!(
            printed.contains("let %3 f3: u16 [storage=automatic] = const<u16>(0);"),
            "atomic read without ordering narrowed local to bool:\n{printed}"
        );
    }
}
