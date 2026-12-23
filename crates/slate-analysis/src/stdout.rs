use std::collections::BTreeSet;

use foldhash::{HashMap, HashSet};
use slate_ir::target_info::TargetOs;
use slate_ir::{self as ir, BindingId, Callee, Linkage, PlaceKind, Statement, Value, ValueKind};
use slate_parser::ast::{NodeId, Span};
use slate_parser::files::Files;

use crate::identity::{FunctionIdentity, Known, identify};
use crate::nonnegative_integer_constant;
use crate::program::link_name;
use crate::stdarch;

const WRITER_KNOWNS: &[Known] = &[
    Known::Printf,
    Known::FPrintf,
    Known::Puts,
    Known::PutChar,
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

const REBUFFERING_SYMBOLS: &[&str] = &[
    "setvbuf",
    "setbuf",
    "setbuffer",
    "setlinebuf",
    "freopen",
    "freopen64",
    "fwide",
    "fwprintf",
    "vfwprintf",
    "fputwc",
    "putwc",
    "fputws",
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

pub(crate) fn rust_printer(
    module: &ir::Module,
    function: &ir::Function,
    identity: FunctionIdentity,
) -> Option<Known> {
    match identity {
        FunctionIdentity::Known(
            known @ (Known::Printf | Known::FPrintf | Known::Puts | Known::PutChar | Known::FPuts),
        ) => Some(known),
        FunctionIdentity::HeaderInline
            if module.hosted
                && function.name == Known::PutChar.symbol()
                && matches!(function.linkage, Linkage::External) =>
        {
            Some(Known::PutChar)
        }
        FunctionIdentity::HeaderInline
            if module.hosted && module.target.os == TargetOs::Windows =>
        {
            [Known::Printf, Known::FPrintf]
                .into_iter()
                .find(|known| function.name == known.symbol())
        }
        FunctionIdentity::Known(_) | FunctionIdentity::HeaderInline | FunctionIdentity::Unknown => {
            None
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum PrintStream {
    Stdout,
    Stderr,
}

impl PrintStream {
    fn of_symbol(os: TargetOs, name: &str) -> Option<Self> {
        match (os, name) {
            (TargetOs::Linux, "stdout") | (TargetOs::Darwin | TargetOs::FreeBsd, "__stdoutp") => {
                Some(Self::Stdout)
            }
            (TargetOs::Linux, "stderr") | (TargetOs::Darwin | TargetOs::FreeBsd, "__stderrp") => {
                Some(Self::Stderr)
            }
            _ => None,
        }
    }
}

#[derive(Debug, Clone, Default)]
pub(crate) struct PrintStreams {
    globals: HashMap<BindingId, PrintStream>,
    accessor: Option<BindingId>,
}

pub(crate) fn print_streams(module: &ir::Module) -> PrintStreams {
    let globals = module
        .globals
        .iter()
        .filter(|global| !global.definition)
        .filter_map(|global| {
            let variable = &global.variable;
            Some((
                variable.id,
                PrintStream::of_symbol(module.target.os, &variable.name)?,
            ))
        })
        .collect();
    let accessor = module
        .functions
        .iter()
        .find(|function| {
            module.target.os == TargetOs::Windows
                && function.name == "__acrt_iob_func"
                && function.body.is_none()
                && function.provenance.system_header.is_some()
        })
        .map(|function| function.value.id);
    PrintStreams { globals, accessor }
}

pub(crate) fn read_stream(value: &Value, streams: &PrintStreams) -> Option<PrintStream> {
    match &value.node.value {
        ValueKind::Read { place, .. } => match place.kind {
            PlaceKind::Binding(id) => streams.globals.get(&id).copied(),
            _ => None,
        },
        ValueKind::Call {
            callee: Callee::Direct(id),
            arguments,
            ..
        } if streams.accessor == Some(*id) => {
            let [index] = arguments.as_slice() else {
                return None;
            };
            match nonnegative_integer_constant(index)? {
                1 => Some(PrintStream::Stdout),
                2 => Some(PrintStream::Stderr),
                _ => None,
            }
        }
        ValueKind::Copy { operand, .. } | ValueKind::Convert { operand, .. } => {
            read_stream(operand, streams)
        }
        #[expect(
            slate::sensitive_wildcard,
            reason = "only a read of the stream variable names its stream"
        )]
        _ => None,
    }
}

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub enum RustPrinting {
    #[default]
    Never,
    AfterFlush,
    Always,
}

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub struct StreamPrinting {
    pub stdout: RustPrinting,
    pub stderr: RustPrinting,
}

impl StreamPrinting {
    pub fn of(self, stream: PrintStream) -> RustPrinting {
        match stream {
            PrintStream::Stdout => self.stdout,
            PrintStream::Stderr => self.stderr,
        }
    }
}

#[derive(Debug, Clone, Copy, Default)]
struct StreamChanges {
    stdout_replaced: bool,
    stderr_replaced: bool,
    stderr_stored: bool,
    stderr_rebuffered: bool,
    any_rebuffered: bool,
}

impl StreamChanges {
    fn merge(self, other: Self) -> Self {
        Self {
            stdout_replaced: self.stdout_replaced | other.stdout_replaced,
            stderr_replaced: self.stderr_replaced | other.stderr_replaced,
            stderr_stored: self.stderr_stored | other.stderr_stored,
            stderr_rebuffered: self.stderr_rebuffered | other.stderr_rebuffered,
            any_rebuffered: self.any_rebuffered | other.any_rebuffered,
        }
    }
}

fn stream_changes(module: &ir::Module) -> StreamChanges {
    struct Changes<'a> {
        streams: &'a PrintStreams,
        external: &'a HashSet<BindingId>,
        rebuffering: &'a HashSet<BindingId>,
        reads: HashSet<NodeId>,
        places: [usize; 2],
        stream_reads: [usize; 2],
        found: StreamChanges,
    }

    impl ir::ReadVisitor for Changes<'_> {
        fn value(&mut self, value: &Value) {
            match &value.node.value {
                ValueKind::Read { .. } => {
                    if let Some(stream) = read_stream(value, self.streams) {
                        self.stream_reads[stream as usize] += 1;
                        self.found.stderr_stored |=
                            stream == PrintStream::Stderr && !self.reads.contains(&value.node.id);
                    }
                }
                ValueKind::Call {
                    callee: Callee::Direct(id),
                    arguments,
                    ..
                } if self.external.contains(id) => {
                    for argument in arguments {
                        let Some(stream) = read_stream(argument, self.streams) else {
                            continue;
                        };
                        self.found.stderr_rebuffered |=
                            stream == PrintStream::Stderr && self.rebuffering.contains(id);
                        self.reads.insert(unwrapped(argument).node.id);
                    }
                }
                _ => {}
            }
            if let ValueKind::Call {
                callee: Callee::Direct(id),
                ..
            } = &value.node.value
            {
                self.found.any_rebuffered |= self.rebuffering.contains(id);
            }
        }

        fn place(&mut self, place: &ir::Place) {
            if let PlaceKind::Binding(id) = place.kind {
                if let Some(&stream) = self.streams.globals.get(&id) {
                    self.places[stream as usize] += 1;
                }
                self.found.any_rebuffered |= self.rebuffering.contains(&id);
            }
        }
    }

    let defines = |stream| {
        module.globals.iter().any(|global| {
            global.definition
                && matches!(global.linkage, Linkage::External)
                && PrintStream::of_symbol(module.target.os, &global.variable.name) == Some(stream)
        })
    };
    let defined = StreamChanges {
        stdout_replaced: defines(PrintStream::Stdout),
        stderr_replaced: defines(PrintStream::Stderr),
        ..StreamChanges::default()
    };
    let streams = print_streams(module);
    let bodiless = |keep: &dyn Fn(&str) -> bool| -> HashSet<BindingId> {
        module
            .functions
            .iter()
            .filter(|function| {
                function.body.is_none()
                    && function.provenance.system_header.is_some()
                    && keep(&function.name)
            })
            .map(|function| function.value.id)
            .collect()
    };
    let external = bodiless(&|_| true);
    let rebuffering = bodiless(&|name| REBUFFERING_SYMBOLS.contains(&name));
    if streams.globals.is_empty() && rebuffering.is_empty() {
        return defined;
    }
    let mut changes = Changes {
        streams: &streams,
        external: &external,
        rebuffering: &rebuffering,
        reads: HashSet::default(),
        places: [0; 2],
        stream_reads: [0; 2],
        found: defined,
    };
    ir::walk_module_ref(module, &mut changes);
    let written = |stream| changes.places[stream as usize] > changes.stream_reads[stream as usize];
    StreamChanges {
        stdout_replaced: defined.stdout_replaced || written(PrintStream::Stdout),
        stderr_replaced: defined.stderr_replaced || written(PrintStream::Stderr),
        ..changes.found
    }
}

fn unwrapped(value: &Value) -> &Value {
    match &value.node.value {
        ValueKind::Copy { operand, .. } | ValueKind::Convert { operand, .. } => unwrapped(operand),
        #[expect(
            slate::sensitive_wildcard,
            reason = "only copies and conversions wrap a stream argument"
        )]
        _ => value,
    }
}

#[derive(Debug, Clone, Default)]
pub struct StdioUse {
    prints: bool,
    unflushed: bool,
    has_main: bool,
    defined: BTreeSet<String>,
    external: BTreeSet<String>,
    streams: StreamChanges,
}

pub fn stdio_use(module: &ir::Module, files: &Files) -> StdioUse {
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

pub fn stream_printing<'u>(uses: impl Iterator<Item = &'u StdioUse> + Clone) -> StreamPrinting {
    if !uses.clone().any(|unit| unit.prints) {
        return StreamPrinting::default();
    }
    let defined: HashSet<&str> = uses
        .clone()
        .flat_map(|unit| &unit.defined)
        .map(String::as_str)
        .collect();
    let open = !uses.clone().any(|unit| unit.has_main)
        || uses
            .clone()
            .flat_map(|unit| &unit.external)
            .any(|name| !defined.contains(name.as_str()));
    let changes = uses
        .clone()
        .fold(StreamChanges::default(), |changes, unit| {
            changes.merge(unit.streams)
        });
    let printing = |changed, pending| match (changed, pending) {
        (true, _) => RustPrinting::Never,
        (false, true) => RustPrinting::AfterFlush,
        (false, false) => RustPrinting::Always,
    };
    StreamPrinting {
        stdout: printing(
            changes.stdout_replaced,
            open || uses.clone().any(|unit| unit.unflushed),
        ),
        stderr: printing(
            changes.stderr_replaced
                || changes.stderr_rebuffered
                || changes.any_rebuffered && changes.stderr_stored,
            open,
        ),
    }
}

pub(crate) fn unit_use(
    module: &ir::Module,
    flushed: bool,
    identity: impl Fn(BindingId) -> FunctionIdentity,
    is_intrinsic: impl Fn(BindingId) -> bool,
) -> StdioUse {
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
    StdioUse {
        prints: module
            .functions
            .iter()
            .any(|function| rust_printer(module, function, identity(function.value.id)).is_some()),
        streams: stream_changes(module),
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

struct WriterBody<'b, 'w>(&'b mut Writes<'w>);

impl ir::ReadVisitor for WriterBody<'_, '_> {
    fn value(&mut self, value: &Value) {
        self.0.cover(value);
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
    for function in &module.functions {
        if let Some(body) = &function.body
            && writers.contains(&function.value.id)
        {
            ir::walk_function_body_ref(body, &mut WriterBody(&mut writes));
        }
    }
    ir::walk_module_ref(module, &mut writes);
    (!writes.unflushed).then_some(writes.flushed)
}
