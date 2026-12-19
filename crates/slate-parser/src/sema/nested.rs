use super::expression::Lowerer;
use super::hir::{CheckedStatements, NestedScope};
use super::names::ItemResolution;
use super::numeric::ResolveError;
use crate::ast::{FunctionDefinition, NodeId, Span};
use crate::ir::*;
use foldhash::{HashMap, HashSet};

pub(super) fn nested_scopes(
    names: &NameResolution,
    item: &ItemResolution,
) -> Result<Vec<NestedScope>, ResolveError> {
    item.nested_references
        .iter()
        .map(|(node, uses)| {
            let id = *names
                .declarations
                .get(node)
                .ok_or(ResolveError::Internal("nested function binding"))?;
            let range = names
                .nested_function_ranges
                .get(node)
                .cloned()
                .ok_or(ResolveError::Internal("nested function binding range"))?;
            let mut seen = HashSet::default();
            let references = names.references[uses.clone()]
                .iter()
                .map(|r| r.binding)
                .filter(|id| seen.insert(*id))
                .collect();
            Ok(NestedScope {
                id,
                range,
                references,
            })
        })
        .collect()
}

impl Lowerer {
    fn nested_captures(&self, id: BindingId) -> Vec<BindingId> {
        let functions = &self.nested_functions;
        let index: HashMap<BindingId, usize> = functions
            .iter()
            .enumerate()
            .map(|(index, scope)| (scope.id, index))
            .collect();
        let mut captures: Vec<Vec<BindingId>> = functions
            .iter()
            .map(|scope| {
                scope
                    .references
                    .iter()
                    .copied()
                    .filter(|id| !scope.range.contains(&id.0) && self.is_local_object(*id))
                    .collect()
            })
            .collect();
        let mut changed = true;
        while changed {
            changed = false;
            for (caller, scope) in functions.iter().enumerate() {
                for callee in scope.references.iter().filter_map(|id| index.get(id)) {
                    for capture in captures[*callee].clone() {
                        if !scope.range.contains(&capture.0) && !captures[caller].contains(&capture)
                        {
                            captures[caller].push(capture);
                            changed = true;
                        }
                    }
                }
            }
        }
        index
            .get(&id)
            .map(|index| std::mem::take(&mut captures[*index]))
            .unwrap_or_default()
    }

    pub(super) fn nested_function(
        &mut self,
        node: NodeId,
        site: &Span<()>,
        body: &CheckedStatements,
        function: &FunctionDefinition,
    ) -> Result<NestedFunction, ResolveError> {
        let enclosing = (
            std::mem::take(&mut self.ms_asm_return),
            std::mem::take(&mut self.function_target),
            self.in_naked_function,
            self.types.function_names.take(),
            self.return_type,
            self.in_function,
        );
        let lowered = self.function_definition(node, site, function, body, false, true);
        (
            self.ms_asm_return,
            self.function_target,
            self.in_naked_function,
            self.types.function_names,
            self.return_type,
            self.in_function,
        ) = enclosing;
        let function = lowered?.value;
        let captures = self
            .nested_captures(function.id)
            .into_iter()
            .map(|id| {
                let c = self
                    .types
                    .entities
                    .ty(&id)
                    .ok_or(ResolveError::Internal("captured variable has no type"))?;
                Ok(NestedCapture {
                    id,
                    ty: self.types.object_type(c, "captured variable type")?,
                })
            })
            .collect::<Result<_, ResolveError>>()?;
        Ok(NestedFunction { function, captures })
    }
}
