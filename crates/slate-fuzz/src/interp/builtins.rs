use super::memory::Pointer;
use super::{
    Byte, FastInt, Function, Interpreter, Provenance, Stop, UbKind, Val, ValOutcome, Value,
    pointer_width, site, unsupported,
};

impl<'m> Interpreter<'m> {
    /// Runs a bodiless function the compiler defines, or returns `None`.
    pub(super) fn builtin(
        &mut self,
        value: &Value,
        function: &Function,
        arguments: &[Val],
    ) -> Option<ValOutcome> {
        let name = function.name.as_str();
        let at = || site(value, name);
        Some(match name {
            "__builtin_trap" => Err(Stop::Trap { at: at() }),
            "__builtin_unreachable" => Err(Stop::Ub {
                kind: UbKind::Unreachable,
                at: at(),
            }),
            "alloca" | "_alloca" | "__builtin_alloca" | "__builtin_alloca_uninitialized" => {
                let [Val::Int(size)] = arguments else {
                    return Some(unsupported(format!("arguments of {name}")));
                };
                self.alloca(value, size, None)
            }
            "__builtin_alloca_with_align"
            | "__builtin_alloca_with_align_uninitialized"
            | "__builtin_alloca_with_align_and_max" => {
                let [Val::Int(size), Val::Int(bits), ..] = arguments else {
                    return Some(unsupported(format!("arguments of {name}")));
                };
                self.alloca(value, size, Some(bits))
            }
            "_Block_copy" => match arguments {
                [Val::Ptr(block)] => self.copy_block(*block, at()),
                _ => unsupported(format!("arguments of {name}")),
            },
            "_Block_release" => Ok(None),
            _ => return None,
        })
    }

    fn alloca(
        &mut self,
        value: &Value,
        size: &FastInt,
        align_bits: Option<&FastInt>,
    ) -> ValOutcome {
        let layout = self.module.alloca;
        let length = |int: &FastInt| {
            u64::try_from(int.to_bigint()).map_err(|_| Stop::Unsupported("alloca size".into()))
        };
        let size = length(size)?;
        let (padding, align) = match align_bits {
            Some(bits) => (0, (length(bits)? / 8).max(layout.alignment)),
            None => (layout.padding, layout.alignment),
        };
        self.memory_dirty = true;
        let alloc = self.memory.alloca(size, padding, align, Byte::UNINIT)?;
        self.frame.allocas.push(alloc);
        Ok(Some(Val::Ptr(Pointer {
            prov: Some(Provenance::Alloc(alloc)),
            offset: 0,
            width: pointer_width(self.module, &value.ty)?,
        })))
    }

    pub(super) fn free_allocas(&mut self) {
        let allocas = std::mem::take(&mut self.frame.allocas);
        if let Some(&first) = allocas.first() {
            self.memory.pop_stack(first);
        }
        for alloc in allocas {
            self.memory.free(alloc);
        }
    }
}
