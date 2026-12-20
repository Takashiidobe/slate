use crate::ast::{DeclKind, Initializer};
use crate::ir::{NumericType, Type};
use num_bigint::BigInt;

use super::checker::{IntegerConstant, integer_constant_expression};
use super::types::Elaborator;

pub struct IntegerConstantFact {
    pub value: BigInt,
    pub width: u32,
    pub signed: bool,
    pub size_bytes: u64,
}

impl super::Sema<'_> {
    /// Evaluates file-scope initializers as `_Static_assert` conditions; call after `analyze`.
    pub fn file_scope_integer_constants(
        &mut self,
    ) -> Vec<(String, Result<IntegerConstantFact, String>)> {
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
                let fact = match integer_constant_expression(&mut elaborator, expr) {
                    IntegerConstant::Value(value) => {
                        let c = match elaborator.typed(expr) {
                            Ok(typed) => typed.c,
                            Err(error) => {
                                values.push((name.to_owned(), Err(error.to_string())));
                                continue;
                            }
                        };
                        let c = elaborator.ctypes.enum_underlying(c).unwrap_or(c);
                        let integer = elaborator.ir_type(c);
                        let (width, signed) = match integer {
                            Type::Numeric(NumericType::Integer { width, signed, .. }) => {
                                (width, signed)
                            }
                            _ => (1, false),
                        };
                        elaborator
                            .storage(integer)
                            .map(|layout| IntegerConstantFact {
                                value,
                                width,
                                signed,
                                size_bytes: layout.size_bytes,
                            })
                            .map_err(|error| error.to_string())
                    }
                    IntegerConstant::Skipped => Err("skipped by the constant checker".to_owned()),
                    IntegerConstant::NotConstant(_) => {
                        Err("call to a function that cannot be constant folded".to_owned())
                    }
                    IntegerConstant::Rejected(reason) => Err(reason),
                };
                values.push((name.to_owned(), fact));
            }
        }
        values
    }

    /// The checker's warnings, which `lower` would report; call after `analyze`.
    pub fn checked_warnings(&self, files: &crate::files::Files) -> Vec<super::SemaError> {
        let diagnostics = self
            .items
            .iter()
            .filter_map(|item| item.checked.as_ref())
            .flat_map(|checked| checked.diagnostics.iter().cloned())
            .collect();
        super::validate::with_sources(diagnostics, files).unwrap_or_else(|errors| errors.errors)
    }
}
