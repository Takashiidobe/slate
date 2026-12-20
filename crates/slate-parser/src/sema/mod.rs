mod abi;
mod asm;
mod asm_constants;
mod atomic;
mod attributes;
mod block;
mod builtins;
mod checker;
pub(crate) use builtins::{
    gcc_aarch64_tuple_declarations, is_gcc_aarch64_tuple_name, is_gcc_target_type_name,
};
pub mod ctype;
mod dump;
mod effects;
mod effects_statements;
mod entity;
mod evaluation_order;
mod expression;
mod fold;
mod folded_branches;
mod footprint;
pub(crate) mod function;
#[expect(
    dead_code,
    reason = "no producer until the elaborator builds HIR (slate-5exy.29.3)"
)]
mod hir;
mod hir_build;
mod hir_fold;
mod hir_layout;
mod initializer;
mod library_assert;
mod library_call;
mod lower_hir;
mod macro_structure;
mod module;
mod ms_asm;
mod ms_asm_effects;
mod ms_asm_return;
pub mod names;
mod neon_builtins;
mod nested;
pub mod numeric;
mod object_size;
mod openmp;
mod operand;
pub mod pragmas;
mod seh_scopes;
mod sequencing;
#[cfg(feature = "test-hooks")]
mod test_hooks;
#[cfg(feature = "test-hooks")]
pub use test_hooks::IntegerConstantFact;
mod type_of;
mod typer;
pub mod types;
mod validate;
mod vector_builtins;
mod x86_vector_builtins;

pub use ctype::compat::PointerMerge;
pub use validate::{SemaError, SemaErrors};

pub(crate) fn integer_literal_is_signed(
    literal: &crate::const_expr::IntegerLiteral,
    target: &crate::target_info::TargetInfo,
    features: crate::standard_features::StandardFeatures,
) -> Option<bool> {
    validate::select_integer_candidate(literal, target, features).map(|selection| selection.signed)
}

use crate::ast::TranslationUnit;
use crate::ir::NameResolution;

const STACK_RED_ZONE: usize = 512 << 10;
const STACK_GROWTH: usize = 16 << 20;

pub fn fold_integer(value: &crate::ir::Value) -> Option<num_bigint::BigInt> {
    fold::integer(value)
}

pub(crate) fn deep<T>(recurse: impl FnOnce() -> T) -> T {
    stacker::maybe_grow(STACK_RED_ZONE, STACK_GROWTH, recurse)
}

pub struct Sema<'u> {
    unit: &'u TranslationUnit,
    names: NameResolution,
    items: Vec<names::ItemResolution>,
    types: types::TypeResolver,
}

impl<'u> Sema<'u> {
    pub fn new(unit: &'u TranslationUnit) -> Self {
        let (names, items) = names::resolve_items(unit);
        let types = types::TypeResolver::with_names(unit, &names);
        Self {
            unit,
            names,
            items,
            types,
        }
    }

    pub fn with_macro_structure(mut self, enabled: bool) -> Self {
        if enabled {
            self.types.macro_structure =
                macro_structure::MacroStructure::of(self.unit, &self.names);
        }
        self
    }

    pub fn names(&self) -> Result<&NameResolution, &names::ResolveError> {
        match self.items.iter().find_map(|item| item.errors.first()) {
            Some(error) => Err(error),
            None => Ok(&self.names),
        }
    }
}
