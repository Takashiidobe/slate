use crate::edges::{boundaries, edges};
use crate::interp::{
    FloatVal, Int, IntType, Interpreter, Outcome, Scalar, ScalarType, Stop, float_edges,
};
use num_bigint::BigInt;
use slate_ir::{FloatType, Function, Module};

const EXHAUSTIVE_BITS: u32 = 16;
const EDGE_LIMIT: usize = 4096;

pub struct Options {
    pub random: usize,
    pub seed: u64,
    pub exhaustive_bits: u32,
    pub edge_limit: usize,
}

impl Options {
    pub fn new(random: usize, seed: u64) -> Self {
        Self {
            random,
            seed,
            exhaustive_bits: EXHAUSTIVE_BITS,
            edge_limit: EDGE_LIMIT,
        }
    }
}

pub enum Verdict {
    Refines {
        inputs: usize,
        inconclusive: usize,
    },
    Violation {
        input: Vec<Scalar>,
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

fn outcome_matches(expected: &Option<Scalar>, actual: &Option<Scalar>) -> bool {
    match (expected, actual) {
        (None, None) => true,
        (Some(a), Some(b)) => a.same_for_refinement(b),
        _ => false,
    }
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
        (Ok(expected), Ok(actual)) if outcome_matches(expected, actual) => Judgement::Refines,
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

    fn int_value(&mut self, ty: IntType) -> BigInt {
        let mut bits = BigInt::from(0);
        for _ in 0..ty.width.div_ceil(64) {
            bits = (bits << 64) | BigInt::from(self.next());
        }
        ty.wrap(&bits)
    }

    fn float_value(&mut self, format: FloatType) -> FloatVal {
        let lo = u128::from(self.next());
        let hi = u128::from(self.next());
        FloatVal::new(format, (hi << 64) | lo)
    }

    fn scalar_value(&mut self, ty: ScalarType) -> Scalar {
        match ty {
            ScalarType::Int(ty) => Scalar::Int(Int::new(self.int_value(ty), ty)),
            ScalarType::Float(format) => Scalar::Float(self.float_value(format)),
        }
    }
}

fn scalar_edges(ty: ScalarType) -> Vec<Scalar> {
    match ty {
        ScalarType::Int(ty) => edges(ty)
            .into_iter()
            .map(|value| Scalar::Int(Int::new(value, ty)))
            .collect(),
        ScalarType::Float(format) => float_edges(format).into_iter().map(Scalar::Float).collect(),
    }
}

fn scalar_boundaries(ty: ScalarType) -> Vec<Scalar> {
    match ty {
        ScalarType::Int(ty) => boundaries(ty)
            .into_iter()
            .map(|value| Scalar::Int(Int::new(value, ty)))
            .collect(),
        ScalarType::Float(format) => float_edges(format).into_iter().map(Scalar::Float).collect(),
    }
}

fn inputs(types: &[ScalarType], options: &Options) -> Vec<Vec<Scalar>> {
    let all_int: Option<Vec<IntType>> = types
        .iter()
        .map(|ty| match ty {
            ScalarType::Int(ty) => Some(*ty),
            ScalarType::Float(_) => None,
        })
        .collect();
    if let Some(int_types) = all_int {
        let bits: u32 = int_types.iter().map(|ty| ty.width).sum();
        if bits <= options.exhaustive_bits {
            return (0u64..1 << bits)
                .map(|mut index| {
                    int_types
                        .iter()
                        .map(|ty| {
                            let digit = index & ((1 << ty.width) - 1);
                            index >>= ty.width;
                            Scalar::Int(Int::new(ty.wrap(&BigInt::from(digit)), *ty))
                        })
                        .collect()
                })
                .collect();
        }
    }
    let mut rng = Rng(options.seed);
    let edge_sets: Vec<Vec<Scalar>> = types.iter().copied().map(scalar_edges).collect();
    let product = |sets: &[Vec<Scalar>]| {
        sets.iter()
            .try_fold(1usize, |total, values| total.checked_mul(values.len()))
            .filter(|total| *total <= options.edge_limit)
    };
    let full = product(&edge_sets);
    // keep the original boundary tuples when the expanded product exceeds the budget
    let compact;
    let sets = if full.is_some() {
        &edge_sets
    } else {
        compact = types
            .iter()
            .copied()
            .map(scalar_boundaries)
            .collect::<Vec<_>>();
        &compact
    };
    let mut out: Vec<Vec<Scalar>> = (0..product(sets).unwrap_or(0))
        .map(|mut index| {
            sets.iter()
                .map(|values| {
                    let value = values[index % values.len()].clone();
                    index /= values.len();
                    value
                })
                .collect()
        })
        .collect();
    if full.is_none() && edge_sets.iter().all(|s| !s.is_empty()) {
        out.extend((out.len()..options.edge_limit).map(|_| {
            edge_sets
                .iter()
                .map(|values| values[rng.below(values.len())].clone())
                .collect()
        }));
    }
    for _ in 0..options.random {
        let values = types
            .iter()
            .zip(&edge_sets)
            .map(|(ty, values)| {
                if !values.is_empty() && rng.below(4) == 0 {
                    values[rng.below(values.len())].clone()
                } else {
                    rng.scalar_value(*ty)
                }
            })
            .collect();
        out.push(values);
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
        source.set_fuse_contraction(false);
        let expected = source.run(source_function, input.clone());
        let contractible = source.saw_contractible();
        target.set_fuse_contraction(false);
        let actual = target.run(target_function, input.clone());
        match judge(&expected, &actual) {
            Judgement::Refines => {}
            Judgement::Inconclusive(reason) => inconclusive.push(reason),
            Judgement::Violation => {
                if contractible {
                    source.set_fuse_contraction(true);
                    let fused = source.run(source_function, input.clone());
                    source.set_fuse_contraction(false);
                    if matches!(judge(&fused, &actual), Judgement::Refines) {
                        continue;
                    }
                }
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
