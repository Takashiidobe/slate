use super::long_double;
use crate::backend::asm::{self as asm_out, AsmTemplate, Directive};
use crate::backend::engine::{cast_integer, untyped_literal};
use crate::backend::rust_ast::{self as rust, Attr, BinOp, Expr, FnDef, FnParam, Item, Prim, Stmt};
use crate::function_identity::{CallBinding, FunctionIdentity};
use foldhash::{HashMap, HashMapExt, HashSet, HashSetExt};
use slate_analysis::UnitFacts;
use slate_ir::target_info::{TargetFamily, TargetInfo, TargetOs};
use slate_ir::{self as ir, BindingId, Number, PlaceKind, TypeId, ValueKind};
use slate_parser::ast::Span;
use slate_parser::files::Files;
use std::collections::{BTreeMap, BTreeSet};

mod abi_boundary;
mod arithmetic;
mod asm;
mod atomics;
mod auto_init;
mod bfloat16;
mod bitint;
mod blocks;
mod borrows;
mod calls;
mod case_ranges;
mod comment_text;
mod comments;
mod complex;
mod control_flow;
mod dispatch_merge;
mod enumerators;
mod errors;
mod f80;
mod float_fold;
mod functions;
mod globals;
mod heap_buffers;
mod intrinsics;
mod intrinsics_table;
mod libc_calls;
mod libc_symbols;
mod macro_sites;
mod names;
mod nested;
mod openmp;
mod optional;
mod padding;
mod places;
mod pointers;
pub(crate) mod printf;
mod selectany;
mod statements;
mod stdarch;
mod stdio;
mod string_views;
mod structure;
mod sve;
mod sve_table;
mod switch;
mod target_features;
mod types;
mod values;
mod vectors;
mod vla;

pub(crate) use target_features::uses_neon_records;

use arithmetic::*;
use bitint::{bit_count_expr, is_stdc_bit};
use calls::*;
pub use errors::{Barrier, Construct, Context, InvalidIr, Invariant, Site};
use errors::{Failure, variant_name};
use f80::*;
use functions::*;
use globals::*;
use names::*;
use pointers::*;
pub(crate) use stdarch::macro_declarations as stdarch_macro_declarations;
use string_views::LocalString;
use types::*;
use values::*;

type Result<T> = std::result::Result<T, Failure>;

#[derive(Clone)]
struct FunctionName {
    rust: String,
    builtin: Option<String>,
    library: Option<String>,
    codegen_builtin: bool,
    is_extern: bool,
    weak_extern: bool,
    is_unsafe: bool,
    is_variadic: bool,
    exported: bool,
    noreturn: bool,
    identity: FunctionIdentity,
}

fn label_addresses(module: &ir::Module) -> HashSet<BindingId> {
    struct Labels(HashSet<BindingId>);
    impl ir::ReadVisitor for Labels {
        fn value(&mut self, value: &ir::Value) {
            if let ValueKind::LabelAddress(id) = value.node.value {
                self.0.insert(id);
            }
        }
    }
    let mut labels = Labels(HashSet::new());
    ir::walk_module_ref(module, &mut labels);
    labels.0
}

struct Tables<'m> {
    names: HashMap<BindingId, FunctionName>,
    support_functions: HashMap<BindingId, libc_symbols::SupportFunction>,
    support_globals: HashMap<BindingId, &'static crate::libc_catalog::Symbol>,
    intrinsics: HashMap<BindingId, &'static intrinsics_table::IntrinsicSignature>,
    builtin_features: HashMap<BindingId, &'m str>,
    sve_intrinsics: HashMap<BindingId, &'static sve::SveIntrinsic>,
    stdarch: HashMap<BindingId, &'static stdarch::StdarchFn>,
    arch_parameters: HashMap<BindingId, Vec<Option<slate_analysis::stdarch::StdarchType>>>,
    bindings: HashMap<BindingId, String>,
    shadowed: BTreeMap<rust::Ident, rust::Ident>,
    strings: HashMap<BindingId, Vec<u8>>,
    statics: HashSet<BindingId>,
    constant_globals: HashMap<BindingId, &'m ir::Value>,
    asm_names: HashMap<String, BindingId>,
    asm_global_symbols: HashMap<BindingId, String>,
    register_globals: HashMap<BindingId, RegisterGlobal>,
    over_aligned: HashMap<BindingId, AlignWrapper>,
    flexible_globals: HashMap<BindingId, String>,
    address_images: HashSet<BindingId>,
    read_only: HashSet<BindingId>,
    read_only_externs: HashSet<BindingId>,
    sync_wrapped: HashSet<BindingId>,
    indirect_globals: HashSet<BindingId>,
    weak_address_globals: HashSet<BindingId>,
    label_addresses: HashSet<BindingId>,
    target: &'m TargetInfo,
    module: &'m ir::Module,
    facts: UnitFacts<'m>,
    borrowed_parameters: HashMap<BindingId, Vec<Option<ParameterBorrow>>>,
    c_string_parameters: HashMap<BindingId, Vec<bool>>,
    unit_features: Vec<&'static str>,
    zero_init_padding_bits: slate_parser::compiler_options::ZeroInitPaddingBits,
    alloca_layout: ir::AllocaLayout,
    runtime: rust::Runtime,
    rust_layout: TargetInfo,
    metadata: &'m ir::Metadata,
    comments: &'m ir::Comments,
    promote_docs: bool,
    named_c_types: bool,
    covers_windows: bool,
    c_types: &'m ir::CTypeTable,
    macros: &'m slate_parser::ast::MacroInvocations,
    macro_hidden_arguments: &'m HashMap<slate_parser::ast::MacroExpansionId, Vec<BindingId>>,
    macro_written_casts: &'m HashMap<slate_parser::ast::NodeId, ir::WrittenCast>,
    macro_values: &'m ir::MacroValues,
    macro_place_reads: HashMap<slate_parser::ast::NodeId, Vec<slate_parser::ast::MacroExpansionId>>,
    unit: &'m str,
    odr_symbols: &'m BTreeMap<String, String>,
    module_entry: bool,
    types: HashMap<TypeId, &'m Span<ir::TypeDefinition>>,
    record_names: HashMap<TypeId, String>,
    stdio: stdio::StdioBindings,
    nested: HashMap<BindingId, &'m ir::NestedFunction>,
    abi_functions: HashMap<BindingId, &'m ir::Function>,
    enumerators: HashMap<enumerators::EnumeratorKey, enumerators::NamedEnumerator>,
}

#[derive(Default)]
struct Dependencies {
    vec_ext: bool,
    alloca: bool,
    blocks: bool,
    block_items: Vec<Item>,
    block_serial: u32,
    nested_functions: Vec<Item>,
    rounding: bool,
    x86_interrupt: bool,
    vectorcall: bool,
    win64_va: bool,
    darwin_arm64_va: bool,
    sysv_va: bool,
    i386_va: bool,
    arm_va: bool,
    aapcs_va: bool,
    builtin_setjmp: bool,
    atomic_volatile: bool,
    asm_unwind: bool,
    long_const_eval: bool,
    known_panics: bool,
    runtime_symbols: bool,
    null_deref: bool,
    named_asm_labels: bool,
    huge_stack: bool,
    asm_goto_with_outputs: bool,
    arm_neon_asm: bool,
    asm_strings: BTreeMap<String, Item>,
    string_statics: HashSet<BindingId>,
    libatomic: bool,
    libgomp: bool,
    slate_vector: bool,
    slate_vector_ops: bool,
    long_double: bool,
    complex_long_double: bool,
    f16: bool,
    f128: bool,
    libgcc: bool,
    simd: bool,
    sve: bool,
    feature_gates: BTreeSet<rust::Feature>,
    intrinsics: BTreeMap<String, rust::ExternFnDecl>,
    bridges: BTreeMap<String, rust::ExternFnDecl>,
    align_wrappers: BTreeSet<u32>,
    atomic_wrappers: BTreeSet<u32>,
    large_array_wrapper: bool,
    sync_wrapper: bool,
    records: BTreeMap<u32, Record>,
    erased_fields: BTreeSet<(u32, usize)>,
    zero_used: BTreeSet<u32>,
    zero_children: BTreeMap<u32, Vec<u32>>,
    flexible_records: Vec<Item>,
    image_aliases: Vec<Item>,
    compound_literals: Vec<Item>,
    address_taken: BTreeSet<String>,
    taken_functions: HashSet<BindingId>,
    emitted_comments: HashSet<slate_parser::ast::NodeId>,
    emitted_detached: HashSet<usize>,
    macro_expansions_seen: HashSet<slate_parser::ast::MacroExpansionId>,
    macro_outcomes: Vec<rust::MacroOutcome>,
    macro_templates: BTreeMap<String, Item>,
    native_entries: BTreeMap<String, rust::ExternFnDecl>,
    long_double_exports: BTreeMap<String, String>,
    bit_units: Vec<Item>,
    bit_unit_impls: Vec<Item>,
    named_prims: BTreeMap<&'static str, Prim>,
    stdio_layout_used: bool,
    weak_addresses: std::cell::RefCell<HashSet<BindingId>>,
    enumerators: BTreeSet<(u32, u32)>,
}

enum Record {
    Building,
    Built(rust::RecordDef),
    Failed(Failure),
}

struct FunctionLowerer<'a, 'm> {
    tables: &'a Tables<'m>,
    dependencies: &'a mut Dependencies,
    temps: u32,
    locals: std::cell::RefCell<HashMap<BindingId, u32>>,
    owner: String,
    hoisted: Vec<Stmt>,
    dispatch_bindings: HashSet<BindingId>,
    dispatch_plain: HashMap<BindingId, (String, rust::Type)>,
    tail_mentions: HashSet<BindingId>,
    dispatch_vlas: HashSet<BindingId>,
    aligned_locals: HashSet<BindingId>,
    register_locals: HashSet<BindingId>,
    direct_continues: HashSet<BindingId>,
    element_reads: HashMap<slate_parser::ast::NodeId, String>,
    sunk_lets: HashMap<BindingId, (String, rust::Type, ir::Type)>,
    range_lets: HashMap<BindingId, (String, rust::Type, ir::Type)>,
    zeroed_lets: HashMap<String, structure::ZeroedLet>,
    macro_sites: Vec<macro_sites::MacroSite>,
    negated_macro_conditions: HashSet<slate_parser::ast::NodeId>,
    macro_template_check: bool,
    remaining_wraps: HashMap<slate_parser::ast::NodeId, usize>,
    inlined_expansions: HashSet<slate_parser::ast::MacroExpansionId>,
    written_cast_operand: Option<slate_parser::ast::NodeId>,
    discarded_call: Option<slate_parser::ast::NodeId>,
    arch_operands: HashSet<slate_parser::ast::NodeId>,
    arch_raw: HashSet<slate_parser::ast::NodeId>,
    old_value: Option<Expr>,
    declaring: std::cell::Cell<Option<(BindingId, bool)>>,
    after_declaration: Option<Stmt>,
    uses_alloca: bool,
    in_static_initializer: bool,
    padding_unobserved: bool,
    address_image_fill: bool,
    target_features: Vec<&'static str>,
    function_target: Vec<ir::TargetFeature>,
    shared_pointers: HashMap<BindingId, String>,
    captured: HashSet<BindingId>,
    byref: HashSet<BindingId>,
    byref_slots: HashSet<BindingId>,
    pending: Vec<Stmt>,
    dispatching: bool,
    dispatch_params: Vec<rust::FnParam>,
    switch_lets: HashSet<BindingId>,
    unborrowed: HashSet<BindingId>,
    reassigned_borrows: HashSet<BindingId>,
    returns: Option<slate_analysis::Borrow>,
    returns_arch: Option<slate_analysis::stdarch::StdarchType>,
    return_stand_in: Option<(abi_boundary::StandIn, rust::Type)>,
    lifted_call: Option<slate_parser::ast::NodeId>,
    present: HashSet<BindingId>,
    views: HashMap<BindingId, (BindingId, ir::Value, ir::Value)>,
    array_aliases: HashMap<BindingId, ir::Value>,
    erased_copy: Option<(*const ir::Place, String)>,
    asm_captures: Option<asm::Captures>,
    const_layout: bool,
}

impl FunctionLowerer<'_, '_> {
    fn binding_requires_mut(&self, id: BindingId) -> bool {
        self.requires_mut(
            self.tables
                .facts
                .binding(id)
                .and_then(|facts| facts.mutability.as_ref()),
        )
    }

    fn requires_mut(&self, fact: Option<&slate_analysis::BindingMutability>) -> bool {
        fact.is_none_or(|fact| {
            fact.required
                || fact.arguments.iter().any(|argument| {
                    self.tables
                        .parameter_borrow(argument.callee, argument.index)
                        .is_none_or(|borrow| borrow.mutable)
                        || (!argument.array
                            && self
                                .tables
                                .parameter_length(argument.callee, argument.index)
                                .is_some())
                })
        })
    }

    fn next_temp(&mut self) -> String {
        let index = self.temps;
        self.temps += 1;
        format!("__t{index}")
    }

    fn binding_name(&self, id: BindingId) -> String {
        self.tables
            .bindings
            .get(&id)
            .cloned()
            .unwrap_or_else(|| format!("__v{}", self.local_index(id)))
    }

    fn local_index(&self, id: BindingId) -> u32 {
        let mut locals = self.locals.borrow_mut();
        let next = locals.len() as u32;
        *locals.entry(id).or_insert(next)
    }
}

#[derive(Debug, Default, Clone)]
pub struct LowerOptions {
    pub export_symbols: bool,
    pub explicit_docs_only: bool,
    pub imported_commons: BTreeSet<String>,
    pub unit: String,
    pub named_c_types: bool,
    pub covers_windows: bool,
    pub odr_symbols: BTreeMap<String, String>,
    pub module_entry: bool,
}

pub struct Lowered {
    pub program: rust::Program,
    pub barriers: Vec<Barrier>,
    pub address_taken: HashSet<BindingId>,
}

pub fn lower(
    module: &ir::Module,
    files: &Files,
    options: &LowerOptions,
    facts: UnitFacts<'_>,
) -> std::result::Result<Lowered, InvalidIr> {
    let mut lowerer = ModuleLowerer::new(module, files, options, facts, true)?;
    lowerer.declare()?;
    lowerer.lower_bodies()?;
    if lowerer.dependencies.stdio_layout_used {
        lowerer = ModuleLowerer::new(module, files, options, facts, false)?;
        lowerer.declare()?;
        lowerer.lower_bodies()?;
        return Ok(lowerer.assemble());
    }
    let unreachable = lowerer.unreachable_stdio_helpers();
    if !unreachable.is_empty() {
        lowerer = ModuleLowerer::new(module, files, options, facts, true)?;
        lowerer.tables.stdio.unreachable = unreachable;
        lowerer.declare()?;
        lowerer.lower_bodies()?;
    }
    Ok(lowerer.assemble())
}

fn asm_name_entries<'m>(
    module: &'m ir::Module,
    options: &LowerOptions,
    statics: &[&'m ir::Global],
) -> Vec<(&'m String, BindingId, bool)> {
    let functions = module
        .functions
        .iter()
        .filter(|function| function.body.is_some() && !function.semantics.inline_only)
        .map(|function| {
            let name = function.symbol.asm_name.as_ref().unwrap_or(&function.name);
            let exported_elsewhere = exports_symbol(options, module, function)
                && functions::runtime_symbol(name.trim_start_matches('\u{1}'), module.target.os)
                    .is_some();
            (name, function.value.id, exported_elsewhere)
        });
    let elf_aliases = elf_alias_target(&module.target);
    let globals = statics
        .iter()
        .filter(|global| {
            global.definition
                && !matches!(global.variable.storage, ir::StorageDuration::Thread)
                && !(global.common && options.imported_commons.contains(&global.variable.name))
        })
        .map(|global| {
            let exported_elsewhere = elf_aliases
                && (options.export_symbols || global.symbol.include)
                && matches!(global.linkage, ir::Linkage::External)
                && alias_target(module, global).is_some_and(|target| {
                    statics
                        .iter()
                        .any(|candidate| candidate.variable.id == target.variable.id)
                });
            (
                global
                    .symbol
                    .asm_name
                    .as_ref()
                    .unwrap_or(&global.variable.name),
                global.variable.id,
                exported_elsewhere,
            )
        });
    functions.chain(globals).collect()
}

fn constant_globals<'m>(statics: &[&'m ir::Global]) -> HashMap<BindingId, &'m ir::Value> {
    struct Bindings(Vec<BindingId>);
    impl ir::ReadVisitor for Bindings {
        fn binding(&mut self, binding: BindingId) {
            self.0.push(binding);
        }
    }
    let readable = |variable: &ir::Variable| {
        variable.constexpr
            || (variable.is_const && !variable.access.volatile && !variable.access.atomic)
    };
    let candidates: HashSet<BindingId> = statics
        .iter()
        .map(|global| &global.variable)
        .filter(|variable| readable(variable) && variable.initializer.is_some())
        .map(|variable| variable.id)
        .collect();
    let mut constants = HashMap::new();
    for global in statics {
        let variable = &global.variable;
        let Some(initializer) = variable.initializer.as_ref() else {
            continue;
        };
        if !candidates.contains(&variable.id) {
            continue;
        }
        let mut read = Bindings(Vec::new());
        ir::walk_value_ref(initializer, &mut read);
        if read
            .0
            .iter()
            .all(|id| !candidates.contains(id) || constants.contains_key(id))
        {
            constants.insert(variable.id, initializer);
        }
    }
    constants
}

fn asm_names(entries: &[(&String, BindingId, bool)]) -> HashMap<String, BindingId> {
    let mut names = HashMap::new();
    let mut ambiguous = HashSet::new();
    for &(name, id, exported_elsewhere) in entries {
        if exported_elsewhere || names.insert(name.clone(), id).is_some() {
            ambiguous.insert(name.clone());
        }
    }
    names.retain(|name, _| !ambiguous.contains(name));
    names
}

fn asm_global_symbols(
    entries: &[(&String, BindingId, bool)],
    target: &TargetInfo,
) -> HashMap<BindingId, String> {
    let prefix = match (target.os, target.family) {
        (TargetOs::Darwin, _) | (TargetOs::Windows, TargetFamily::X86) => "_",
        _ => "",
    };
    entries
        .iter()
        .filter(|(_, _, exported_elsewhere)| *exported_elsewhere)
        .map(|&(name, id, _)| {
            let symbol = match name.strip_prefix('\u{1}') {
                Some(verbatim) => verbatim.to_string(),
                None => format!("{prefix}{name}"),
            };
            (id, symbol)
        })
        .collect()
}

fn elf_alias_target(target: &slate_ir::target_info::TargetInfo) -> bool {
    matches!(
        target.os,
        slate_ir::target_info::TargetOs::Linux
            | slate_ir::target_info::TargetOs::Android
            | slate_ir::target_info::TargetOs::FreeBsd
    )
}

type ParameterBorrow = (slate_analysis::Borrow, Option<slate_analysis::Length>);

impl Tables<'_> {
    fn borrow_of(&self, binding: BindingId) -> Option<slate_analysis::Borrow> {
        self.facts
            .binding(binding)
            .and_then(|facts| facts.pointer)
            .and_then(|fact| fact.borrow)
    }

    fn representation(&self, binding: BindingId) -> Option<slate_analysis::stdarch::StdarchType> {
        self.facts.representation(binding)
    }

    fn arch_parameter(
        &self,
        function: BindingId,
        index: usize,
    ) -> Option<slate_analysis::stdarch::StdarchType> {
        *self.arch_parameters.get(&function)?.get(index)?
    }

    fn return_borrow(&self, function: BindingId) -> Option<slate_analysis::Borrow> {
        self.facts.binding(function).and_then(|facts| facts.returns)
    }

    fn elided_release(&self, call: slate_parser::ast::NodeId) -> bool {
        self.facts
            .value(call)
            .is_some_and(|facts| facts.elided_release)
    }

    fn owner_of(&self, binding: BindingId) -> Option<slate_analysis::Owner> {
        self.facts
            .binding(binding)
            .and_then(|facts| facts.pointer)
            .and_then(|fact| fact.owner)
    }

    fn c_string_array_of(&self, binding: BindingId) -> bool {
        self.facts
            .binding(binding)
            .is_some_and(|facts| facts.c_string_array)
    }

    fn array_alias_of(&self, binding: BindingId) -> Option<slate_analysis::ArrayAlias> {
        self.facts.binding(binding)?.array_alias
    }

    fn constant_string_of(&self, binding: BindingId) -> Option<&slate_analysis::ConstantString> {
        self.facts.binding(binding)?.constant_string.as_ref()
    }

    fn c_string_of(&self, binding: BindingId) -> bool {
        self.facts
            .binding(binding)
            .and_then(|facts| facts.pointer)
            .is_some_and(|fact| fact.c_string)
    }

    fn parameter_c_string(&self, function: BindingId, index: usize) -> bool {
        self.c_string_parameters
            .get(&function)
            .and_then(|parameters| parameters.get(index))
            .copied()
            .unwrap_or(false)
    }

    fn parameter_borrow(
        &self,
        function: BindingId,
        index: usize,
    ) -> Option<slate_analysis::Borrow> {
        self.borrowed_parameters
            .get(&function)
            .and_then(|borrows| borrows.get(index).copied().flatten())
            .map(|(borrow, _)| borrow)
    }

    fn parameter_length(&self, function: BindingId, index: usize) -> Option<usize> {
        self.borrowed_parameters
            .get(&function)
            .and_then(|borrows| borrows.get(index).copied().flatten())
            .and_then(|(_, length)| length)
            .map(|length| length.parameter)
    }

    fn length_parameter(
        &self,
        function: BindingId,
        index: usize,
    ) -> Option<(usize, slate_analysis::Length)> {
        self.borrowed_parameters.get(&function).and_then(|borrows| {
            borrows.iter().enumerate().find_map(|(pointer, borrow)| {
                let length = (*borrow)?.1?;
                (length.parameter == index).then_some((pointer, length))
            })
        })
    }
}

pub fn program_entry(module: &ir::Module, function: &ir::Function) -> bool {
    module.hosted && function.name == "main"
}

pub fn exports_symbol(
    options: &LowerOptions,
    module: &ir::Module,
    function: &ir::Function,
) -> bool {
    let freestanding_main = !module.hosted && function.name == "main";
    (options.export_symbols || function.symbol.include || freestanding_main)
        && matches!(function.linkage, ir::Linkage::External)
        && !function.semantics.inline_only
        && (!function.semantics.discardable || options.odr_symbols.contains_key(&function.name))
        && !program_entry(module, function)
}

pub(crate) fn function_rust_name(module: &ir::Module, function: &ir::Function) -> String {
    if program_entry(module, function) {
        "__slate_main".into()
    } else {
        path_keyword_free(&function.name)
    }
}

pub fn describe_types(message: &str, module: &ir::Module) -> String {
    let mut out = String::with_capacity(message.len());
    let mut rest = message;
    while let Some(start) = rest.find("@type") {
        let digits = rest[start + 5..]
            .find(|c: char| !c.is_ascii_digit())
            .unwrap_or(rest.len() - start - 5);
        let end = start + 5 + digits;
        out.push_str(&rest[..end]);
        let definition = rest[start + 5..end].parse::<u32>().ok().and_then(|id| {
            module
                .types
                .iter()
                .find(|definition| definition.value.id.0 == id)
        });
        if let Some(definition) = definition {
            let kind = match &definition.kind {
                ir::TypeDefinitionKind::Alias(_) => "typedef",
                ir::TypeDefinitionKind::Record {
                    kind: ir::RecordKind::Struct,
                    ..
                } => "struct",
                ir::TypeDefinitionKind::Record {
                    kind: ir::RecordKind::Union,
                    ..
                } => "union",
                ir::TypeDefinitionKind::Enum { .. } => "enum",
            };
            out.push_str(&format!(
                "({kind} {})",
                definition.name.as_deref().unwrap_or("<anonymous>")
            ));
        }
        rest = &rest[end..];
    }
    out.push_str(rest);
    out
}

struct ModuleLowerer<'m> {
    module: &'m ir::Module,
    options: &'m LowerOptions,
    tables: Tables<'m>,
    dependencies: Dependencies,
    items: Vec<Item>,
    externs: Vec<rust::ExternDecl>,
    convention_externs: BTreeMap<rust::Abi, Vec<rust::ExternDecl>>,
    weak_address_decls: Vec<(BindingId, rust::ExternDecl, Item)>,
    barriers: Vec<Barrier>,
}

impl<'m> ModuleLowerer<'m> {
    fn lower_ifunc(&mut self, function: &ir::Function) -> Result<()> {
        let (Some(resolver), Some(symbol)) = (
            function.symbol.ifunc.as_ref(),
            functions::ifunc_symbol(function),
        ) else {
            return Ok(());
        };
        if !matches!(
            self.tables.target.os,
            slate_ir::target_info::TargetOs::Linux
                | slate_ir::target_info::TargetOs::Android
                | slate_ir::target_info::TargetOs::FreeBsd
        ) {
            return Err(Construct::Function {
                name: function.name.clone(),
                detail: "ifunc needs an ELF target".into(),
            }
            .into());
        }
        let resolver = self
            .module
            .functions
            .iter()
            .find(|candidate| candidate.name == *resolver && candidate.body.is_some())
            .and_then(|candidate| self.tables.names.get(&candidate.value.id))
            .ok_or_else(|| Construct::Function {
                name: function.name.clone(),
                detail: format!("ifunc resolver `{resolver}` is not defined here"),
            })?;
        let hidden = !matches!(
            (&function.linkage, &function.symbol.visibility),
            (
                ir::Linkage::External,
                None | Some(ir::Visibility::Default | ir::Visibility::Protected)
            )
        );
        let mut template = AsmTemplate::new().with(Directive::Globl(symbol.as_str().into()));
        if hidden {
            template.push(Directive::Hidden(symbol.as_str().into()));
        }
        template
            .push(Directive::Type {
                symbol: symbol.as_str().into(),
                ty: asm_out::directive::SymbolType::IndirectFunction,
            })
            .push(Directive::Set {
                symbol: symbol.as_str().into(),
                value: asm_out::Operand::new(0).into(),
            });
        self.items.push(Item::GlobalAsm(rust::InlineAsm {
            template,
            operands: vec![rust::AsmOperand::Sym(Expr::var(
                resolver.rust.as_str().into(),
            ))],
            options: Vec::new(),
            kind: rust::AsmKind::Global,
        }));
        Ok(())
    }

    fn elf_aliases(&self) -> bool {
        elf_alias_target(self.tables.target)
    }

    fn lower_function_alias(&mut self, function: &ir::Function) {
        if function.body.is_some()
            || function.symbol.alias.is_none()
            || !exports_symbol(self.options, self.module, function)
            || !self.elf_aliases()
        {
            return;
        }
        let Some(target) = self
            .tables
            .names
            .get(&function.id)
            .filter(|name| !name.is_extern)
        else {
            return;
        };
        let target = target.rust.clone();
        self.push_alias(&function.name, &function.symbol, &target);
    }

    fn lower_global_alias(&mut self, global: &ir::Global) {
        let exported = (self.options.export_symbols || global.symbol.include)
            && matches!(global.linkage, ir::Linkage::External);
        if !exported || !self.elf_aliases() {
            return;
        }
        let Some(target) = alias_target(self.module, global)
            .filter(|target| self.tables.statics.contains(&target.variable.id))
        else {
            return;
        };
        let target = binding_name(target.variable.id, &self.tables.bindings);
        self.push_alias(&global.variable.name, &global.symbol, &target);
    }

    fn push_alias(&mut self, name: &str, attributes: &ir::SymbolAttributes, target: &str) {
        let symbol = attributes
            .asm_name
            .clone()
            .unwrap_or_else(|| name.to_owned());
        let mut template = AsmTemplate::new().with(if attributes.weak {
            Directive::Weak(symbol.as_str().into())
        } else {
            Directive::Globl(symbol.as_str().into())
        });
        match attributes.visibility {
            Some(ir::Visibility::Hidden | ir::Visibility::Internal) => {
                template.push(Directive::Hidden(symbol.as_str().into()));
            }
            Some(ir::Visibility::Protected) => {
                template.push(Directive::Protected(symbol.as_str().into()));
            }
            Some(ir::Visibility::Default) | None => {}
        }
        template.push(Directive::Set {
            symbol: symbol.into(),
            value: asm_out::Operand::new(0).into(),
        });
        self.items.push(Item::GlobalAsm(rust::InlineAsm {
            template,
            operands: vec![rust::AsmOperand::Sym(Expr::var(target.into()))],
            options: Vec::new(),
            kind: rust::AsmKind::Global,
        }));
    }

    fn lower_init_hooks(&mut self, function: &ir::Function) -> Result<()> {
        use slate_ir::target_info::TargetOs;
        let os = self.tables.target.os;
        let hooks = [
            (function.semantics.constructor, "init"),
            (function.semantics.destructor, "fini"),
        ];
        for (priority, kind) in hooks {
            let Some(priority) = priority else {
                continue;
            };
            let section = match (os, kind) {
                (TargetOs::Linux | TargetOs::Android | TargetOs::FreeBsd, _) => {
                    if priority == 65535 {
                        format!(".{kind}_array")
                    } else {
                        format!(".{kind}_array.{priority:05}")
                    }
                }
                (TargetOs::Darwin, "init") => "__DATA,__mod_init_func".into(),
                (TargetOs::Darwin, _) => "__DATA,__mod_term_func".into(),
                (TargetOs::Windows, "init") => ".CRT$XCU".into(),
                (TargetOs::Windows, _) => {
                    return Err(Construct::Function {
                        name: function.name.clone(),
                        detail: "destructor needs an ELF or Mach-O target".into(),
                    }
                    .into());
                }
            };
            let target = self.tables.names[&function.id].rust.clone();
            let wrapper = format!("__slate_{kind}_{target}");
            self.items.push(Item::Fn(FnDef {
                comments: Vec::new(),
                attrs: Vec::new(),
                vis: rust::Visibility::Private,
                unsafe_: false,
                abi: Some(rust::Abi::CUnwind),
                name: wrapper.clone(),
                params: Vec::new(),
                ret: None,
                noreturn: false,
                body: vec![Stmt::Expr(Expr::Call {
                    func: Box::new(Expr::var(target.as_str().into())),
                    args: Vec::new(),
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                })],
                ret_spelling: Default::default(),
            }));
            self.items.push(Item::Static {
                comments: Vec::new(),
                attrs: vec![
                    Attr::Allow(vec![rust::Lint::NonUpperCaseGlobals]),
                    Attr::Used(rust::UsedKind::Compiler),
                    Attr::LinkSection(section),
                ],
                vis: rust::Visibility::Private,
                mutable: false,
                name: format!("__SLATE_{}_{target}", kind.to_uppercase()),
                ty: rust::Type::FnPtr {
                    abi: rust::Abi::CUnwind,
                    params: Vec::new(),
                    ret: Box::new(rust::Type::Unit),
                },
                init: Expr::Call {
                    func: Box::new(Expr::var("Some".into())),
                    args: vec![Expr::var(wrapper.as_str().into())],
                    binding: CallBinding::Generated,
                    unsafe_: rust::Unsafe(false),
                },
            });
        }
        Ok(())
    }

    fn new(
        module: &'m ir::Module,
        files: &Files,
        options: &'m LowerOptions,
        facts: UnitFacts<'m>,
        stdio_bindings: bool,
    ) -> std::result::Result<Self, InvalidIr> {
        let mut barriers = Vec::new();
        let mut strings = HashMap::new();
        let mut statics = Vec::new();
        let mut register_globals = HashMap::new();
        for global in &module.globals {
            match register_global(global, &module.target) {
                Some(Ok(register)) => {
                    register_globals.insert(global.variable.id, register);
                    continue;
                }
                Some(Err(error)) => {
                    barriers.push(error.into_public(None, Site::of(global))?);
                    continue;
                }
                None => {}
            }
            match lower_string_global(global) {
                Some(Ok(bytes)) => {
                    strings.insert(global.variable.id, bytes);
                }
                Some(Err(error)) => barriers.push(error.into_public(None, Site::of(global))?),
                None => statics.push(&global.value),
            }
        }
        let unit_features = target_features::unit_target_features(&module.target);
        let mut names: HashMap<_, _> = module
            .functions
            .iter()
            .map(|function| {
                (
                    function.value.id,
                    FunctionName {
                        rust: function_rust_name(module, function),
                        builtin: module.metadata.get(&function.id).and_then(|entries| {
                            entries.iter().find_map(|(key, value)| {
                                (key == "c_builtin").then(|| value.clone())
                            })
                        }),
                        library: module.metadata.get(&function.id).and_then(|entries| {
                            entries.iter().find_map(|(key, value)| {
                                (key == "c_builtin_library").then(|| value.clone())
                            })
                        }),
                        codegen_builtin: module
                            .metadata
                            .get(&function.id)
                            .is_some_and(|entries| codegen_builtin(entries)),
                        is_extern: function.body.is_none(),
                        weak_extern: function.body.is_none() && function.symbol.weak,
                        is_unsafe: function.body.is_none()
                            || !unit_features.is_empty()
                            || !function.semantics.target.is_empty()
                            || matches!(
                                function.parameters,
                                ir::Parameters::Prototype { variadic: true, .. }
                            ),
                        is_variadic: lowered_variadic(function),
                        exported: function.body.is_some()
                            && exports_symbol(options, module, function),
                        noreturn: function.semantics.noreturn,
                        identity: facts.identity(function.value.id),
                    },
                )
            })
            .collect();
        name_overload_sets(module, &mut names);
        let defined: HashMap<&str, BindingId> = module
            .functions
            .iter()
            .filter(|function| function.body.is_some())
            .map(|function| (function.name.as_str(), function.value.id))
            .collect();
        for function in &module.functions {
            let target = function
                .symbol
                .alias
                .as_deref()
                .or(function.symbol.weakref.as_deref());
            if function.body.is_some() {
                continue;
            }
            if let Some(name) = target
                .and_then(|target| defined.get(target))
                .and_then(|id| names.get(id))
                .cloned()
            {
                names.insert(function.value.id, name);
            }
        }
        let mut nested = HashMap::new();
        let mut taken: HashSet<String> = names.values().map(|name| name.rust.clone()).collect();
        for function in &module.functions {
            let Some(body) = &function.value.body else {
                continue;
            };
            let mut found = Vec::new();
            nested::collect_nested_functions(body, &mut found);
            for inner in found {
                let variadic = matches!(
                    inner.function.parameters,
                    ir::Parameters::Prototype { variadic: true, .. }
                );
                let rust = unique_name(
                    format!("{}__{}", owner_name(&function.name), inner.function.name),
                    &mut taken,
                );
                names.insert(
                    inner.function.id,
                    FunctionName {
                        rust,
                        builtin: None,
                        library: None,
                        codegen_builtin: false,
                        is_extern: false,
                        weak_extern: false,
                        is_unsafe: variadic || !unit_features.is_empty(),
                        is_variadic: variadic,
                        exported: false,
                        noreturn: inner.function.semantics.noreturn,
                        identity: FunctionIdentity::Unknown,
                    },
                );
                nested.insert(inner.function.id, inner);
            }
        }
        let asm_entries = asm_name_entries(module, options, &statics);
        let mut bindings =
            global_names(module, files, names.values().map(|name| name.rust.as_str()));
        let global_binding_names: HashSet<String> = bindings.values().cloned().collect();
        let named_enumerators = enumerators::named_enumerators(
            module,
            &global_binding_names
                .iter()
                .cloned()
                .chain(taken.iter().cloned())
                .collect(),
        );
        let static_names: HashSet<_> = statics
            .iter()
            .map(|global| bindings[&global.variable.id].clone())
            .chain(named_enumerators.values().map(|named| named.name.clone()))
            .collect();
        let mut shadowed = BTreeMap::new();
        for function in &module.functions {
            let mut next = 0;
            let mut taken = global_binding_names.clone();
            if let ir::Parameters::Prototype { fixed, .. } = &function.value.parameters {
                for (index, parameter) in fixed.iter().enumerate() {
                    if function.value.body.is_none() {
                        bindings.insert(parameter.value.id, format!("arg{index}"));
                    } else if let Some(name) = parameter.value.name.as_deref() {
                        let name = local_binding_name(name, &mut next, &static_names);
                        taken.insert(name.clone());
                        bindings.insert(parameter.value.id, name);
                    }
                }
            }
            if let Some(body) = &function.value.body {
                let mut locals = LocalNames {
                    bindings: &mut bindings,
                    reserved: &static_names,
                    next: &mut next,
                    order: Vec::new(),
                };
                for_each_named_scope(body, |statements, _| locals.collect(statements));
                locals.uniquify(taken, &mut shadowed);
            }
        }
        let borrowed_parameters = module
            .functions
            .iter()
            .filter_map(|function| {
                let ir::Parameters::Prototype { fixed, .. } = &function.value.parameters else {
                    return None;
                };
                let borrows: Vec<_> = fixed
                    .iter()
                    .map(|parameter| {
                        facts
                            .binding(parameter.value.id)
                            .and_then(|facts| facts.pointer)
                            .and_then(|fact| Some((fact.borrow?, fact.length)))
                    })
                    .collect();
                borrows
                    .iter()
                    .any(Option::is_some)
                    .then_some((function.value.id, borrows))
            })
            .collect();
        let c_string_parameters = module
            .functions
            .iter()
            .filter_map(|function| {
                let ir::Parameters::Prototype { fixed, .. } = &function.value.parameters else {
                    return None;
                };
                let lifted: Vec<bool> = fixed
                    .iter()
                    .map(|parameter| {
                        facts
                            .binding(parameter.value.id)
                            .and_then(|facts| facts.pointer)
                            .is_some_and(|fact| fact.c_string)
                    })
                    .collect();
                lifted
                    .contains(&true)
                    .then_some((function.value.id, lifted))
            })
            .collect();
        let mut tables = Tables {
            module,
            facts,
            borrowed_parameters,
            c_string_parameters,
            support_functions: HashMap::new(),
            support_globals: HashMap::new(),
            names,
            intrinsics: module
                .functions
                .iter()
                .filter_map(|function| {
                    Some((
                        function.value.id,
                        intrinsics::builtin_intrinsic(module, function)?,
                    ))
                })
                .collect(),
            builtin_features: module
                .functions
                .iter()
                .filter_map(|function| {
                    let (_, features) = module
                        .metadata
                        .get(&function.id)?
                        .iter()
                        .find(|(key, _)| key == "c_builtin_features")?;
                    Some((function.value.id, features.as_str()))
                })
                .collect(),
            sve_intrinsics: module
                .functions
                .iter()
                .filter_map(|function| {
                    Some((function.value.id, sve::builtin_sve(module, function)?))
                })
                .collect(),
            stdarch: module
                .functions
                .iter()
                .filter_map(|function| Some((function.value.id, facts.stdarch(function.value.id)?)))
                .collect(),
            arch_parameters: module
                .functions
                .iter()
                .filter_map(|function| {
                    let arch: Vec<_> = types::fixed_parameters(&function.parameters)
                        .iter()
                        .map(|parameter| facts.representation(parameter.value.id))
                        .collect();
                    arch.iter()
                        .any(Option::is_some)
                        .then_some((function.value.id, arch))
                })
                .collect(),
            bindings,
            shadowed,
            strings,
            statics: statics.iter().map(|global| global.variable.id).collect(),
            constant_globals: constant_globals(&statics),
            asm_names: asm_names(&asm_entries),
            asm_global_symbols: asm_global_symbols(&asm_entries, &module.target),
            register_globals,
            over_aligned: HashMap::new(),
            flexible_globals: HashMap::new(),
            address_images: HashSet::new(),
            read_only: HashSet::new(),
            read_only_externs: HashSet::new(),
            sync_wrapped: HashSet::new(),
            indirect_globals: statics
                .iter()
                .filter(|global| {
                    !global.definition && global.symbol.weak
                        || dll_import_symbol(global, &module.target).is_some()
                })
                .map(|global| global.variable.id)
                .collect(),
            label_addresses: label_addresses(module),
            weak_address_globals: statics
                .iter()
                .filter(|global| {
                    !global.definition
                        && global.symbol.weak
                        && !matches!(global.variable.storage, ir::StorageDuration::Thread)
                        && matches!(
                            module.target.os,
                            slate_ir::target_info::TargetOs::Linux
                                | slate_ir::target_info::TargetOs::Android
                                | slate_ir::target_info::TargetOs::FreeBsd
                        )
                })
                .map(|global| global.variable.id)
                .collect(),
            target: &module.target,
            unit_features,
            zero_init_padding_bits: module.zero_init_padding_bits,
            alloca_layout: module.alloca,
            runtime: rust::Runtime::for_module(module),
            rust_layout: TargetInfo::for_triple(&module.target.triple)
                .unwrap_or_else(|_| module.target.clone()),
            metadata: &module.metadata,
            comments: &module.comments,
            promote_docs: !options.explicit_docs_only,
            named_c_types: options.named_c_types,
            covers_windows: options.covers_windows
                || module.target.os == slate_ir::target_info::TargetOs::Windows,
            c_types: &module.c_types,
            macros: &module.macros,
            macro_hidden_arguments: &module.macro_hidden_arguments,
            macro_written_casts: &module.macro_written_casts,
            macro_values: &module.macro_values,
            macro_place_reads: macro_sites::macro_place_reads(module),
            unit: &options.unit,
            odr_symbols: &options.odr_symbols,
            module_entry: options.module_entry,
            types: module
                .types
                .iter()
                .map(|definition| (definition.value.id, definition))
                .collect(),
            record_names: record_names(module, files),
            stdio: Default::default(),
            nested,
            abi_functions: module
                .functions
                .iter()
                .filter(|function| function.value.abi.is_some())
                .map(|function| (function.value.id, &function.value))
                .collect(),
            enumerators: named_enumerators,
        };
        tables.over_aligned = statics
            .iter()
            .filter(|global| {
                global.definition
                    && !global.symbol.selectany
                    && !global.variable.name.starts_with('.')
                    && tables.constant_string_of(global.variable.id).is_none()
            })
            .filter_map(|global| {
                Some((
                    global.variable.id,
                    tables.over_alignment_for(
                        &global.variable.ty,
                        global.variable.alignment,
                        global.variable.access.atomic,
                    )?,
                ))
            })
            .collect();
        tables.flexible_globals = statics
            .iter()
            .filter(|global| global.definition && tables.flexible_member(global).is_some())
            .filter_map(|global| {
                let ir::Type::Defined(id) = tables.resolve_type(&global.variable.ty) else {
                    return None;
                };
                Some((global.variable.id, tables.record_names.get(id)?.clone()))
            })
            .collect();
        tables.address_images = statics
            .iter()
            .filter(|global| {
                global.definition
                    && !global.symbol.selectany
                    && global.variable.initializer.as_ref().is_some_and(|value| {
                        tables.is_constant_initializer(value)
                            && (tables.holds_address_integer(value)
                                || tables.holds_integer_function_pointer(value))
                    })
            })
            .map(|global| global.variable.id)
            .collect();
        tables.read_only = statics
            .iter()
            .filter(|global| {
                let variable = &global.variable;
                global.definition
                    && variable.is_const
                    && !global.common
                    && !global.symbol.selectany
                    && !variable.access.atomic
                    && matches!(variable.storage, ir::StorageDuration::Static)
                    && !tables.address_images.contains(&variable.id)
                    && !tables.flexible_globals.contains_key(&variable.id)
            })
            .map(|global| global.variable.id)
            .collect();
        tables.read_only_externs = statics
            .iter()
            .filter(|global| {
                let variable = &global.variable;
                !global.definition
                    && variable.is_const
                    && !global.common
                    && !global.symbol.weak
                    && !variable.access.atomic
                    && matches!(variable.storage, ir::StorageDuration::Static)
            })
            .map(|global| global.variable.id)
            .collect();
        tables.sync_wrapped = statics
            .iter()
            .filter(|global| {
                tables.read_only.contains(&global.variable.id)
                    && !tables.over_aligned.contains_key(&global.variable.id)
                    && !tables.is_sync(&global.variable.ty)
            })
            .map(|global| global.variable.id)
            .collect();
        if stdio_bindings {
            tables.bind_stdio(module);
        }
        tables.bind_libc_symbols(module);
        Ok(Self {
            module,
            options,
            tables,
            dependencies: Dependencies::default(),
            items: Vec::new(),
            externs: Vec::new(),
            convention_externs: BTreeMap::new(),
            weak_address_decls: Vec::new(),
            barriers,
        })
    }

    fn lowerer(&mut self) -> FunctionLowerer<'_, 'm> {
        FunctionLowerer::new(&self.tables, &mut self.dependencies)
    }

    fn declare(&mut self) -> std::result::Result<(), InvalidIr> {
        let module = self.module;
        for global in &module.globals {
            if !self.tables.statics.contains(&global.variable.id)
                || alias_target(module, global).is_some()
                || self.tables.stdio.android_streams == Some(global.variable.id)
                || self.tables.stdio.unreachable.contains(&global.variable.id)
            {
                continue;
            }
            if self.declare_support_global(global.variable.id) {
                continue;
            }
            let name = binding_name(global.variable.id, &self.tables.bindings);
            let imported = global.common
                && self
                    .options
                    .imported_commons
                    .contains(&global.variable.name);
            let weak_definition = global.definition && global.symbol.weak;
            let exported =
                (self.options.export_symbols || global.symbol.include || weak_definition)
                    && matches!(global.linkage, ir::Linkage::External);
            let thread_local: Vec<Attr> =
                matches!(global.variable.storage, ir::StorageDuration::Thread)
                    .then_some(Attr::ThreadLocal)
                    .into_iter()
                    .collect();
            let asm_name = global.symbol.asm_name.clone();
            let linked: Vec<Attr> = thread_local
                .iter()
                .cloned()
                .chain(asm_name.clone().map(Attr::LinkName))
                .collect();
            if global.definition && global.symbol.selectany {
                match self.lowerer().lower_selectany(global) {
                    Ok((ty, asm)) => {
                        self.externs.push(rust::ExternDecl::Static {
                            attrs: linked,
                            mutable: true,
                            name,
                            ty,
                        });
                        self.items.push(Item::Comdat {
                            symbol: global
                                .symbol
                                .asm_name
                                .clone()
                                .unwrap_or_else(|| global.variable.name.clone()),
                            asm,
                        });
                    }
                    Err(error) => self.barriers.push(
                        error
                            .within(
                                Site::of(global),
                                format!("in global `{}`", global.variable.name),
                            )
                            .into_public(None, Site::of(global))?,
                    ),
                }
                continue;
            }
            match self.lowerer().lower_static(global) {
                Ok((ty, Some(_))) if imported => self.externs.push(rust::ExternDecl::Static {
                    attrs: linked,
                    mutable: true,
                    name,
                    ty,
                }),
                Ok((ty, Some(init))) => {
                    let comments = self.lowerer().claim_comments(global.id);
                    self.items.push(Item::Static {
                        comments,
                        attrs: thread_local
                            .into_iter()
                            .chain(weak_definition.then_some(Attr::WeakLinkage))
                            .chain(exported.then_some(match asm_name {
                                Some(name) => Attr::ExportName(name),
                                None => Attr::NoMangle,
                            }))
                            .chain(if global.symbol.retain {
                                Some(Attr::Used(rust::UsedKind::Linker))
                            } else {
                                global
                                    .symbol
                                    .used
                                    .then_some(Attr::Used(rust::UsedKind::Compiler))
                            })
                            .chain(global.symbol.section.clone().map(Attr::LinkSection))
                            .collect(),
                        vis: rust::Visibility::Private,
                        mutable: !self.tables.read_only.contains(&global.variable.id),
                        name,
                        ty,
                        init,
                    });
                }
                Ok((ty, None)) if global.symbol.weak => {
                    if self
                        .tables
                        .weak_address_globals
                        .contains(&global.variable.id)
                    {
                        let alias = globals::weak_address_name(&name);
                        let symbol = asm_name
                            .clone()
                            .unwrap_or_else(|| global.variable.name.clone());
                        self.weak_address_decls.push((
                            global.variable.id,
                            rust::ExternDecl::Static {
                                attrs: vec![Attr::LinkName(symbol)],
                                mutable: true,
                                name: alias.clone(),
                                ty: ty.clone(),
                            },
                            Item::GlobalAsm(rust::InlineAsm {
                                template: AsmTemplate::new()
                                    .with(Directive::Weak(asm_out::Operand::new(0).into())),
                                operands: vec![rust::AsmOperand::Sym(Expr::var(
                                    alias.as_str().into(),
                                ))],
                                options: Vec::new(),
                                kind: rust::AsmKind::Global,
                            }),
                        ));
                    }
                    self.externs.push(rust::ExternDecl::Static {
                        attrs: std::iter::once(Attr::ExternWeakLinkage)
                            .chain(linked)
                            .collect(),
                        mutable: false,
                        name,
                        ty: rust::Type::Ptr {
                            mutable: true,
                            inner: Box::new(ty),
                        },
                    })
                }
                Ok((ty, None))
                    if let Some(import) = dll_import_symbol(global, self.tables.target) =>
                {
                    self.externs.push(rust::ExternDecl::Static {
                        attrs: vec![Attr::LinkName(import)],
                        mutable: false,
                        name,
                        ty: rust::Type::Ptr {
                            mutable: true,
                            inner: Box::new(ty),
                        },
                    })
                }
                Ok((ty, None)) => self.externs.push(rust::ExternDecl::Static {
                    attrs: linked,
                    mutable: !self.tables.read_only_externs.contains(&global.variable.id),
                    name,
                    ty,
                }),
                Err(error) => self.barriers.push(
                    error
                        .within(
                            Site::of(global),
                            format!("in global `{}`", global.variable.name),
                        )
                        .into_public(None, Site::of(global))?,
                ),
            }
        }
        for function in &module.functions {
            if function.body.is_some()
                || self
                    .tables
                    .names
                    .get(&function.value.id)
                    .is_some_and(|name| !name.is_extern)
                || self.tables.stdio.functions.contains_key(&function.value.id)
                || self.tables.stdio.unreachable.contains(&function.value.id)
                || self.tables.intrinsics.contains_key(&function.value.id)
                || self.tables.sve_intrinsics.contains_key(&function.value.id)
                || self.tables.stdarch.contains_key(&function.value.id)
                || function.name.starts_with("__builtin_")
                    && self.tables.is_unlowered_builtin(function.value.id)
                || self.tables.extern_bridges_long_double(function)
                    && !function.symbol.weak
                    && function.abi.as_ref().is_none_or(|abi| {
                        abi.calling == ir::CallConv::C
                            && !abi.sse_regparm
                            && abi.stack_padding.is_empty()
                    })
                || self
                    .tables
                    .builtin_name(function.value.id)
                    .is_some_and(values::open_coded_builtin)
            {
                continue;
            }
            if self.declare_support_function(function.value.id) {
                continue;
            }
            match self.lowerer().lower_extern(function) {
                Ok((abi, decl, shim)) => {
                    self.dependencies.runtime_symbols |= functions::runtime_symbol(
                        crate::libc_catalog::link_name(&function.name, &function.symbol),
                        self.tables.target.os,
                    )
                    .is_some();
                    if abi == rust::Abi::CUnwind {
                        self.externs.push(decl);
                    } else {
                        self.convention_externs.entry(abi).or_default().push(decl);
                    }
                    self.items.extend(shim.map(Item::Fn));
                }
                Err(error) => self.barriers.push(
                    error
                        .within(
                            Site::of(function),
                            format!("in declaration of `{}`", function.name),
                        )
                        .into_public(Some(&function.name), Site::of(function))?,
                ),
            }
        }
        for global in &module.globals {
            self.lower_global_alias(global);
        }
        for function in &module.functions {
            self.lower_function_alias(function);
            if let Err(error) = self.lower_ifunc(function) {
                self.barriers.push(
                    error
                        .within(Site::of(function), format!("in ifunc `{}`", function.name))
                        .into_public(Some(&function.name), Site::of(function))?,
                );
            }
        }
        if !module.linker_options.is_empty() {
            let directives: String = module
                .linker_options
                .iter()
                .map(|option| format!(" {option}"))
                .collect();
            self.items.push(Item::GlobalAsm(rust::InlineAsm {
                template: AsmTemplate::new()
                    .with(Directive::Section(asm_out::directive::Section::Drectve))
                    .with(Directive::Ascii(directives)),
                operands: Vec::new(),
                options: Vec::new(),
                kind: rust::AsmKind::Global,
            }));
        }
        if let Some(first) = module.asm.first() {
            let asms: Vec<_> = module.asm.iter().map(|asm| &asm.value).collect();
            match self.lowerer().lower_asm_block(&asms, rust::AsmKind::Global) {
                Ok(asm) => self.items.push(Item::GlobalAsm(asm)),
                Err(error) => self
                    .barriers
                    .push(error.into_public(None, Site::of(first))?),
            }
        }
        Ok(())
    }

    fn lower_bodies(&mut self) -> std::result::Result<(), InvalidIr> {
        let module = self.module;
        for function in &module.functions {
            let Some(body) = &function.body else {
                continue;
            };
            if self.tables.stdio.functions.contains_key(&function.value.id)
                || self.tables.stdio.unreachable.contains(&function.value.id)
                || self.tables.stdarch.contains_key(&function.value.id)
            {
                continue;
            }
            let lowered = if self.options.export_symbols
                && matches!(function.linkage, ir::Linkage::External)
                && !function.semantics.inline_only
                && self.tables.function_has_vector(function)
            {
                Err(Construct::Function {
                    name: function.name.clone(),
                    detail: "vector C ABI".into(),
                }
                .into())
            } else {
                self.lowerer().lower_function(function, body)
            };
            let exported = exports_symbol(self.options, self.module, function);
            let lowered = match lowered {
                Ok(Item::Fn(mut definition))
                    if !exported
                        && function_is_variadic(function)
                        && self.tables.passes_long_double(function) =>
                {
                    let entry = format!("__slate_ldfp_{}_{}", self.tables.unit, definition.name);
                    let tags = self.tables.long_double_signature_tags(function);
                    long_double_entry_export_name(&entry, &definition, tags).map(|export| {
                        definition.attrs.push(Attr::ExportName(export));
                        definition.abi = Some(rust::Abi::CUnwind);
                        Item::Fn(definition)
                    })
                }
                Ok(Item::Fn(mut definition)) if exported => {
                    let export = if let Some(symbol) = self.options.odr_symbols.get(&function.name)
                    {
                        Ok(Attr::ExportName(symbol.clone()))
                    } else if self.tables.passes_long_double(function) {
                        let tags = self.tables.long_double_signature_tags(function);
                        long_double_entry_export_name(&function.name, &definition, tags)
                            .map(Attr::ExportName)
                    } else if let Some(symbol) = &function.symbol.asm_name {
                        Ok(Attr::ExportName(symbol.clone()))
                    } else if definition.name != function.name {
                        Ok(Attr::ExportName(function.name.clone()))
                    } else {
                        Ok(Attr::NoMangle)
                    };
                    let weak = function.symbol.weak.then_some(Attr::WeakLinkage);
                    export.map(|attr| {
                        let symbol = match &attr {
                            Attr::ExportName(symbol) => {
                                symbol.trim_start_matches('\u{1}').to_string()
                            }
                            _ => function.name.clone(),
                        };
                        let Some(runtime) =
                            functions::runtime_symbol(&symbol, self.tables.target.os)
                        else {
                            definition.attrs.push(attr);
                            definition.attrs.extend(weak);
                            definition.abi.get_or_insert(rust::Abi::CUnwind);
                            return Item::Fn(definition);
                        };
                        self.dependencies.runtime_symbols = true;
                        if let Some(mut wrapper) = functions::runtime_export(
                            &definition,
                            &symbol,
                            &runtime,
                            self.tables.names[&function.value.id].identity,
                        ) {
                            wrapper.attrs.extend(weak);
                            self.items.push(Item::Fn(wrapper));
                        } else {
                            definition.attrs.push(attr);
                            definition.attrs.extend(weak);
                            definition.abi = Some(rust::Abi::C);
                        }
                        Item::Fn(definition)
                    })
                }
                lowered => lowered,
            };
            let lowered = lowered.map(|item| match (item, &function.symbol.section) {
                (Item::Fn(mut definition), Some(section)) => {
                    definition.attrs.push(Attr::LinkSection(section.clone()));
                    Item::Fn(definition)
                }
                (item, _) => item,
            });
            let nested = std::mem::take(&mut self.dependencies.nested_functions);
            let lowered = lowered.and_then(|item| {
                self.items.push(item);
                self.items.extend(nested);
                self.lower_init_hooks(function)
            });
            match lowered {
                Ok(()) => {}
                Err(error) => self.barriers.push(
                    error
                        .within(
                            Site::of(function),
                            format!("in function `{}`", function.name),
                        )
                        .into_public(Some(&function.name), Site::of(function))?,
                ),
            }
        }
        self.define_string_statics()
    }

    fn define_string_statics(&mut self) -> std::result::Result<(), InvalidIr> {
        let module = self.module;
        for global in &module.globals {
            if !self
                .dependencies
                .string_statics
                .contains(&global.variable.id)
            {
                continue;
            }
            match self.lowerer().lower_static(global) {
                Ok((ty, Some(init))) => self.items.push(Item::Static {
                    comments: Vec::new(),
                    attrs: Vec::new(),
                    vis: rust::Visibility::Private,
                    mutable: true,
                    name: binding_name(global.variable.id, &self.tables.bindings),
                    ty,
                    init,
                }),
                Ok((_, None)) => unreachable!("string literals always have an initializer"),
                Err(error) => self.barriers.push(
                    error
                        .within(
                            Site::of(global),
                            format!("in global `{}`", global.variable.name),
                        )
                        .into_public(None, Site::of(global))?,
                ),
            }
        }
        Ok(())
    }

    fn assemble(mut self) -> Lowered {
        let enumerators = self.enumerator_items();
        let Self {
            tables,
            dependencies,
            mut items,
            mut externs,
            convention_externs,
            weak_address_decls,
            mut barriers,
            ..
        } = self;
        if dependencies.vec_ext {
            items.insert(
                0,
                Item::Use {
                    vis: rust::Visibility::Private,
                    path: rust::Path::new(["slate_support", "VecExt"].map(rust::Ident::from)),
                    alias: Some("_".into()),
                },
            );
        }
        for (id, decl, asm) in weak_address_decls {
            if dependencies.weak_addresses.borrow().contains(&id) {
                externs.push(decl);
                items.push(asm);
            }
        }
        let large_array_alignment = tables
            .target
            .large_array_alignment()
            .and_then(|alignment| u32::try_from(alignment).ok());
        let exact_wrappers = dependencies
            .align_wrappers
            .iter()
            .map(|&alignment| (AlignWrapper::Exact(alignment.into()), Some(alignment)));
        let large_array_wrapper = dependencies
            .large_array_wrapper
            .then_some((AlignWrapper::LargeArray, large_array_alignment));
        let sync_wrapper = dependencies
            .sync_wrapper
            .then(|| (rust::SYNC_WRAPPER.to_owned(), vec![rust::Repr::Transparent]));
        let wrappers = exact_wrappers
            .chain(large_array_wrapper)
            .map(|(wrapper, alignment)| {
                (
                    wrapper.name(),
                    std::iter::once(rust::Repr::C)
                        .chain(alignment.map(rust::Repr::Align))
                        .collect(),
                    false,
                )
            })
            .chain(dependencies.atomic_wrappers.iter().map(|&alignment| {
                (
                    atomics::atomic_wrapper_name(alignment.into()),
                    vec![rust::Repr::C, rust::Repr::Align(alignment)],
                    true,
                )
            }))
            .chain(sync_wrapper.map(|(name, repr)| (name, repr, false)))
            .flat_map(|(name, repr, derive_copy)| {
                let generics = vec![rust::GenericParam {
                    name: "T".into(),
                    bounds: Vec::new(),
                }];
                let self_ty = rust::Type::Generic {
                    name: name.clone(),
                    args: vec![rust::Type::Custom("T".into())],
                };
                let mut attrs = vec![Attr::Repr(repr)];
                if derive_copy {
                    attrs.push(Attr::Derive(vec![rust::Derive::Clone, rust::Derive::Copy]));
                }
                [
                    Item::Struct(rust::StructDef {
                        attrs,
                        vis: rust::Visibility::Private,
                        field_vis: rust::Visibility::Private,
                        generics: generics.clone(),
                        name,
                        fields: rust::StructFields::Tuple(vec![rust::Type::Custom("T".into())]),
                    }),
                    Item::Impl(rust::ImplBlock {
                        generics,
                        trait_: Some(rust::TraitRef::Sync),
                        self_ty,
                        items: Vec::new(),
                    }),
                ]
            });
        let mut zero_used = BTreeSet::new();
        let mut pending: Vec<u32> = dependencies.zero_used.iter().copied().collect();
        while let Some(id) = pending.pop() {
            if zero_used.insert(id) {
                pending.extend(dependencies.zero_children.get(&id).into_iter().flatten());
            }
        }
        let records = dependencies
            .records
            .into_iter()
            .filter_map(|(id, record)| match record {
                Record::Built(mut record) => {
                    record.emit_zero = zero_used.contains(&id) && record.has_zero();
                    Some(Item::Record(record))
                }
                Record::Building | Record::Failed(_) => None,
            });
        let bit_units = (!dependencies.bit_units.is_empty()).then(|| Item::InlineMod {
            vis: rust::Visibility::Private,
            name: rust::Ident::new(BIT_UNIT_MODULE),
            items: dependencies.bit_units,
        });
        items.splice(
            0..0,
            records
                .chain(enumerators)
                .chain(dependencies.flexible_records)
                .chain(dependencies.image_aliases)
                .chain(wrappers)
                .chain(bit_units)
                .chain(dependencies.bit_unit_impls),
        );
        items.splice(
            0..0,
            dependencies.named_prims.iter().map(|(name, resolved)| {
                types::named_prim_item(name, *resolved, &tables.rust_layout)
            }),
        );
        items.extend(dependencies.compound_literals);
        items.extend(dependencies.asm_strings.into_values());
        for item in &mut items {
            if let Item::Fn(function) = item
                && function.abi.is_none()
                && dependencies.address_taken.contains(&function.name)
            {
                function.abi = Some(rust::Abi::CUnwind);
            }
            if let Item::Fn(function) = item
                && let Some(export) = dependencies.long_double_exports.get(&function.name)
            {
                function.attrs.push(Attr::ExportName(export.clone()));
                function.abi = Some(rust::Abi::CUnwind);
            }
        }
        externs.extend(
            dependencies
                .native_entries
                .into_values()
                .map(rust::ExternDecl::Fn),
        );
        if dependencies.long_double {
            items.splice(
                0..0,
                long_double::long_double_prelude(
                    rust::Visibility::Private,
                    long_double::rust_alignment(tables.target),
                ),
            );
            externs.extend(
                long_double::f80_shim_decls()
                    .into_iter()
                    .filter(|decl| {
                        (decl.name.starts_with("__slate_f80_")
                            || (dependencies.complex_long_double
                                && decl.name.starts_with("__slate_cf80_")))
                            && (dependencies.f128 || !decl.name.ends_with("_f128"))
                    })
                    .map(rust::ExternDecl::Fn),
            );
        }
        externs.extend(dependencies.bridges.into_values().map(rust::ExternDecl::Fn));
        if !dependencies.intrinsics.is_empty() {
            items.insert(
                0,
                Item::ExternBlock {
                    abi: "llvm-intrinsic".into(),
                    decls: dependencies
                        .intrinsics
                        .into_values()
                        .map(rust::ExternDecl::Fn)
                        .collect(),
                },
            );
        }
        items.splice(
            0..0,
            convention_externs
                .into_iter()
                .map(|(abi, decls)| Item::ExternBlock {
                    abi: abi.foreign_block().into(),
                    decls,
                }),
        );
        if !externs.is_empty() {
            items.insert(
                0,
                Item::ExternBlock {
                    abi: "C".into(),
                    decls: externs,
                },
            );
        }
        let mut features = vec![rust::CrateAttr::Allow(vec![
            rust::Lint::NonCamelCaseTypes,
            rust::Lint::NonSnakeCase,
            rust::Lint::NonUpperCaseGlobals,
        ])];
        if dependencies.long_const_eval {
            features.push(rust::CrateAttr::Allow(vec![
                rust::Lint::LongRunningConstEval,
            ]));
        }
        if dependencies.known_panics {
            features.push(rust::CrateAttr::Allow(vec![
                rust::Lint::ArithmeticOverflow,
                rust::Lint::UnconditionalPanic,
            ]));
        }
        if dependencies.runtime_symbols {
            features.push(rust::CrateAttr::Allow(vec![
                rust::Lint::SuspiciousRuntimeSymbolDefinitions,
            ]));
        }
        if dependencies.null_deref {
            features.push(rust::CrateAttr::Allow(vec![rust::Lint::DerefNullptr]));
        }
        if dependencies.named_asm_labels {
            features.push(rust::CrateAttr::Allow(vec![rust::Lint::NamedAsmLabels]));
        }
        if dependencies.x86_interrupt {
            features.push(rust::CrateAttr::Feature(rust::Feature::AbiX86Interrupt));
        }
        if dependencies.vectorcall {
            features.push(rust::CrateAttr::Feature(rust::Feature::AbiVectorcall));
        }
        if dependencies.asm_unwind {
            features.push(rust::CrateAttr::Feature(rust::Feature::AsmUnwind));
        }
        if dependencies.asm_goto_with_outputs {
            features.push(rust::CrateAttr::Feature(rust::Feature::AsmGotoWithOutputs));
        }
        if dependencies.arm_neon_asm {
            features.push(rust::CrateAttr::Feature(
                rust::Feature::StdarchArmNeonIntrinsics,
            ));
        }
        if tables.target.environment == slate_ir::target_info::TargetEnvironment::Msvc {
            items.insert(
                0,
                Item::SupportModule(rust::SupportModule {
                    name: "__slate_oldnames".into(),
                    source: include_str!("support/oldnames.rs").into(),
                    exports: Vec::new(),
                }),
            );
        }
        if dependencies.libgcc {
            items.insert(
                0,
                Item::SupportModule(rust::SupportModule {
                    name: "__slate_libgcc".into(),
                    source: include_str!("support/libgcc.rs").into(),
                    exports: Vec::new(),
                }),
            );
        }
        if dependencies.slate_vector_ops {
            items.insert(
                0,
                Item::SupportModule(rust::SupportModule {
                    name: "__slate_vector_ops".into(),
                    source: include_str!("support/vector_ops.rs").into(),
                    exports: Vec::new(),
                }),
            );
        }
        if dependencies.slate_vector {
            items.insert(
                0,
                Item::SupportModule(rust::SupportModule {
                    name: "__slate_vector".into(),
                    source: include_str!("support/vector.rs").into(),
                    exports: Vec::new(),
                }),
            );
        }
        if dependencies.libatomic {
            items.insert(
                0,
                Item::SupportModule(rust::SupportModule {
                    name: "__slate_libatomic".into(),
                    source: include_str!("support/libatomic.rs").into(),
                    exports: Vec::new(),
                }),
            );
        }
        for (used, name, source) in [
            (
                dependencies.sysv_va,
                "__slate_sysv_va",
                include_str!("support/sysv_va.rs"),
            ),
            (
                dependencies.i386_va,
                "__slate_i386_va",
                include_str!("support/i386_va.rs"),
            ),
            (
                dependencies.darwin_arm64_va,
                "__slate_darwin_arm64_va",
                include_str!("support/darwin_arm64_va.rs"),
            ),
            (
                dependencies.arm_va,
                "__slate_arm_va",
                include_str!("support/arm_va.rs"),
            ),
            (
                dependencies.aapcs_va,
                "__slate_aapcs_va",
                include_str!("support/aapcs_va.rs"),
            ),
            (
                dependencies.builtin_setjmp,
                "__slate_builtin_setjmp",
                include_str!("support/builtin_setjmp.rs"),
            ),
            (
                dependencies.libgomp,
                "__slate_libgomp",
                include_str!("support/libgomp.rs"),
            ),
        ] {
            if used {
                items.insert(
                    0,
                    Item::SupportModule(rust::SupportModule {
                        name: name.into(),
                        source: source.into(),
                        exports: Vec::new(),
                    }),
                );
            }
        }
        if dependencies.win64_va {
            items.insert(
                0,
                Item::SupportModule(rust::SupportModule {
                    name: "__slate_win64_va".into(),
                    source: include_str!("support/win64_va.rs").into(),
                    exports: Vec::new(),
                }),
            );
        }
        if dependencies.rounding {
            items.insert(
                0,
                Item::SupportModule(rust::SupportModule {
                    name: "__slate_rounding".into(),
                    source: include_str!("support/rounding.rs").into(),
                    exports: Vec::new(),
                }),
            );
        }
        items.extend(dependencies.block_items);
        if dependencies.blocks {
            items.insert(
                0,
                Item::SupportModule(rust::SupportModule {
                    name: "__slate_blocks".into(),
                    source: include_str!("support/blocks.rs").into(),
                    exports: Vec::new(),
                }),
            );
        }
        if dependencies.alloca {
            items.insert(
                0,
                Item::SupportModule(rust::SupportModule {
                    name: "__slate_alloca".into(),
                    source: include_str!("support/alloca.rs").into(),
                    exports: Vec::new(),
                }),
            );
        }
        if dependencies.atomic_volatile {
            features.push(rust::CrateAttr::Feature(rust::Feature::AtomicVolatile));
        }
        if dependencies.f16 {
            features.push(rust::CrateAttr::Feature(rust::Feature::F16));
        }
        if dependencies.f128 {
            features.push(rust::CrateAttr::Feature(rust::Feature::F128));
        }
        if items
            .iter()
            .any(|item| matches!(item, Item::ExternBlock { abi, .. } if abi == "llvm-intrinsic"))
        {
            features.push(rust::CrateAttr::Feature(rust::Feature::LinkLlvmIntrinsics));
        }
        if items.iter().any(|item| match item {
            Item::Static { attrs, .. } => attrs.contains(&Attr::ThreadLocal),
            Item::ExternBlock { decls, .. } => decls.iter().any(|decl| {
                matches!(decl, rust::ExternDecl::Static { attrs, .. } if attrs.contains(&Attr::ThreadLocal))
            }),
            _ => false,
        }) {
            features.push(rust::CrateAttr::Feature(rust::Feature::ThreadLocal));
        }
        if items.iter().any(|item| {
            matches!(item, Item::Static { attrs, .. } if attrs.iter().any(|attr| matches!(
                attr,
                Attr::Used(rust::UsedKind::Linker | rust::UsedKind::Compiler)
            )))
        }) {
            features.push(rust::CrateAttr::Feature(rust::Feature::UsedWithArg));
        }
        if items.iter().any(|item| match item {
            Item::ExternBlock { decls, .. } => decls.iter().any(|decl| {
                matches!(decl, rust::ExternDecl::Static { attrs, .. } if attrs.contains(&Attr::ExternWeakLinkage))
            }),
            Item::Static { attrs, .. } => attrs.contains(&Attr::WeakLinkage),
            Item::Fn(definition) => definition.attrs.contains(&Attr::WeakLinkage),
            _ => false,
        }) {
            features.push(rust::CrateAttr::Feature(rust::Feature::Linkage));
        }
        features.extend(
            dependencies
                .feature_gates
                .iter()
                .copied()
                .map(rust::CrateAttr::Feature),
        );
        if dependencies.sve {
            features.push(rust::CrateAttr::Feature(rust::Feature::StdarchAarch64Sve));
        }
        if dependencies.simd {
            features.extend([
                rust::CrateAttr::Feature(rust::Feature::PortableSimd),
                rust::CrateAttr::Feature(rust::Feature::SimdFfi),
            ]);
        }
        if let Some(main) = self.module.functions.iter().find(|function| {
            function.body.is_some() && tables.names[&function.value.id].rust == "__slate_main"
        }) {
            let arity = match &main.parameters {
                ir::Parameters::Prototype { fixed, .. } => fixed.len(),
                _ => 0,
            };
            let big_stack = match dependencies.huge_stack {
                true => {
                    tables.require_std("main with a huge _BitInt (runs on a 1 GiB-stack thread)")
                }
                false => Ok(()),
            };
            if let Err(error) = big_stack {
                barriers.extend(error.into_public(Some(&main.name), Site::of(main)).ok());
            } else if arity <= 3 {
                features.push(rust::CrateAttr::NoMain);
                items.push(main_wrapper(
                    arity,
                    dependencies.huge_stack,
                    main.return_type.is_none(),
                    tables.module_entry,
                ));
            }
        } else if self.module.functions.iter().any(|function| {
            !self.module.hosted && function.name == "main" && function.body.is_some()
        }) {
            features.push(rust::CrateAttr::NoMain);
        }
        items.splice(0..0, dependencies.macro_templates.into_values());
        flatten_item_scopes(&mut items, &tables.shadowed);
        items.insert(0, Item::CrateAttrs(features));
        let mut items = comments::module_comments(
            self.module,
            &tables,
            &dependencies.emitted_comments,
            &dependencies.emitted_detached,
            items,
        );
        if self.module.machine.regparm != 0 {
            super::c_shim::exempt_shims_from_regparm(&mut items);
        }
        let mut macro_outcomes = dependencies.macro_outcomes;
        if tables.named_c_types {
            macro_outcomes.extend(macro_sites::unreached_expansions(
                tables.macros,
                &self.module.macro_rejections,
                &dependencies.macro_expansions_seen,
            ));
        }
        Lowered {
            program: rust::Program {
                items,
                macro_outcomes,
                runtime: tables.runtime,
                no_unwind: !tables.runtime.has_std(),
                no_builtins: !self.module.hosted,
                stack_protector: self.module.machine.stack_protector,
                stack_protector_guard: self.module.machine.stack_protector_guard,
                sanitize: self.module.machine.sanitize,
                reg_struct_return: self.module.machine.reg_struct_return,
                regparm: self.module.machine.regparm,
                long_double_flag: super::c_shim::long_double_flag(&self.module.target),
                neon_records: uses_neon_records(self.module),
                linux: self.module.target.os == slate_ir::target_info::TargetOs::Linux,
                shadowed: tables.shadowed.clone(),
            },
            barriers,
            address_taken: dependencies.taken_functions,
        }
    }
}

fn flatten_item_scopes(items: &mut [Item], shadowed: &BTreeMap<rust::Ident, rust::Ident>) {
    for item in items {
        match item {
            Item::Fn(function) => structure::flatten_scopes(&mut function.body, shadowed),
            Item::MacroRules { body, .. } => structure::flatten_scopes(body, shadowed),
            Item::InlineMod { items, .. } => flatten_item_scopes(items, shadowed),
            Item::Impl(implementation) => {
                for item in &mut implementation.items {
                    if let rust::ImplItem::Method(method) = item
                        && let Expr::Block(block) = &mut method.body
                    {
                        structure::flatten_scopes(&mut block.stmts, shadowed);
                    }
                }
            }
            #[expect(
                slate::sensitive_wildcard,
                reason = "only function-like items hold statement bodies the rules walked"
            )]
            _ => {}
        }
    }
}
