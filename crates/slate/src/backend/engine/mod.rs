mod literal_suffixes;
pub mod macro_templates;
mod prelude;
pub(crate) use prelude::{char_prim, long_prim};
pub mod shadow;
mod unsafe_placement;
mod walk;

pub(crate) use literal_suffixes::{cast_integer, untyped_literal};
pub(crate) use macro_templates::is_valid_macro_name;
use std::collections::BTreeMap;
pub(crate) use walk::{child_exprs, stmt_exprs, unlabeled_jump};

use crate::backend::rust_ast::{FnParam, Ident, Item, Program, Stmt};

pub(in crate::backend) fn apply(
    program: &mut Program,
    target: &slate_parser::target_info::TargetInfo,
) {
    crate::backend::interproc::run(
        std::slice::from_mut(program),
        &crate::backend::interproc::Exports::Fixed,
    );
    apply_local(program, target);
}

pub(in crate::backend) fn apply_local(
    program: &mut Program,
    target: &slate_parser::target_info::TargetInfo,
) {
    let lowered = std::mem::take(&mut program.shadowed);
    for item in &mut program.items {
        apply_item(item, &lowered);
    }
    literal_suffixes::drop_suffixes(&mut program.items);
    let place_parameters = macro_templates::finish_holes(program);
    if program.runtime.has_std() {
        crate::frontend::lowerer::printf::finish(program, target);
        macro_templates::each_body(
            &mut program.items,
            &mut crate::frontend::lowerer::printf::clear_formats,
        );
    }
    macro_templates::finish_place_arguments(program, &place_parameters);
    unsafe_placement::place(program);
}

fn apply_item(item: &mut Item, lowered: &BTreeMap<Ident, Ident>) {
    match item {
        Item::Fn(func) => run_function(&mut func.body, &mut func.params, lowered),
        Item::MacroRules { body, .. } => run_function(body, &mut [], lowered),
        Item::InlineMod { items, .. } => {
            for item in items {
                apply_item(item, lowered);
            }
        }
        Item::Impl(impl_block) => {
            for impl_item in &mut impl_block.items {
                if let crate::backend::rust_ast::ImplItem::Method(method) = impl_item {
                    let crate::backend::rust_ast::Expr::Block(block) = &mut method.body else {
                        continue;
                    };
                    let mut body = std::mem::take(&mut block.stmts);
                    run_function(&mut body, &mut method.params, lowered);
                    block.stmts = body;
                }
            }
        }
        _ => {}
    }
}

fn run_function(body: &mut [Stmt], params: &mut [FnParam], lowered: &BTreeMap<Ident, Ident>) {
    let renamed = shadow::lowered(body, params, lowered);
    shadow::restore(body, params, &renamed);
}
