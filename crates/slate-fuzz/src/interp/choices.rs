use super::{Byte, FastInt, FloatVal, Function, Int};
use super::{IntType, Interpreter, Outcome, RefineResult, Scalar, Stop, Val};
use num_bigint::BigInt;
use slate_ir::{FloatType, Type};

const MAX_ALTERNATIVES: usize = 1024;
const EXHAUSTIVE_BITS: u32 = 8;

#[derive(Debug, Clone, Default)]
pub(super) struct Choices {
    script: Vec<(usize, usize)>,
    cursor: usize,
    sampled: bool,
}

impl Choices {
    pub(super) fn pick(&mut self, options: usize) -> usize {
        if self.cursor == self.script.len() {
            self.script.push((0, options));
        }
        let (picked, _) = self.script[self.cursor];
        self.cursor += 1;
        picked
    }

    pub(super) fn mark_sampled(&mut self) {
        self.sampled = true;
    }

    fn sample(&mut self, options: usize) -> usize {
        self.sampled = true;
        self.pick(options)
    }

    fn advance(&mut self) -> bool {
        self.cursor = 0;
        while let Some((picked, options)) = self.script.pop() {
            if picked + 1 < options {
                self.script.push((picked + 1, options));
                return true;
            }
        }
        false
    }

    pub(super) fn int(&mut self, ty: IntType) -> FastInt {
        let value = if ty.width <= EXHAUSTIVE_BITS {
            ty.wrap(&BigInt::from(self.pick(1 << ty.width)))
        } else {
            let edges = [
                BigInt::from(0),
                BigInt::from(1),
                ty.wrap(&BigInt::from(-1)),
                ty.min(),
                ty.max(),
            ];
            edges[self.sample(edges.len())].clone()
        };
        FastInt::from_int(&Int::new(value, ty))
    }

    pub(super) fn fill(&mut self, bytes: &mut [Byte]) {
        const EDGES: [u8; 5] = [0, 0xFF, 1, 0x7F, 0x80];
        let fill = match bytes.iter().filter(|byte| **byte == Byte::Undef).count() {
            0 => return,
            1 => self.pick(256) as u8,
            _ => EDGES[self.sample(EDGES.len())],
        };
        for byte in bytes.iter_mut().filter(|byte| **byte == Byte::Undef) {
            *byte = Byte::bits(fill);
        }
    }

    fn float(&mut self, format: FloatType) -> FloatVal {
        let edges = super::float_edges(format);
        edges[self.sample(edges.len())]
    }
}

impl<'m> Interpreter<'m> {
    pub(super) fn force(&mut self, val: Val, ty: &Type) -> Result<Val, Stop> {
        if !matches!(val, Val::Undefined) {
            return Ok(val);
        }
        if let Ok(int) = self.int_type(ty) {
            return Ok(Val::Int(self.memory.choices.int(int)));
        }
        if let Ok(format) = self.float_type(ty) {
            return Ok(Val::Float(self.memory.choices.float(format)));
        }
        super::unsupported(format!("undefined value of type {ty}"))
    }

    pub(super) fn truth(&mut self, val: &Val) -> Result<bool, Stop> {
        match val {
            Val::Undefined => Ok(self.memory.choices.pick(2) == 1),
            val => val.is_true(),
        }
    }

    pub(super) fn force_compared(
        &mut self,
        left: Val,
        right: Val,
        ty: &Type,
    ) -> Result<(Val, Val), Stop> {
        let other = match (&left, &right) {
            (Val::Undefined, Val::Undefined) => None,
            (Val::Undefined, other) | (other, Val::Undefined) => Some(other.clone()),
            _ => return Ok((left, right)),
        };
        let Ok(int) = self.int_type(ty) else {
            return Ok((self.force(left, ty)?, self.force(right, ty)?));
        };
        let at = |value: BigInt| Val::Int(FastInt::from_int(&Int::new(value, int)));
        let other = match other {
            Some(other) => other,
            None => {
                let edges = [int.min(), int.max()];
                at(edges[self.memory.choices.pick(2)].clone())
            }
        };
        let chosen = match self.memory.choices.pick(3) {
            0 => other.clone(),
            1 => at(int.min()),
            _ => at(int.max()),
        };
        Ok(match (&left, &right) {
            (Val::Undefined, _) => (chosen, other),
            _ => (other, chosen),
        })
    }

    pub(super) fn explore(&mut self, function: &'m Function, arguments: &[Scalar]) -> RefineResult {
        let traced = self.trace.is_some();
        self.memory.choices = Choices::default();
        let mut result = self.run_once(function, arguments, traced);
        if self.memory.choices.script.is_empty() {
            return result;
        }
        let mut contractible = self.saw_contractible;
        let mut fuel = self.fuel;
        while self.memory.choices.advance() {
            if result.alternatives.len() == MAX_ALTERNATIVES || fuel == 0 {
                self.memory.choices.sampled = true;
                break;
            }
            let alternative = self.run_once(function, arguments, traced);
            fuel = fuel.saturating_sub(super::FUEL - self.fuel);
            contractible |= self.saw_contractible;
            result.alternatives.push(alternative);
        }
        self.saw_contractible = contractible;
        result.sampled = self.memory.choices.sampled;
        result
    }

    fn run_once(
        &mut self,
        function: &'m Function,
        arguments: &[Scalar],
        traced: bool,
    ) -> RefineResult {
        self.trace = traced.then(Vec::new);
        let outcome = self.run_inner(function, arguments, &mut None);
        let globals = if traced && outcome.is_ok() {
            self.snapshot_globals()
        } else {
            Vec::new()
        };
        RefineResult {
            outcome,
            globals,
            trace: self.trace.take().unwrap_or_default(),
            alternatives: Vec::new(),
            sampled: false,
        }
    }
}

pub(super) fn merge(result: RefineResult) -> Outcome {
    if result.alternatives.is_empty() && !result.sampled {
        return result.outcome;
    }
    let show = |outcome: &Outcome| match outcome {
        Ok(value) => format!("return {value}"),
        Err(stop) => stop.to_string(),
    };
    let mut seen = vec![show(&result.outcome)];
    for alternative in &result.alternatives {
        let text = show(&alternative.outcome);
        if !seen.contains(&text) {
            seen.push(text);
        }
    }
    if seen.len() == 1 && !result.sampled {
        return result.outcome;
    }
    const SHOWN: usize = 4;
    let more = result.sampled || seen.len() > SHOWN;
    seen.truncate(SHOWN);
    Err(Stop::Unspecified(format!(
        "{}{}",
        seen.join(" | "),
        if more { " | ..." } else { "" }
    )))
}
