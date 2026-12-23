use super::library::is_library_function;
use super::memory::{GlobalSlot, Pointer};
use super::{
    BindingId, Function, Interpreter, Module, Observer, Place, PlaceKind, Stop, UbKind, Val, Value,
    site, unsupported,
};
use slate_ir::SymbolAttributes;
use std::collections::HashMap;

fn symbol_name<'m>(name: &'m str, symbol: &'m SymbolAttributes) -> &'m str {
    symbol.asm_name.as_deref().unwrap_or(name)
}

enum Symbol<'m> {
    Defined(BindingId),
    Refers(&'m str),
}

/// Maps each alias, `weakref` and renamed declaration to the definition that
/// the linker binds it to.
pub(super) fn bound_symbols(module: &Module) -> HashMap<BindingId, BindingId> {
    let refers = |symbol: &SymbolAttributes| {
        symbol.alias.is_some() || symbol.weakref.is_some() || symbol.asm_name.is_some()
    };
    let globals = module.globals.iter().map(|global| {
        let defined = global.definition || global.common;
        (
            global.variable.id,
            global.variable.name.as_str(),
            &global.symbol,
            defined,
        )
    });
    let functions = module.functions.iter().map(|function| {
        let defined = function.body.is_some();
        (
            function.value.id,
            function.name.as_str(),
            &function.symbol,
            defined,
        )
    });
    let declarations: Vec<_> = globals.chain(functions).collect();
    if !declarations.iter().any(|(_, _, symbol, _)| refers(symbol)) {
        return HashMap::new();
    }
    let mut symbols = HashMap::new();
    for &(id, name, symbol, defined) in &declarations {
        let name = symbol_name(name, symbol);
        if let Some(target) = &symbol.alias {
            symbols.insert(name, Symbol::Refers(target));
        } else if defined {
            symbols.insert(name, Symbol::Defined(id));
        }
    }
    let mut bound = HashMap::new();
    for &(id, name, symbol, defined) in &declarations {
        if defined && symbol.alias.is_none() {
            continue;
        }
        let mut name = match &symbol.weakref {
            Some(target) => target,
            None => symbol_name(name, symbol),
        };
        for _ in 0..declarations.len() {
            match symbols.get(name) {
                Some(Symbol::Refers(target)) => name = target,
                Some(Symbol::Defined(target)) => {
                    bound.insert(id, *target);
                    break;
                }
                None => break,
            }
        }
    }
    bound
}

impl<'m> Interpreter<'m> {
    pub(super) fn bind_global_symbols(&mut self) {
        for global in &self.module.globals {
            let id = global.variable.id;
            if let Some(target) = self.bound_symbols.get(&id) {
                if let Some(slot) = self.memory.globals.get(target).cloned() {
                    self.memory.globals.insert(id, slot);
                }
            } else if !global.definition
                && !global.common
                && (global.symbol.weak || global.symbol.weakref.is_some())
            {
                self.memory.globals.insert(id, GlobalSlot::Null);
            }
        }
    }

    fn is_undefined_weak(&self, id: BindingId) -> bool {
        match self.functions.get(&id) {
            Some(function) => is_undefined_weak_function(function),
            None => matches!(self.memory.globals.get(&id), Some(GlobalSlot::Null)),
        }
    }

    pub(super) fn null_symbol(&self, place: &Place, width: u32) -> Option<Val> {
        let PlaceKind::Binding(id) = place.kind else {
            return None;
        };
        self.is_undefined_weak(id).then_some(Val::Ptr(Pointer {
            prov: None,
            offset: 0,
            width,
        }))
    }

    /// The function that a call to `function` runs.
    pub(super) fn call_target(
        &mut self,
        function: &'m Function,
        value: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<&'m Function, Stop> {
        if let Some(resolver) = &function.symbol.ifunc {
            return self.resolve_ifunc(function, resolver, value, obs);
        }
        if is_undefined_weak_function(function) {
            return Err(Stop::Ub {
                kind: UbKind::NullDeref,
                at: site(value, "call"),
            });
        }
        Ok(function)
    }

    fn resolve_ifunc(
        &mut self,
        function: &'m Function,
        resolver: &'m str,
        value: &'m Value,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<&'m Function, Stop> {
        let resolver = self.module.functions.iter().find(|candidate| {
            candidate.body.is_some() && symbol_name(&candidate.name, &candidate.symbol) == resolver
        });
        let missing = || Stop::Unsupported(format!("ifunc resolver of @{}", function.name));
        let resolver = &resolver.ok_or_else(missing)?.value;
        let Some(Val::Ptr(implementation)) = self.call(resolver, Vec::new(), &[], obs)? else {
            return Err(missing());
        };
        let id = self
            .memory
            .resolve_function(implementation, site(value, "ifunc"))?;
        match self.functions.get(&id) {
            Some(implementation) if implementation.symbol.ifunc.is_none() => Ok(implementation),
            _ => unsupported(format!("ifunc implementation of @{}", function.name)),
        }
    }

    pub(super) fn run_constructors(
        &mut self,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        for index in 0..self.constructors.len() {
            self.call(self.constructors[index], Vec::new(), &[], obs)?;
        }
        Ok(())
    }
}

fn is_undefined_weak_function(function: &Function) -> bool {
    function.body.is_none()
        && !is_library_function(&function.name)
        && function.symbol.ifunc.is_none()
        && (function.symbol.weak || function.symbol.weakref.is_some())
}

pub(super) fn constructors(module: &Module) -> Vec<&Function> {
    let mut constructors: Vec<(u32, &Function)> = module
        .functions
        .iter()
        .filter(|function| function.body.is_some())
        .filter_map(|function| Some((function.semantics.constructor?, &function.value)))
        .collect();
    constructors.sort_by_key(|(priority, _)| *priority);
    constructors
        .into_iter()
        .map(|(_, function)| function)
        .collect()
}
