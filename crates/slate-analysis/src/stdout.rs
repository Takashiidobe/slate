use std::collections::BTreeSet;

use foldhash::{HashMap, HashSet};
use slate_ir::{self as ir, BindingId, Callee, Linkage, PlaceKind, Statement, Value, ValueKind};
use slate_parser::ast::{NodeId, Span};
use slate_parser::files::Files;

use crate::identity::{FunctionIdentity, Known, identify};
use crate::program::link_name;
use crate::stdarch;

const WRITER_KNOWNS: &[Known] = &[
    Known::Printf,
    Known::FPrintf,
    Known::Puts,
    Known::FPuts,
    Known::FWrite,
];

impl Known {
    pub(crate) fn writes_stdout(self) -> bool {
        WRITER_KNOWNS.contains(&self)
    }
}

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

const LOADER_SYMBOLS: &[&str] = &["dlsym", "dlvsym"];

fn writer_symbol(name: &str) -> bool {
    WRITER_SYMBOLS.contains(&name) || Known::from_symbol(name).is_some_and(Known::writes_stdout)
}

fn is_writer(function: &ir::Function, identity: FunctionIdentity) -> bool {
    match identity {
        FunctionIdentity::Known(known) if known.writes_stdout() => true,
        FunctionIdentity::HeaderInline => writer_symbol(&function.name),
        FunctionIdentity::Known(_) | FunctionIdentity::Unknown => {
            function.body.is_none() && WRITER_SYMBOLS.contains(&function.name.as_str())
        }
    }
}

#[derive(Debug, Clone, Default)]
pub struct StdoutUse {
    prints: bool,
    unflushed: bool,
    has_main: bool,
    defined: BTreeSet<String>,
    external: BTreeSet<String>,
}

pub fn stdout_use(module: &ir::Module, files: &Files) -> StdoutUse {
    let functions: HashMap<BindingId, (FunctionIdentity, bool)> = module
        .functions
        .iter()
        .map(|function| {
            (
                function.value.id,
                (
                    identify(function, files, module.hosted),
                    stdarch::header_intrinsic(module, function).is_some(),
                ),
            )
        })
        .collect();
    let identity = |id| functions[&id].0;
    let flushed = flushed_statements(module, identity).is_some();
    unit_use(module, flushed, identity, |id| functions[&id].1)
}

pub fn c_stdout_pending<'u>(uses: impl Iterator<Item = &'u StdoutUse> + Clone) -> bool {
    if !uses.clone().any(|unit| unit.prints) {
        return false;
    }
    let defined: HashSet<&str> = uses
        .clone()
        .flat_map(|unit| &unit.defined)
        .map(String::as_str)
        .collect();
    !uses.clone().any(|unit| unit.has_main)
        || uses.clone().any(|unit| unit.unflushed)
        || uses
            .flat_map(|unit| &unit.external)
            .any(|name| !defined.contains(name.as_str()))
}

pub(crate) fn unit_use(
    module: &ir::Module,
    flushed: bool,
    identity: impl Fn(BindingId) -> FunctionIdentity,
    is_intrinsic: impl Fn(BindingId) -> bool,
) -> StdoutUse {
    let candidates: HashMap<BindingId, &str> = module
        .functions
        .iter()
        .filter(|function| {
            let id = function.value.id;
            !is_intrinsic(id) && may_print_externally(function, identity(id))
        })
        .map(|function| (function.value.id, link_name(function)))
        .collect();
    let bodies = || {
        module
            .functions
            .iter()
            .filter(|function| function.body.is_some())
    };
    StdoutUse {
        prints: module
            .functions
            .iter()
            .any(|function| identity(function.value.id) == FunctionIdentity::Known(Known::Printf)),
        unflushed: !flushed,
        has_main: bodies().any(|function| function.name == "main"),
        defined: bodies()
            .filter(|function| matches!(function.linkage, Linkage::External))
            .map(|function| link_name(function).to_owned())
            .collect(),
        external: referenced(module, &candidates),
    }
}

fn may_print_externally(function: &Span<ir::Function>, identity: FunctionIdentity) -> bool {
    let name = function.name.as_str();
    if function.provenance.system_header.is_some() {
        return LOADER_SYMBOLS.contains(&name);
    }
    function.body.is_none()
        && function.symbol.alias.is_none()
        && !name.starts_with("__builtin_")
        && !is_writer(function, identity)
        && Known::from_symbol(name).is_none_or(Known::writes_stdout)
}

fn referenced(module: &ir::Module, functions: &HashMap<BindingId, &str>) -> BTreeSet<String> {
    struct References<'f> {
        functions: &'f HashMap<BindingId, &'f str>,
        found: BTreeSet<String>,
    }

    impl References<'_> {
        fn reference(&mut self, id: BindingId) {
            if let Some(name) = self.functions.get(&id) {
                self.found.insert((*name).to_owned());
            }
        }
    }

    impl ir::ReadVisitor for References<'_> {
        fn value(&mut self, value: &Value) {
            if let ValueKind::Call {
                callee: Callee::Direct(id),
                ..
            } = value.node.value
            {
                self.reference(id);
            }
        }

        fn place(&mut self, place: &ir::Place) {
            if let PlaceKind::Binding(id) = place.kind {
                self.reference(id);
            }
        }
    }

    if functions.is_empty() {
        return BTreeSet::new();
    }
    let mut references = References {
        functions,
        found: BTreeSet::new(),
    };
    ir::walk_module_ref(module, &mut references);
    references.found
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
