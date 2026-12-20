use crate::interp::{Int, IntType, Interpreter, Outcome, Stop};
use num_bigint::BigInt;
use slate_ir::{Function, Module};

const EXHAUSTIVE_BITS: u32 = 16;
const EDGE_LIMIT: usize = 4096;

pub struct Options {
    pub random: usize,
    pub seed: u64,
}

pub enum Verdict {
    Refines {
        inputs: usize,
        inconclusive: usize,
    },
    Violation {
        input: Vec<Int>,
        source: Outcome,
        target: Outcome,
    },
    Inconclusive(String),
    Mismatch(String),
}

enum Judgement {
    Refines,
    Inconclusive(String),
    Violation,
}

fn judge(source: &Outcome, target: &Outcome) -> Judgement {
    let inconclusive = |stop: &Stop| match stop {
        Stop::Unsupported(what) => Some(what.clone()),
        Stop::OutOfFuel => Some("out of fuel".to_owned()),
        Stop::Ub { .. } | Stop::Trap { .. } => None,
    };
    if let Err(stop) = source {
        if let Some(reason) = inconclusive(stop) {
            return Judgement::Inconclusive(reason);
        }
        if matches!(stop, Stop::Ub { .. }) {
            return Judgement::Refines;
        }
    }
    if let Err(stop) = target
        && let Some(reason) = inconclusive(stop)
    {
        return Judgement::Inconclusive(reason);
    }
    match (source, target) {
        (Ok(expected), Ok(actual)) if expected == actual => Judgement::Refines,
        (Err(Stop::Trap { .. }), Err(Stop::Trap { .. })) => Judgement::Refines,
        _ => Judgement::Violation,
    }
}

struct Rng(u64);

impl Rng {
    fn next(&mut self) -> u64 {
        self.0 = self.0.wrapping_add(0x9e37_79b9_7f4a_7c15);
        let mut z = self.0;
        z = (z ^ (z >> 30)).wrapping_mul(0xbf58_476d_1ce4_e5b9);
        z = (z ^ (z >> 27)).wrapping_mul(0x94d0_49bb_1331_11eb);
        z ^ (z >> 31)
    }

    fn below(&mut self, bound: usize) -> usize {
        (self.next() % bound as u64) as usize
    }

    fn value(&mut self, ty: IntType) -> BigInt {
        let mut bits = BigInt::from(0);
        for _ in 0..ty.width.div_ceil(64) {
            bits = (bits << 64) | BigInt::from(self.next());
        }
        ty.wrap(&bits)
    }
}

fn edges(ty: IntType) -> Vec<BigInt> {
    let width = BigInt::from(ty.width);
    let mut values: Vec<BigInt> = [0, 1, 2, 3, -1, -2]
        .into_iter()
        .map(BigInt::from)
        .chain([
            ty.min(),
            ty.min() + 1,
            ty.max(),
            ty.max() - 1,
            &width - 1,
            width,
            BigInt::from(1) << (ty.width / 2),
            BigInt::from(1) << (ty.width - 1),
        ])
        .filter(|value| ty.fits(value))
        .collect();
    values.sort();
    values.dedup();
    values
}

fn inputs(types: &[IntType], options: &Options) -> Vec<Vec<Int>> {
    let tuple = |values: Vec<BigInt>| -> Vec<Int> {
        values
            .into_iter()
            .zip(types)
            .map(|(value, ty)| Int::new(value, *ty))
            .collect()
    };
    let bits: u32 = types.iter().map(|ty| ty.width).sum();
    if bits <= EXHAUSTIVE_BITS {
        return (0u64..1 << bits)
            .map(|mut index| {
                tuple(
                    types
                        .iter()
                        .map(|ty| {
                            let digit = index & ((1 << ty.width) - 1);
                            index >>= ty.width;
                            ty.wrap(&BigInt::from(digit))
                        })
                        .collect(),
                )
            })
            .collect();
    }
    let mut rng = Rng(options.seed);
    let edges: Vec<Vec<BigInt>> = types.iter().map(|ty| edges(*ty)).collect();
    let product = edges
        .iter()
        .try_fold(1usize, |total, values| total.checked_mul(values.len()))
        .filter(|total| *total <= EDGE_LIMIT);
    let mut out: Vec<Vec<Int>> = match product {
        Some(total) => (0..total)
            .map(|mut index| {
                tuple(
                    edges
                        .iter()
                        .map(|values| {
                            let value = values[index % values.len()].clone();
                            index /= values.len();
                            value
                        })
                        .collect(),
                )
            })
            .collect(),
        None => (0..EDGE_LIMIT)
            .map(|_| {
                tuple(
                    edges
                        .iter()
                        .map(|values| values[rng.below(values.len())].clone())
                        .collect(),
                )
            })
            .collect(),
    };
    for _ in 0..options.random {
        let values = types
            .iter()
            .zip(&edges)
            .map(|(ty, values)| {
                if rng.below(4) == 0 {
                    values[rng.below(values.len())].clone()
                } else {
                    rng.value(*ty)
                }
            })
            .collect();
        out.push(tuple(values));
    }
    out
}

fn defined<'m>(module: &'m Module, name: &str) -> Option<&'m Function> {
    module
        .functions
        .iter()
        .map(|function| &function.value)
        .find(|function| function.name == name && function.body.is_some())
}

fn check_function<'m>(
    source: (&mut Interpreter<'m>, &'m Function),
    target: (&mut Interpreter<'m>, &'m Function),
    options: &Options,
) -> Verdict {
    let ((source, source_function), (target, target_function)) = (source, target);
    let signature = |interpreter: &Interpreter<'m>, function| {
        Ok::<_, Stop>((
            interpreter.parameter_types(function)?,
            interpreter.return_type(function)?,
        ))
    };
    let (parameters, returns) = match signature(source, source_function) {
        Ok(signature) => signature,
        Err(stop) => return Verdict::Inconclusive(stop.to_string()),
    };
    match signature(target, target_function) {
        Ok((target_parameters, target_returns))
            if target_parameters == parameters && target_returns == returns => {}
        Ok(_) => return Verdict::Mismatch("signature differs".to_owned()),
        Err(stop) => return Verdict::Inconclusive(stop.to_string()),
    }
    let inputs = inputs(&parameters, options);
    let mut inconclusive = Vec::new();
    for input in &inputs {
        let expected = source.run(source_function, input.clone());
        let actual = target.run(target_function, input.clone());
        match judge(&expected, &actual) {
            Judgement::Refines => {}
            Judgement::Inconclusive(reason) => inconclusive.push(reason),
            Judgement::Violation => {
                return Verdict::Violation {
                    input: input.clone(),
                    source: expected,
                    target: actual,
                };
            }
        }
    }
    let count = inconclusive.len();
    if count == inputs.len()
        && let Some(reason) = inconclusive.into_iter().next()
    {
        return Verdict::Inconclusive(reason);
    }
    Verdict::Refines {
        inputs: inputs.len(),
        inconclusive: count,
    }
}

pub fn check(source: &Module, target: &Module, options: &Options) -> Vec<(String, Verdict)> {
    let mut source_interpreter = Interpreter::new(source);
    let mut target_interpreter = Interpreter::new(target);
    source
        .functions
        .iter()
        .map(|function| &function.value)
        .filter(|function| function.body.is_some())
        .map(|function| {
            let verdict = match defined(target, &function.name) {
                Some(target_function) => check_function(
                    (&mut source_interpreter, function),
                    (&mut target_interpreter, target_function),
                    options,
                ),
                None => Verdict::Mismatch("not defined in target".to_owned()),
            };
            (function.name.clone(), verdict)
        })
        .collect()
}
