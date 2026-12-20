use crate::ast::{DeclKind, Initializer};
use num_bigint::BigInt;

use super::checker::{IntegerConstant, integer_constant_expression};
use super::types::Elaborator;

impl super::Sema<'_> {
    /// Evaluates file-scope initializers as `_Static_assert` conditions; call after `analyze`.
    pub fn file_scope_integer_constants(&mut self) -> Vec<(String, Result<BigInt, String>)> {
        let mut elaborator = Elaborator::new(&mut self.types, self.unit, &self.names);
        let mut values = Vec::new();
        for decl in &self.unit.decls {
            let DeclKind::Declaration(declaration) = &decl.value else {
                continue;
            };
            for init in &declaration.declarators {
                let (Some(name), Some(Initializer::Expr(expr))) =
                    (init.value.declarator.name(), &init.value.initializer)
                else {
                    continue;
                };
                let value = match integer_constant_expression(&mut elaborator, expr) {
                    IntegerConstant::Value(value) => Ok(value),
                    IntegerConstant::Skipped => Err("skipped by the constant checker".to_owned()),
                    IntegerConstant::NotConstant(_) => {
                        Err("call to a function that cannot be constant folded".to_owned())
                    }
                    IntegerConstant::Rejected(reason) => Err(reason),
                };
                values.push((name.to_owned(), value));
            }
        }
        values
    }
}
