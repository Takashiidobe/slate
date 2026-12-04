use foldhash::HashSet;
use slate_parser::ast::NodeId;
use slate_parser::ir::{self, BindingId, Callee, PlaceKind, Statement, Value, ValueKind};

use crate::identity::{FunctionIdentity, Known};

const WRITER_KNOWNS: &[Known] = &[
    Known::Printf,
    Known::FPrintf,
    Known::Puts,
    Known::FPuts,
    Known::FWrite,
];

const WRITER_SYMBOLS: &[&str] = &[
    "putchar",
    "putc",
    "__sputc",
    "fputc",
    "vprintf",
    "vfprintf",
    "putc_unlocked",
    "putchar_unlocked",
    "fputc_unlocked",
    "fputs_unlocked",
    "fwrite_unlocked",
];

fn writer_symbol(name: &str) -> bool {
    WRITER_SYMBOLS.contains(&name)
        || Known::from_symbol(name).is_some_and(|known| WRITER_KNOWNS.contains(&known))
}

fn is_writer(function: &ir::Function, identity: FunctionIdentity) -> bool {
    match identity {
        FunctionIdentity::Known(known) if WRITER_KNOWNS.contains(&known) => true,
        FunctionIdentity::HeaderInline => writer_symbol(&function.name),
        FunctionIdentity::Known(_) | FunctionIdentity::Unknown => {
            function.body.is_none() && WRITER_SYMBOLS.contains(&function.name.as_str())
        }
    }
}

struct Writes<'w> {
    writers: &'w HashSet<BindingId>,
    flushed: HashSet<NodeId>,
    covered: HashSet<NodeId>,
    unflushed: bool,
}

impl Writes<'_> {
    fn cover(&mut self, value: &Value) -> bool {
        match &value.node.value {
            ValueKind::Call {
                callee: Callee::Direct(id),
                ..
            } if self.writers.contains(id) => self.covered.insert(value.node.id),
            ValueKind::Copy { operand, .. } | ValueKind::Convert { operand, .. } => {
                self.cover(operand)
            }
            ValueKind::Store { value, .. } | ValueKind::Sequence { right: value, .. } => {
                self.cover(value)
            }
            ValueKind::Conditional {
                then_value,
                else_value,
                ..
            } => self.cover(then_value) | self.cover(else_value),
            #[expect(
                slate::sensitive_wildcard,
                reason = "only a value that is a writer's result is flushed by its statement"
            )]
            _ => false,
        }
    }
}

impl ir::ReadVisitor for Writes<'_> {
    fn statement(&mut self, statement: &Statement) {
        let (Statement::Expression(value)
        | Statement::Write { value, .. }
        | Statement::Temporary {
            initializer: Some(value),
            ..
        }
        | Statement::Let(ir::Variable {
            initializer: Some(value),
            ..
        })) = statement
        else {
            return;
        };
        if self.cover(value) {
            self.flushed.insert(value.node.id);
        }
    }

    fn value(&mut self, value: &Value) {
        if let ValueKind::Call {
            callee: Callee::Direct(id),
            ..
        } = &value.node.value
            && self.writers.contains(id)
            && !self.covered.contains(&value.node.id)
        {
            self.unflushed = true;
        }
    }

    fn place(&mut self, place: &ir::Place) {
        if let PlaceKind::Binding(id) = place.kind
            && self.writers.contains(&id)
        {
            self.unflushed = true;
        }
    }
}

pub(crate) fn flushed_statements(
    module: &ir::Module,
    identity: impl Fn(BindingId) -> FunctionIdentity,
) -> Option<HashSet<NodeId>> {
    let writers: HashSet<BindingId> = module
        .functions
        .iter()
        .filter(|function| is_writer(&function.value, identity(function.value.id)))
        .map(|function| function.value.id)
        .collect();
    if writers.is_empty() {
        return Some(HashSet::default());
    }
    let mut writes = Writes {
        writers: &writers,
        flushed: HashSet::default(),
        covered: HashSet::default(),
        unflushed: false,
    };
    ir::walk_module_ref(module, &mut writes);
    (!writes.unflushed).then_some(writes.flushed)
}
