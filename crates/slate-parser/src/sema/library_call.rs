use super::ctype::convert::ConversionContext;
use super::expression::Lowerer;
use super::numeric::ResolveError;
use super::operand::Operand;
use crate::ast::{Expr, NodeId, TranslationUnit};
use crate::ir::{BindingId, Callee, ConversionReason, NameResolution};
use crate::visit::{self, Visitor};
use foldhash::{HashMap, HashMapExt};
use std::convert::Infallible;
use std::rc::Rc;

pub(super) struct LibraryCall {
    function: BindingId,
    arguments: Vec<Expr>,
}

#[derive(Default)]
pub(super) struct LibraryCalls {
    calls: HashMap<NodeId, Rc<LibraryCall>>,
}

struct Arguments {
    owners: HashMap<NodeId, (NodeId, usize)>,
    found: HashMap<NodeId, Vec<Option<Expr>>>,
}

impl Visitor for Arguments {
    type Error = Infallible;

    fn visit_expr(&mut self, expr: &Expr) -> Result<(), Infallible> {
        if let Some((root, index)) = self.owners.get(&expr.id)
            && let Some(slots) = self.found.get_mut(root)
        {
            slots[*index] = Some(expr.clone());
        }
        visit::walk_expr(self, expr)
    }
}

impl LibraryCalls {
    pub(super) fn of(unit: &TranslationUnit, names: &NameResolution) -> Self {
        let mut arguments = Arguments {
            owners: HashMap::new(),
            found: HashMap::new(),
        };
        let mut functions = HashMap::new();
        for call in unit.macros.library_calls() {
            let Some(&function) = names.library_calls.get(&call.root) else {
                continue;
            };
            functions.insert(call.root, function);
            arguments
                .found
                .insert(call.root, vec![None; call.arguments.len()]);
            for (index, node) in call.arguments.iter().enumerate() {
                arguments.owners.insert(*node, (call.root, index));
            }
        }
        if functions.is_empty() {
            return Self::default();
        }
        let Ok(()) = arguments.visit_translation_unit(unit);
        let calls = arguments
            .found
            .into_iter()
            .filter_map(|(root, slots)| {
                let arguments = slots.into_iter().collect::<Option<Vec<_>>>()?;
                Some((
                    root,
                    Rc::new(LibraryCall {
                        function: functions[&root],
                        arguments,
                    }),
                ))
            })
            .collect();
        Self { calls }
    }

    pub(super) fn at(&self, root: NodeId) -> Option<Rc<LibraryCall>> {
        self.calls.get(&root).cloned()
    }
}

impl Lowerer {
    pub(super) fn library_call(
        &mut self,
        e: &Expr,
        call: &LibraryCall,
    ) -> Result<Option<Operand>, ResolveError> {
        let Some(signature) = self.types.entities.ty(&call.function) else {
            return Ok(None);
        };
        let Some((returned, parameters, false, true)) = self.types.ctypes.function_parts(signature)
        else {
            return Ok(None);
        };
        let parameters = parameters.to_vec();
        let expected = self.result(e)?;
        if parameters.len() != call.arguments.len()
            || self.types.ctypes.unqualified(returned) != self.types.ctypes.unqualified(expected)
        {
            return Ok(None);
        }
        let mut conversions = Vec::with_capacity(parameters.len());
        for (argument, parameter) in call.arguments.iter().zip(parameters) {
            let from = self.result(argument)?;
            let to = self.types.ctypes.adjust_parameter(parameter);
            let Ok(conversion) =
                self.types
                    .ctypes
                    .classify_conversion(from, to, ConversionContext::Arg, false)
            else {
                return Ok(None);
            };
            conversions.push((conversion.kind, to));
        }
        let mut lowered = Vec::with_capacity(conversions.len());
        for (argument, (kind, to)) in call.arguments.iter().zip(conversions) {
            let value = self.expr(argument)?;
            lowered.push(
                self.apply_conversion(kind, value, to, ConversionReason::Arg)?
                    .value,
            );
        }
        let ty = self.types.ir_type(signature);
        self.lowered_call(
            e,
            Callee::Direct(call.function),
            signature,
            (returned, ty, lowered),
        )
        .map(Some)
    }
}
