use super::error::ExitStatus;
use super::memory::{Pointer, encode_ptr};
use super::{
    AllocId, BigInt, BindingId, Byte, FastInt, Flow, IntType, Interpreter, Observer, Provenance,
    Site, Span, Statement, Stop, Val, ValOutcome, Value, unsupported,
};
use slate_ir::{Evaluation, SehHandler, SehIntrinsic};

const NONCONTINUABLE: u32 = 1;
const NONCONTINUABLE_EXCEPTION: u32 = 0xC000_0025;
const MAXIMUM_PARAMETERS: u64 = 15;

#[derive(Clone, Copy)]
struct Filter<'m> {
    frame: usize,
    filter: &'m Evaluation,
}

#[derive(Clone, Copy)]
struct Exception {
    code: u32,
    information: Option<Pointer>,
}

#[derive(Default)]
pub(super) struct SehState<'m> {
    filters: Vec<Filter<'m>>,
    active: Vec<Exception>,
    abnormal: Vec<bool>,
}

/// What a non-local exit restores in the frame that receives it.
pub(super) struct Landing {
    scopes: usize,
    old: usize,
    sequencing: usize,
    cleanups: usize,
    depth: u32,
    active: usize,
    abnormal: usize,
}

impl<'m> Interpreter<'m> {
    pub(super) fn landing(&self) -> Landing {
        Landing {
            scopes: self.frame.scopes.len(),
            old: self.frame.old.len(),
            sequencing: self.frame.sequencing.depth(),
            cleanups: self.cleanups.len(),
            depth: self.depth,
            active: self.seh.active.len(),
            abnormal: self.seh.abnormal.len(),
        }
    }

    pub(super) fn land(&mut self, landing: &Landing) {
        while self.frame.scopes.len() > landing.scopes {
            self.frame.pop_scope(&mut self.memory);
        }
        self.frame.old.truncate(landing.old);
        self.frame.sequencing.leave(landing.sequencing);
        self.cleanups.truncate(landing.cleanups);
        self.depth = landing.depth;
        self.seh.active.truncate(landing.active);
        self.seh.abnormal.truncate(landing.abnormal);
    }

    pub(super) fn seh_try(
        &mut self,
        id: BindingId,
        body: &'m [Span<Statement>],
        handler: &'m SehHandler,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<Flow, Stop> {
        let landing = self.landing();
        match handler {
            SehHandler::Except {
                filter,
                body: handler,
            } => {
                let target = self.seh.filters.len();
                self.seh.filters.push(Filter {
                    frame: self.callers.len(),
                    filter,
                });
                let result = self.scoped_block(body, obs);
                self.seh.filters.truncate(target);
                match result {
                    Err(Stop::Unwind {
                        target: unwinding,
                        code,
                    }) if unwinding == target => {
                        self.land(&landing);
                        self.seh.active.push(Exception {
                            code,
                            information: None,
                        });
                        let result = self.scoped_block(handler, obs);
                        self.seh.active.truncate(landing.active);
                        result
                    }
                    Ok(Flow::Leave(left)) if left == id => Ok(Flow::Next),
                    result => result,
                }
            }
            SehHandler::Finally(handler) => {
                let result = match self.scoped_block(body, obs) {
                    Ok(Flow::Leave(left)) if left == id => Ok(Flow::Next),
                    result => result,
                };
                let abnormal = match &result {
                    Ok(Flow::Next) => false,
                    Ok(_) | Err(Stop::Unwind { .. } | Stop::Longjmp { .. }) => true,
                    Err(_) => return result,
                };
                self.land(&landing);
                self.seh.abnormal.push(abnormal);
                let handled = self.scoped_block(handler, obs);
                self.seh.abnormal.truncate(landing.abnormal);
                match handled? {
                    Flow::Next => result,
                    flow => Ok(flow),
                }
            }
        }
    }

    pub(super) fn seh_value(&mut self, value: &Value, intrinsic: SehIntrinsic) -> ValOutcome {
        match intrinsic {
            SehIntrinsic::AbnormalTermination => {
                let abnormal = self.seh.abnormal.last().copied().unwrap_or(false);
                self.integer(value, &BigInt::from(u8::from(abnormal)))
            }
            SehIntrinsic::ExceptionCode => match self.seh.active.last() {
                Some(exception) => self.integer(value, &BigInt::from(exception.code)),
                None => unsupported("exception code outside a handler"),
            },
            SehIntrinsic::ExceptionInfo => match self.seh.active.last() {
                Some(Exception {
                    information: Some(information),
                    ..
                }) => Ok(Some(Val::Ptr(*information))),
                _ => unsupported("exception information outside a filter"),
            },
        }
    }

    pub(super) fn raise_exception(
        &mut self,
        operands: &[Val],
        at: &Site,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        let [
            Val::Int(code),
            Val::Int(flags),
            Val::Int(count),
            Val::Ptr(arguments),
        ] = operands
        else {
            return unsupported("arguments of RaiseException");
        };
        let low = |int: &FastInt| u32::try_from(int.to_bigint() & BigInt::from(u32::MAX));
        let word = self.module.target.pointer.size_bytes;
        let count = low(count).map_or(0, u64::from).min(MAXIMUM_PARAMETERS);
        let parameters = if arguments.is_null() {
            Vec::new()
        } else {
            self.read_bytes(*arguments, count * word, at)?
        };
        let code = low(code).unwrap_or(0) & !0x1000_0000;
        let flags = low(flags).unwrap_or(0) & NONCONTINUABLE;
        self.dispatch_exception(code, flags, &parameters, at, obs)
    }

    fn dispatch_exception(
        &mut self,
        code: u32,
        flags: u32,
        parameters: &[Byte],
        at: &Site,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        self.burn()?;
        if self.depth == super::MAX_DEPTH {
            return Err(Stop::OutOfFuel);
        }
        let (information, objects) = self.exception_objects(code, flags, parameters, at)?;
        self.depth += 1;
        let result = self.run_filters(code, information, obs);
        self.depth -= 1;
        for object in objects {
            self.memory.free(object);
        }
        result?;
        if flags & NONCONTINUABLE != 0 {
            let code = NONCONTINUABLE_EXCEPTION;
            return self.dispatch_exception(code, NONCONTINUABLE, &[], at, obs);
        }
        Ok(())
    }

    /// Asks the active filters, innermost first, and then unwinds to the one
    /// that accepts. Returns when a filter continues execution.
    fn run_filters(
        &mut self,
        code: u32,
        information: Pointer,
        obs: &mut Option<&mut dyn Observer>,
    ) -> Result<(), Stop> {
        for target in (0..self.seh.filters.len()).rev() {
            let Filter { frame, filter } = self.seh.filters[target];
            self.swap_frame(frame);
            let sequencing = std::mem::take(&mut self.frame.sequencing);
            self.seh.active.push(Exception {
                code,
                information: Some(information),
            });
            let active = self.seh.active.len();
            let disposition = self.evaluation(filter, obs);
            let disposition = disposition.and_then(|value| self.disposition(value, &filter.value));
            self.seh.active.truncate(active - 1);
            self.frame.sequencing = sequencing;
            self.swap_frame(frame);
            match disposition? {
                0 => {}
                1.. => return Err(Stop::Unwind { target, code }),
                _ => return Ok(()),
            }
        }
        Err(Stop::Exit(ExitStatus::Exception(code)))
    }

    fn swap_frame(&mut self, frame: usize) {
        if let Some(caller) = self.callers.get_mut(frame) {
            std::mem::swap(&mut self.frame, caller);
        }
    }

    fn disposition(&mut self, value: Option<Val>, filter: &Value) -> Result<i32, Stop> {
        let Some(value) = value else {
            return unsupported("void exception filter");
        };
        let int = self.as_int(value, &filter.ty)?;
        let long = IntType {
            width: 32,
            signed: true,
            boolean: false,
            bit_precise: false,
        };
        Ok(i32::try_from(int.convert_to(long).to_bigint()).unwrap_or(0))
    }

    /// Builds `EXCEPTION_POINTERS`, `EXCEPTION_RECORD` and an opaque `CONTEXT`.
    fn exception_objects(
        &mut self,
        code: u32,
        flags: u32,
        parameters: &[Byte],
        at: &Site,
    ) -> Result<(Pointer, [AllocId; 3]), Stop> {
        const CONTEXT_BYTES: u64 = 1232;
        let word = self.module.target.pointer.size_bytes;
        let width = word as u32 * 8;
        self.memory_dirty = true;
        let header = (12 + 2 * word).next_multiple_of(word);
        let size = header + MAXIMUM_PARAMETERS * word;
        let record = self.memory.alloc(size, word, Byte::UNINIT, false)?;
        let context = self.memory.alloc(CONTEXT_BYTES, 16, Byte::UNINIT, false)?;
        let pointers = self.memory.alloc(2 * word, word, Byte::UNINIT, false)?;
        let pointer = |alloc, offset: u64| Pointer {
            prov: Some(Provenance::Alloc(alloc)),
            offset: i128::from(offset),
            width,
        };
        let long = |value: u32| value.to_le_bytes().map(Byte::bits);
        self.write_bytes(pointer(record, 0), &long(code), at)?;
        self.write_bytes(pointer(record, 4), &long(flags), at)?;
        let zeros = vec![Byte::zero(); 2 * word as usize];
        self.write_bytes(pointer(record, 8), &zeros, at)?;
        let count = (parameters.len() as u64 / word) as u32;
        self.write_bytes(pointer(record, 8 + 2 * word), &long(count), at)?;
        self.write_bytes(pointer(record, header), parameters, at)?;
        for (index, target) in [record, context].into_iter().enumerate() {
            let endian = self.module.target.endian;
            let address = encode_ptr(pointer(target, 0), word as usize, endian);
            self.write_bytes(pointer(pointers, index as u64 * word), &address, at)?;
        }
        Ok((pointer(pointers, 0), [record, context, pointers]))
    }
}
