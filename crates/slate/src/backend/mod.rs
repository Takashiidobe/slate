//! Backend processing for generated Rust.
//!
//! The backend rewrites the baseline Rust AST produced by the frontend, then
//! emits formatted Rust source through [`crate::backend::codegen`].

/// Rust source emission and code-generation helpers.
pub mod asm;
pub mod build_script;
pub mod c_emit;
pub mod codegen;
pub(crate) mod engine;
mod format;
mod interproc;
pub mod link;
pub(crate) mod printer;
/// The Rust AST transformed by the backend.
pub mod rust_ast;

use crate::backend::rust_ast::Program;

pub use engine::macro_templates::assign_template_names;
pub use engine::shadow::visit_names;
pub use format::write_if_changed;
pub use interproc::Exports;

/// Applies the backend rewrite pipeline to a generated Rust program.
pub fn apply(program: Program) -> Program {
    apply_with_target(program, &crate::target::active_info())
}

pub fn apply_with_target(
    program: Program,
    target: &slate_parser::target_info::TargetInfo,
) -> Program {
    let mut program = program;
    engine::apply(&mut program, target);
    program
}

pub fn apply_interprocedural(programs: &mut [Program], exports: &Exports) -> Option<Program> {
    let hoisted = interproc::run(programs, exports);
    interproc::count_functions(programs);
    hoisted
}

pub fn keep_first_comdats(programs: &mut [Program]) {
    let mut seen = std::collections::BTreeSet::new();
    for program in programs {
        program.items.retain(|item| match item {
            rust_ast::Item::Comdat { symbol, .. } => seen.insert(symbol.clone()),
            _ => true,
        });
    }
}

pub const SHARED_TYPES_MODULE: &str = link::SHARED_MODULE;

pub fn apply_local(program: Program, target: &slate_parser::target_info::TargetInfo) -> Program {
    let mut program = program;
    engine::apply_local(&mut program, target);
    program
}

pub fn place_in_distinct_sections(
    program: &mut Program,
    unit: &str,
    functions: &std::collections::BTreeSet<String>,
) {
    for item in &mut program.items {
        if let rust_ast::Item::Fn(function) = item
            && functions.contains(function.name.as_str())
        {
            place_item_in_distinct_section(item, unit);
        }
    }
}

pub fn place_item_in_distinct_section(item: &mut rust_ast::Item, unit: &str) {
    if let rust_ast::Item::Fn(function) = item {
        function.attrs.push(rust_ast::Attr::LinkSection(format!(
            ".text.slate_distinct.{unit}.{}",
            function.name
        )));
    }
}

pub fn propagate_unwind_abi_across_project(_programs: &mut [Program]) {}
