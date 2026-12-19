use super::ctype::{QualType, Qualifiers};
use super::numeric::ResolveError;
use super::types::TypeResolver;
use crate::ast::{
    DeclarationSpecifiers, Declarator, Expr, ExprKind, Initializer, NodeId, StorageClass,
};
use crate::ir::BindingId;
use crate::visit::{self, Visitor};
use foldhash::HashMap;

impl TypeResolver {
    pub(super) fn deduced_initializer<'e>(
        &mut self,
        specifiers: &DeclarationSpecifiers,
        declarator: &Declarator,
        initializer: Option<&'e Initializer>,
        binding: BindingId,
    ) -> Result<&'e Expr, ResolveError> {
        if specifiers.storage == StorageClass::Typedef {
            return Err(ResolveError::Rejected("'auto' not allowed in typedef"));
        }
        let expr = match initializer {
            Some(Initializer::Expr(expr)) => expr,
            Some(Initializer::List(_)) => {
                return Err(ResolveError::Rejected(
                    "cannot use 'auto' with an initializer list",
                ));
            }
            None => {
                return Err(ResolveError::Rejected(
                    "declaration with deduced type requires an initializer",
                ));
            }
        };
        if self.flavor().is_gcc() && !plain_identifier(declarator) {
            return Err(ResolveError::Rejected(
                "'auto' requires a plain identifier as declarator",
            ));
        }
        let mut own = OwnReference {
            references: &self.references,
            binding,
        };
        if own.visit_expr(expr).is_err() {
            return Err(ResolveError::Rejected(
                "variable declared with deduced type cannot appear in its own initializer",
            ));
        }
        if !self.flavor().is_gcc() && self.typed(expr)?.bits.is_some() {
            return Err(ResolveError::Rejected(
                "cannot use a bit-field as a deduced-type initializer",
            ));
        }
        Ok(expr)
    }

    pub(super) fn check_inferred(
        &self,
        declared: QualType,
        value: QualType,
    ) -> Result<(), ResolveError> {
        let ctypes = &self.ctypes;
        let declared = ctypes.canonical(declared).local_unqualified();
        let value = ctypes.canonical(value).local_unqualified();
        let added_pointee_quals = match (ctypes.pointee(declared), ctypes.pointee(value)) {
            (Some(to), Some(from)) => {
                let (to, from) = (ctypes.canonical(to), ctypes.canonical(from));
                to.local_unqualified() == from.local_unqualified()
                    && from.quals.without(to.quals).is_empty()
            }
            _ => false,
        };
        if declared == value || added_pointee_quals {
            Ok(())
        } else {
            Err(ResolveError::Rejected(
                "initializer does not match the deduced declarator",
            ))
        }
    }

    pub(super) fn inferred_base(
        &mut self,
        declarator: &Declarator,
        value: QualType,
    ) -> Result<(QualType, QualType), ResolveError> {
        let atomic = !self.flavor().is_gcc()
            && self.ctypes.element(value).is_none()
            && self.ctypes.quals(value).is_atomic;
        let converted = self.ctypes.lvalue_conversion(value);
        let value = if atomic {
            converted.with(Qualifiers::ATOMIC)
        } else {
            converted
        };
        Ok((self.pattern_base(declarator, value)?, value))
    }

    fn pattern_base(
        &self,
        declarator: &Declarator,
        target: QualType,
    ) -> Result<QualType, ResolveError> {
        let mismatch = ResolveError::Rejected("initializer does not match the deduced declarator");
        match declarator {
            Declarator::Name(_) | Declarator::Abstract => Ok(target),
            Declarator::Grouped(inner) | Declarator::Attributed { inner, .. } => {
                self.pattern_base(inner, target)
            }
            Declarator::Pointer { inner, .. } => {
                let outer = self.pattern_base(inner, target)?;
                self.ctypes.pointee(outer).ok_or(mismatch)
            }
            Declarator::BlockPointer { inner, .. } => {
                let outer = self.pattern_base(inner, target)?;
                self.ctypes.block_pointee(outer).ok_or(mismatch)
            }
            Declarator::Array { inner, .. } => {
                let outer = self.pattern_base(inner, target)?;
                self.ctypes
                    .element(outer)
                    .map(|(element, _)| element)
                    .ok_or(mismatch)
            }
            Declarator::Function { inner, .. } => {
                let outer = self.pattern_base(inner, target)?;
                self.ctypes
                    .function_parts(outer)
                    .map(|(ret, ..)| ret)
                    .ok_or(mismatch)
            }
        }
    }
}

fn plain_identifier(declarator: &Declarator) -> bool {
    match declarator {
        Declarator::Name(_) => true,
        Declarator::Grouped(inner) | Declarator::Attributed { inner, .. } => {
            plain_identifier(inner)
        }
        _ => false,
    }
}

struct OwnReference<'a> {
    references: &'a HashMap<NodeId, BindingId>,
    binding: BindingId,
}

impl Visitor for OwnReference<'_> {
    type Error = ();

    fn visit_expr(&mut self, expr: &Expr) -> Result<(), ()> {
        if matches!(expr.value, ExprKind::Identifier(_))
            && self.references.get(&expr.id) == Some(&self.binding)
        {
            return Err(());
        }
        visit::walk_expr(self, expr)
    }
}
