use crate::branch_init;
use crate::byte_buffers::{self, ArrayAlias};
use crate::c_string_arrays;
use crate::constant_strings::{self, ConstantString};
use crate::counted_loops::{self, CountedLoop};
use crate::def_use::{BindingMutability, DefUse};
use crate::guarded_heap::{self, GuardedHeap, GuardedHeapStatement, HeapElement};
use crate::identity::{FunctionIdentity, identify};
use crate::implicit_return;
use crate::padding;
use crate::pointer::{self, Borrow, HeapStatement, PointerFact};
use crate::printf::{self, PrintfFormat};
use crate::program::{Program, ProgramBinding, UnitId};
use crate::stdarch::{self, StdarchFn, StdarchType};
use crate::stdout::{self, RustPrinting, StreamPrinting};
use crate::sunk_declarations;
use crate::vla_elements;
use foldhash::{HashMap, HashMapExt, HashSet};
use rayon::prelude::*;
use slate_ir::{BindingId, for_each_function_ref};
use slate_parser::ast::NodeId;

#[derive(Debug, Default, Clone, PartialEq, Eq)]
pub struct BindingFacts {
    pub pointer: Option<PointerFact>,
    pub returns: Option<Borrow>,
    pub constant_string: Option<ConstantString>,
    pub array_alias: Option<ArrayAlias>,
    pub c_string_array: bool,
    pub element_accesses_only: bool,
    pub mutability: Option<BindingMutability>,
    pub unreachable_end: bool,
    pub unread_capture: bool,
    pub branch_init: Option<BindingMutability>,
    pub sunk: bool,
    pub assigned_once: bool,
    pub padding_unobserved: bool,
}

#[derive(Debug, Default, Clone, PartialEq, Eq)]
pub struct ValueFacts {
    pub elided_release: bool,
}

#[derive(Debug, Default)]
pub struct Facts {
    bindings: HashMap<ProgramBinding, BindingFacts>,
    block_captures: HashMap<(ProgramBinding, BindingId), BindingMutability>,
    values: HashMap<(UnitId, NodeId), ValueFacts>,
    identities: HashMap<ProgramBinding, FunctionIdentity>,
    stdarch: HashMap<ProgramBinding, &'static StdarchFn>,
    representations: HashMap<ProgramBinding, StdarchType>,
    counted_loops: Vec<HashMap<BindingId, CountedLoop>>,
    range_indices: Vec<HashSet<BindingId>>,
    guarded_heap: Vec<GuardedHeap>,
    printf_formats: Vec<HashMap<NodeId, PrintfFormat>>,
    stdout_flushes: Vec<HashSet<NodeId>>,
    stream_printing: StreamPrinting,
    heap_statements: HashMap<(UnitId, NodeId), HeapStatement>,
}

impl Facts {
    pub fn unit(&self, unit: UnitId) -> UnitFacts<'_> {
        UnitFacts { unit, facts: self }
    }
}

#[derive(Debug, Clone, Copy)]
pub struct UnitFacts<'f> {
    unit: UnitId,
    facts: &'f Facts,
}

impl<'f> UnitFacts<'f> {
    fn key(&self, binding: BindingId) -> ProgramBinding {
        ProgramBinding {
            unit: self.unit,
            binding,
        }
    }

    pub fn binding(&self, binding: BindingId) -> Option<&'f BindingFacts> {
        self.facts.bindings.get(&self.key(binding))
    }

    pub fn block_capture(
        &self,
        function: BindingId,
        capture: BindingId,
    ) -> Option<&'f BindingMutability> {
        self.facts
            .block_captures
            .get(&(self.key(function), capture))
    }

    pub fn value(&self, node: NodeId) -> Option<&'f ValueFacts> {
        self.facts.values.get(&(self.unit, node))
    }

    pub fn counted_loop(&self, statement: BindingId) -> Option<&'f CountedLoop> {
        self.facts
            .counted_loops
            .get(self.unit.0 as usize)
            .and_then(|loops| loops.get(&statement))
    }

    pub fn range_index(&self, binding: BindingId) -> bool {
        self.facts
            .range_indices
            .get(self.unit.0 as usize)
            .is_some_and(|indices| indices.contains(&binding))
    }

    pub fn guarded_heap_statement(&self, statement: NodeId) -> Option<GuardedHeapStatement> {
        self.facts
            .guarded_heap
            .get(self.unit.0 as usize)?
            .statements
            .get(&statement)
            .copied()
    }

    pub fn heap_statement(&self, statement: NodeId) -> Option<HeapStatement> {
        self.facts
            .heap_statements
            .get(&(self.unit, statement))
            .copied()
    }

    pub fn heap_element(&self, pointer: NodeId) -> Option<HeapElement> {
        self.facts
            .guarded_heap
            .get(self.unit.0 as usize)?
            .elements
            .get(&pointer)
            .copied()
    }

    pub fn heap_has_uninitialized_slots(&self, binding: BindingId) -> bool {
        self.facts
            .guarded_heap
            .get(self.unit.0 as usize)
            .is_some_and(|heap| heap.uninitialized.contains(&binding))
    }

    pub fn printf_format(&self, call: NodeId) -> Option<&'f PrintfFormat> {
        self.facts
            .printf_formats
            .get(self.unit.0 as usize)?
            .get(&call)
    }

    pub fn flushes_stdout(&self, statement_value: NodeId) -> bool {
        self.facts
            .stdout_flushes
            .get(self.unit.0 as usize)
            .is_some_and(|flushes| flushes.contains(&statement_value))
    }

    pub fn stream_printing(&self) -> StreamPrinting {
        self.facts.stream_printing
    }

    pub fn identity(&self, function: BindingId) -> FunctionIdentity {
        self.facts
            .identities
            .get(&self.key(function))
            .copied()
            .unwrap_or_default()
    }

    pub fn stdarch(&self, function: BindingId) -> Option<&'static StdarchFn> {
        self.facts.stdarch.get(&self.key(function)).copied()
    }

    pub fn representation(&self, binding: BindingId) -> Option<StdarchType> {
        self.facts.representations.get(&self.key(binding)).copied()
    }
}

pub fn analyze(program: &Program<'_>) -> Facts {
    analyze_linked(program, None)
}

pub fn analyze_linked(program: &Program<'_>, stream_printing: Option<StreamPrinting>) -> Facts {
    let mut identities = HashMap::new();
    let mut stdarch = HashMap::new();
    for (unit, program_unit) in program.units() {
        for function in &program_unit.module.functions {
            if let Some(intrinsic) = stdarch::header_intrinsic(program_unit.module, function) {
                stdarch.insert(
                    ProgramBinding {
                        unit,
                        binding: function.value.id,
                    },
                    intrinsic,
                );
            }
            let identity = identify(function, program_unit.files, program_unit.module.hosted);
            if identity != FunctionIdentity::Unknown {
                identities.insert(
                    ProgramBinding {
                        unit,
                        binding: function.value.id,
                    },
                    identity,
                );
            }
        }
    }
    let units: Vec<_> = program.units().collect();
    let (counted_loops, range_indices): (Vec<_>, Vec<_>) = units
        .par_iter()
        .map(|&(_, program_unit)| {
            let mut loops = HashMap::new();
            let mut indices = HashSet::default();
            for_each_function_ref(program_unit.module, |function, _| {
                counted_loops::analyze(
                    function,
                    &program_unit.module.macro_values,
                    &mut loops,
                    &mut indices,
                );
            });
            (loops, indices)
        })
        .unzip();
    let pointers = pointer::analyze(program, &identities, &counted_loops);
    let unobserved = padding::unobserved_objects(program, &identities);
    let mut bindings: HashMap<ProgramBinding, BindingFacts> = pointers
        .bindings
        .into_iter()
        .map(|(binding, fact)| {
            (
                binding,
                BindingFacts {
                    pointer: Some(fact),
                    ..BindingFacts::default()
                },
            )
        })
        .collect();
    for (function, borrow) in pointers.returns {
        bindings.entry(function).or_default().returns = Some(borrow);
    }
    for binding in unobserved {
        bindings.entry(binding).or_default().padding_unobserved = true;
    }
    let identity = |key| identities.get(&key).copied().unwrap_or_default();
    let flushed: Vec<_> = units
        .par_iter()
        .map(|&(unit, program_unit)| {
            stdout::flushed_statements(program_unit.module, |binding| {
                identity(ProgramBinding { unit, binding })
            })
        })
        .collect();
    let stream_printing = stream_printing.unwrap_or_else(|| {
        let uses: Vec<_> = units
            .iter()
            .zip(&flushed)
            .map(|(&(unit, program_unit), flushed)| {
                stdout::unit_use(
                    program_unit.module,
                    flushed.is_some(),
                    |binding| identity(ProgramBinding { unit, binding }),
                    |binding| stdarch.contains_key(&ProgramBinding { unit, binding }),
                )
            })
            .collect();
        stdout::stream_printing(uses.iter())
    });
    let (representations, unit_results) = rayon::join(
        || stdarch::representation::analyze(program, &stdarch),
        || {
            units
                .par_iter()
                .map(|&(unit, program_unit)| {
                    analyze_unit(
                        program,
                        unit,
                        program_unit,
                        &identities,
                        &counted_loops[unit.0 as usize],
                        &bindings,
                        StreamPrinting {
                            stdout: match flushed[unit.0 as usize] {
                                Some(_) => stream_printing.stdout,
                                None => RustPrinting::Never,
                            },
                            ..stream_printing
                        },
                    )
                })
                .collect::<Vec<_>>()
        },
    );
    let mut block_captures = HashMap::default();
    let mut guarded_heap = Vec::with_capacity(unit_results.len());
    let mut printf_formats = Vec::with_capacity(unit_results.len());
    for result in unit_results {
        guarded_heap.push(result.guarded_heap);
        printf_formats.push(result.printf_formats);
        block_captures.extend(result.block_captures);
        for (binding, local) in result.bindings {
            let entry = bindings
                .entry(ProgramBinding {
                    unit: result.unit,
                    binding,
                })
                .or_default();
            entry.c_string_array |= local.c_string_array;
            if let Some(alias) = local.array_alias {
                entry.array_alias = Some(alias);
            }
            entry.unreachable_end |= local.unreachable_end;
            entry.unread_capture |= local.unread_capture;
            if let Some(mutability) = local.mutability {
                entry.mutability = Some(mutability);
            }
            entry.assigned_once |= local.assigned_once;
            entry.sunk |= local.sunk;
            if let Some(branch_init) = local.branch_init {
                entry.branch_init = Some(branch_init);
            }
            entry.element_accesses_only |= local.element_accesses_only;
            if let Some(constant_string) = local.constant_string {
                entry.constant_string = Some(constant_string);
            }
        }
    }
    let values = pointers
        .elided_releases
        .into_iter()
        .map(|key| {
            (
                key,
                ValueFacts {
                    elided_release: true,
                },
            )
        })
        .collect();
    Facts {
        bindings,
        block_captures,
        values,
        identities,
        representations,
        stdarch,
        counted_loops,
        range_indices,
        guarded_heap,
        printf_formats,
        stdout_flushes: flushed.into_iter().map(Option::unwrap_or_default).collect(),
        stream_printing,
        heap_statements: pointers.heap_statements,
    }
}

struct UnitResult {
    unit: UnitId,
    bindings: HashMap<BindingId, BindingFacts>,
    block_captures: Vec<((ProgramBinding, BindingId), BindingMutability)>,
    guarded_heap: GuardedHeap,
    printf_formats: HashMap<NodeId, PrintfFormat>,
}

fn analyze_unit(
    program: &Program<'_>,
    unit: UnitId,
    program_unit: crate::program::ProgramUnit<'_>,
    identities: &HashMap<ProgramBinding, FunctionIdentity>,
    loops: &HashMap<BindingId, CountedLoop>,
    global_bindings: &HashMap<ProgramBinding, BindingFacts>,
    printing: StreamPrinting,
) -> UnitResult {
    let module = program_unit.module;
    let literals = constant_strings::literals(module);
    let identity = |binding| match identities.get(&ProgramBinding { unit, binding }) {
        Some(FunctionIdentity::Known(known)) => Some(*known),
        _ => None,
    };
    let callees = constant_strings::known_callees(module, identity, |known| {
        known.string_arguments().is_some()
    });
    let buffer_callees = constant_strings::known_callees(module, identity, |known| {
        known.buffer_arguments().is_some()
    });
    let known = constant_strings::known_callees(module, identity, |_| true);
    let printers = module
        .functions
        .iter()
        .filter_map(|function| {
            let binding = function.value.id;
            let identity = *identities.get(&ProgramBinding { unit, binding })?;
            Some((binding, stdout::rust_printer(module, function, identity)?))
        })
        .collect();
    let global_strings = constant_strings::global_strings(module);
    let local_strings: Vec<_> = module
        .functions
        .iter()
        .map(|function| {
            constant_strings::local_strings(&function.value, &literals, &module.macro_values)
        })
        .collect();
    let named_strings = local_strings
        .iter()
        .chain([&global_strings])
        .flatten()
        .map(|(&binding, bytes)| (binding, bytes.clone()))
        .collect();
    let printf_formats = printf::analyze(
        program,
        unit,
        &known,
        &printers,
        &literals,
        &named_strings,
        printing,
    );
    let mut bindings: HashMap<BindingId, BindingFacts> = HashMap::new();
    let mut c_arrays = HashSet::default();
    for function in &module.functions {
        c_string_arrays::analyze(&function.value, &known, &module.macro_values, &mut c_arrays);
    }
    for &binding in &c_arrays {
        bindings.entry(binding).or_default().c_string_array = true;
    }
    let mut aliases = HashMap::new();
    for function in &module.functions {
        byte_buffers::analyze(
            &function.value,
            &buffer_callees,
            &module.macro_values,
            &mut aliases,
        );
    }
    for (binding, alias) in aliases {
        bindings.entry(binding).or_default().array_alias = Some(alias);
    }
    let c_strings: HashSet<BindingId> = global_bindings
        .iter()
        .filter(|(key, facts)| {
            key.unit == unit && facts.pointer.is_some_and(|pointer| pointer.c_string)
        })
        .map(|(key, _)| key.binding)
        .collect();
    let borrowed_parameters: HashSet<(BindingId, usize)> = module
        .functions
        .iter()
        .filter_map(|function| match &function.value.parameters {
            slate_ir::Parameters::Prototype { fixed, .. } => Some((function.value.id, fixed)),
            slate_ir::Parameters::Unprototyped => None,
        })
        .flat_map(|(function, fixed)| {
            fixed
                .iter()
                .enumerate()
                .filter_map(move |(index, parameter)| {
                    global_bindings
                        .get(&ProgramBinding {
                            unit,
                            binding: parameter.value.id,
                        })
                        .and_then(|facts| facts.pointer)
                        .is_some_and(|fact| fact.borrow.is_some())
                        .then_some((function, index))
                })
        })
        .collect();
    let mut strings = constant_strings::analyze_globals(
        module,
        &global_strings,
        &constant_strings::Context {
            literals: &literals,
            callees: &callees,
            c_strings: &c_strings,
            c_arrays: &c_arrays,
            string_globals: &HashSet::default(),
            borrowed_parameters: &borrowed_parameters,
            macro_values: &module.macro_values,
            printed: &printf_formats,
        },
    );
    let string_globals: HashSet<BindingId> = strings.keys().copied().collect();
    let context = constant_strings::Context {
        literals: &literals,
        callees: &callees,
        c_strings: &c_strings,
        c_arrays: &c_arrays,
        string_globals: &string_globals,
        borrowed_parameters: &borrowed_parameters,
        macro_values: &module.macro_values,
        printed: &printf_formats,
    };
    for (function, candidates) in module.functions.iter().zip(&local_strings) {
        constant_strings::analyze(&function.value, candidates, &context, &mut strings);
    }
    let hidden: HashSet<_> = module
        .macro_hidden_arguments
        .values()
        .flatten()
        .copied()
        .collect();
    let mut vlas = HashSet::default();
    let mut guarded_heap = GuardedHeap::default();
    let mut block_captures = Vec::new();
    let types = module
        .types
        .iter()
        .map(|ty| (ty.value.id, &ty.kind))
        .collect();
    for_each_function_ref(module, |function, captures| {
        vla_elements::analyze(function, &module.macro_values, &mut vlas);
        if let Some(captures) = implicit_return::unread_captures(function) {
            bindings.entry(function.id).or_default().unreachable_end = true;
            for capture in captures {
                bindings.entry(capture).or_default().unread_capture = true;
            }
        }
        let Some(uses) = DefUse::for_mutability(function, &types, &module.macro_values) else {
            return;
        };
        guarded_heap::analyze(
            program,
            unit,
            function,
            identities,
            &guarded_heap::HeapInputs {
                hidden: &hidden,
                uses: &uses,
                loops,
            },
            &mut guarded_heap,
        );
        for (binding, mutability) in uses.binding_mutability() {
            let facts = bindings.entry(binding).or_default();
            facts.mutability = Some(mutability);
            facts.assigned_once = uses.assigned_once(binding);
        }
        let mut sunk = HashSet::default();
        sunk_declarations::analyze(function, &uses, &mut sunk);
        for binding in sunk {
            bindings.entry(binding).or_default().sunk = true;
        }
        let mut branch_inits = HashSet::default();
        branch_init::analyze(function, &mut branch_inits);
        for binding in branch_inits {
            bindings.entry(binding).or_default().branch_init =
                Some(uses.mutability_besides_writes(binding, 2));
        }
        let owner = ProgramBinding {
            unit,
            binding: function.id,
        };
        for capture in captures {
            if !capture.by_reference && !hidden.contains(&capture.id) {
                block_captures.push(((owner, capture.id), uses.mutability(capture.id)));
            }
        }
    });
    for binding in vlas.difference(&hidden) {
        bindings.entry(*binding).or_default().element_accesses_only = true;
    }
    for binding in hidden {
        bindings.entry(binding).or_default().mutability = None;
    }
    for (binding, bytes) in strings {
        bindings.entry(binding).or_default().constant_string = Some(bytes);
    }
    UnitResult {
        unit,
        bindings,
        block_captures,
        guarded_heap,
        printf_formats,
    }
}
