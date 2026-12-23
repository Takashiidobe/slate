use super::memory::Pointer;
use super::{
    AllocId, BindingId, Byte, Function, Interpreter, Module, Provenance, Site, Span, Statement,
    Stop, Type, Val, ValOutcome, Value, pointer_width, resolve_type, unsupported,
};
use slate_ir::{BlockLiteral, NestedFunction, VariableExtent};
use std::collections::HashMap;

/// The variables of the enclosing function that a called function sees.
#[derive(Debug, Clone, Default)]
pub(super) struct Environment {
    pub(super) locals: Vec<(BindingId, AllocId)>,
    pub(super) extents: Vec<(BindingId, u64)>,
}

#[derive(Clone)]
pub(super) struct Closure<'m> {
    environment: Environment,
    block: Option<&'m BlockLiteral>,
}

pub(super) fn collect_nested<'m>(
    body: &'m [Span<Statement>],
    nested: &mut HashMap<BindingId, &'m NestedFunction>,
) {
    for span in body {
        match &span.value {
            Statement::NestedFunction(function) => {
                nested.insert(function.function.id, function);
            }
            Statement::Block(body)
            | Statement::Defer(body)
            | Statement::LabeledBlock { body, .. }
            | Statement::MacroExpansion { body, .. }
            | Statement::While { body, .. }
            | Statement::DoWhile { body, .. }
            | Statement::For { body, .. }
            | Statement::Switch { body, .. }
            | Statement::Case { body, .. }
            | Statement::Default { body, .. }
            | Statement::Label { body, .. } => collect_nested(body, nested),
            Statement::If {
                then_body,
                else_body,
                ..
            } => {
                collect_nested(then_body, nested);
                if let Some(else_body) = else_body {
                    collect_nested(else_body, nested);
                }
            }
            _ => {}
        }
    }
}

fn captured_extents(module: &Module, ty: &Type, found: &mut Vec<BindingId>) -> Result<(), Stop> {
    match resolve_type(module, ty)? {
        Type::VariableArray { element, extent } => {
            if let VariableExtent::Captured(id) = extent {
                found.push(*id);
            }
            captured_extents(module, element, found)
        }
        Type::Array { element, .. } => captured_extents(module, element, found),
        Type::Pointer { pointee, .. } => match &**pointee {
            Type::Array { .. } | Type::VariableArray { .. } => {
                captured_extents(module, pointee, found)
            }
            _ => Ok(()),
        },
        _ => Ok(()),
    }
}

impl<'m> Interpreter<'m> {
    pub(super) fn register_nested(&mut self, body: &'m [Span<Statement>]) {
        let mut nested = HashMap::new();
        collect_nested(body, &mut nested);
        for (id, nested) in nested {
            self.functions.insert(id, &nested.function);
            self.nested.insert(id, nested);
        }
    }

    /// The variables `function` captures, for a call from the current frame.
    pub(super) fn environment(&self, function: BindingId) -> Result<Environment, Stop> {
        if let Some(closure) = self.closures.get(&function) {
            return Ok(closure.environment.clone());
        }
        let Some(nested) = self.nested.get(&function) else {
            return Ok(Environment::default());
        };
        let mut environment = Environment::default();
        for capture in &nested.captures {
            if let Some(&alloc) = self.frame.locals.get(&capture.id) {
                environment.locals.push((capture.id, alloc));
            }
            self.capture_extents(&capture.ty, &mut environment)?;
        }
        Ok(environment)
    }

    fn capture_extents(&self, ty: &Type, environment: &mut Environment) -> Result<(), Stop> {
        let mut extents = Vec::new();
        captured_extents(self.module, ty, &mut extents)?;
        for id in extents {
            environment.extents.push((id, self.extent(id)?));
        }
        Ok(())
    }

    fn new_closure(&mut self, function: &'m Function, closure: Closure<'m>) -> BindingId {
        let id = BindingId(u32::MAX - self.closures.len() as u32);
        self.functions.insert(id, function);
        self.closures.insert(id, closure);
        id
    }

    /// The identity a function has when its address is taken. A nested function
    /// that captures variables gets a trampoline for the current frame.
    pub(super) fn function_identity(&mut self, function: BindingId) -> Result<BindingId, Stop> {
        let Some(&nested) = self.nested.get(&function) else {
            return Ok(function);
        };
        if nested.captures.is_empty() {
            return Ok(function);
        }
        if let Some(&trampoline) = self.frame.trampolines.get(&function) {
            return Ok(trampoline);
        }
        let closure = Closure {
            environment: self.environment(function)?,
            block: None,
        };
        let trampoline = self.new_closure(&nested.function, closure);
        self.frame.trampolines.insert(function, trampoline);
        Ok(trampoline)
    }

    pub(super) fn block_literal(&mut self, value: &Value, block: &'m BlockLiteral) -> ValOutcome {
        let mut environment = Environment::default();
        for capture in &block.captures {
            self.capture_extents(&capture.ty, &mut environment)?;
            let alloc = self.lookup_binding(capture.id)?;
            let alloc = if capture.by_reference {
                alloc
            } else {
                let copy = self.copy_object(alloc)?;
                self.frame.record_alloc(copy);
                copy
            };
            environment.locals.push((capture.id, alloc));
        }
        let closure = Closure {
            environment,
            block: Some(block),
        };
        let id = self.new_closure(&block.function, closure);
        Ok(Some(Val::Ptr(Pointer {
            prov: Some(Provenance::Function(id)),
            offset: 0,
            width: pointer_width(self.module, &value.ty)?,
        })))
    }

    fn copy_object(&mut self, original: AllocId) -> Result<AllocId, Stop> {
        let Some(object) = self.memory.get(original).filter(|object| object.live) else {
            return unsupported("capture of a dead variable");
        };
        let (bytes, align) = (
            object.bytes.clone(),
            object.base_addr & object.base_addr.wrapping_neg(),
        );
        self.memory_dirty = true;
        let copy = self
            .memory
            .alloc(bytes.len() as u64, align.max(1), Byte::UNINIT, false)?;
        if let Some(object) = self.memory.get_mut(copy) {
            object.bytes = bytes;
        }
        Ok(copy)
    }

    /// Moves a block to the heap, with the `__block` variables it refers to.
    pub(super) fn copy_block(&mut self, pointer: Pointer, at: Site) -> ValOutcome {
        if pointer.is_null() {
            return Ok(Some(Val::Ptr(pointer)));
        }
        let id = self.memory.resolve_function(pointer, at)?;
        let Some(closure) = self.closures.get(&id).cloned() else {
            return unsupported("copy of a pointer that is not a block");
        };
        let Some(block) = closure.block.filter(|block| !block.captures.is_empty()) else {
            return Ok(Some(Val::Ptr(pointer)));
        };
        let mut environment = closure.environment;
        for (capture, (_, alloc)) in block.captures.iter().zip(&mut environment.locals) {
            if capture.by_reference {
                if let Some(variable) = self.memory.get_mut(*alloc) {
                    variable.on_heap = true;
                }
            } else {
                *alloc = self.copy_object(*alloc)?;
            }
        }
        let closure = Closure {
            environment,
            block: closure.block,
        };
        let id = self.new_closure(&block.function, closure);
        Ok(Some(Val::Ptr(Pointer {
            prov: Some(Provenance::Function(id)),
            ..pointer
        })))
    }
}
