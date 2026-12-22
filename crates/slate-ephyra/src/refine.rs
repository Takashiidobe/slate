use crate::edges::{boundaries, edges};
use crate::interp::{
    FloatVal, Int, IntType, Interpreter, Outcome, Scalar, ScalarType, Stop, float_edges,
};
use num_bigint::BigInt;
use slate_ir::{FloatType, Function, Module};
use std::collections::HashMap;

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

#[derive(Debug, Clone, PartialEq, Eq)]
pub(crate) enum Judgement {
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

pub(crate) fn judge(source: &Outcome, target: &Outcome) -> Judgement {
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

pub struct CachedFunction {
    parameters: Vec<ScalarType>,
    returns: Option<ScalarType>,
    inputs: Vec<Vec<Scalar>>,
    outcomes: Vec<Outcome>,
    contractible: Vec<bool>,
}

#[derive(Default)]
pub struct CachedModule {
    functions: HashMap<String, CachedFunction>,
}

fn scalar_corners(ty: ScalarType) -> Vec<Scalar> {
    match ty {
        ScalarType::Int(ty) => {
            let mut vals = vec![
                ty.min(),
                BigInt::from(-1),
                BigInt::from(0),
                BigInt::from(1),
                ty.max(),
            ];
            vals.retain(|v| ty.fits(v));
            vals.sort();
            vals.dedup();
            vals.into_iter()
                .map(|value| Scalar::Int(Int::new(value, ty)))
                .collect()
        }
        ScalarType::Float(format) => float_edges(format)
            .into_iter()
            .take(5)
            .map(Scalar::Float)
            .collect(),
    }
}

pub(crate) fn inputs(types: &[ScalarType], options: &Options) -> Vec<Vec<Scalar>> {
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
        // When even the compact boundary product exceeds edge_limit, seed deterministic
        // diagonal corners (min, -1, 0, 1, max) before random edge pairs.
        if out.is_empty() && !types.is_empty() && options.edge_limit > 0 {
            let corner_sets: Vec<Vec<Scalar>> = types.iter().copied().map(scalar_corners).collect();
            let count = corner_sets.iter().map(Vec::len).max().unwrap_or(0);
            for i in 0..count.min(options.edge_limit) {
                out.push(
                    corner_sets
                        .iter()
                        .map(|set| set[i % set.len()].clone())
                        .collect(),
                );
            }
        }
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

fn run_function<'m>(
    interpreter: &mut Interpreter<'m>,
    function: &'m Function,
    options: &Options,
) -> Result<CachedFunction, String> {
    let parameters = interpreter
        .parameter_types(function)
        .map_err(|stop| stop.to_string())?;
    let returns = interpreter
        .return_type(function)
        .map_err(|stop| stop.to_string())?;
    let inputs = inputs(&parameters, options);
    let mut outcomes = Vec::with_capacity(inputs.len());
    let mut contractible = Vec::with_capacity(inputs.len());
    for input in &inputs {
        interpreter.set_fuse_contraction(false);
        outcomes.push(interpreter.run(function, input.clone()));
        contractible.push(interpreter.saw_contractible());
    }
    Ok(CachedFunction {
        parameters,
        returns,
        inputs,
        outcomes,
        contractible,
    })
}

fn check_function_cached<'m>(
    source: (&mut Interpreter<'m>, &'m Function),
    source_cached: Option<&CachedFunction>,
    target: (&mut Interpreter<'m>, &'m Function),
    options: &Options,
) -> (Verdict, Option<CachedFunction>, Option<CachedFunction>) {
    let ((source, source_function), (target, target_function)) = (source, target);
    let signature = |interpreter: &Interpreter<'m>, function| {
        Ok::<_, Stop>((
            interpreter.parameter_types(function)?,
            interpreter.return_type(function)?,
        ))
    };
    let owned_source_cache = match source_cached {
        Some(_) => None,
        None => match run_function(source, source_function, options) {
            Ok(cached) => Some(cached),
            Err(reason) => return (Verdict::Inconclusive(reason), None, None),
        },
    };
    let source_data = owned_source_cache
        .as_ref()
        .or(source_cached)
        .expect("source cache populated");
    match signature(target, target_function) {
        Ok((target_parameters, target_returns))
            if target_parameters == source_data.parameters
                && target_returns == source_data.returns => {}
        Ok(_) => {
            return (
                Verdict::Mismatch("signature differs".to_owned()),
                owned_source_cache,
                None,
            );
        }
        Err(stop) => {
            return (
                Verdict::Inconclusive(stop.to_string()),
                owned_source_cache,
                None,
            );
        }
    }
    let mut inconclusive = Vec::new();
    let mut target_outcomes = Vec::with_capacity(source_data.inputs.len());
    let mut target_contractible = Vec::with_capacity(source_data.inputs.len());
    for (idx, input) in source_data.inputs.iter().enumerate() {
        let expected = &source_data.outcomes[idx];
        let contractible = source_data.contractible[idx];
        target.set_fuse_contraction(false);
        let actual = target.run(target_function, input.clone());
        let actual_contractible = target.saw_contractible();
        match judge(expected, &actual) {
            Judgement::Refines => {}
            Judgement::Inconclusive(reason) => inconclusive.push(reason),
            Judgement::Violation => {
                if contractible {
                    source.set_fuse_contraction(true);
                    let fused = source.run(source_function, input.clone());
                    source.set_fuse_contraction(false);
                    if matches!(judge(&fused, &actual), Judgement::Refines) {
                        target_outcomes.push(actual);
                        target_contractible.push(actual_contractible);
                        continue;
                    }
                }
                return (
                    Verdict::Violation {
                        input: input.clone(),
                        source: expected.clone(),
                        target: actual,
                    },
                    owned_source_cache,
                    None,
                );
            }
        }
        target_outcomes.push(actual);
        target_contractible.push(actual_contractible);
    }
    let count = inconclusive.len();
    let total = source_data.inputs.len();
    let target_cache = Some(CachedFunction {
        parameters: source_data.parameters.clone(),
        returns: source_data.returns,
        inputs: source_data.inputs.clone(),
        outcomes: target_outcomes,
        contractible: target_contractible,
    });
    if count == total
        && let Some(reason) = inconclusive.into_iter().next()
    {
        return (
            Verdict::Inconclusive(reason),
            owned_source_cache,
            target_cache,
        );
    }
    (
        Verdict::Refines {
            inputs: total,
            inconclusive: count,
        },
        owned_source_cache,
        target_cache,
    )
}

pub fn check_cached(
    source: &Module,
    source_cache: Option<&mut CachedModule>,
    target: &Module,
    options: &Options,
) -> (Vec<(String, Verdict)>, CachedModule) {
    let mut source_interpreter = Interpreter::new(source);
    let mut target_interpreter = Interpreter::new(target);
    let mut next_cache = CachedModule::default();
    let mut source_cache = source_cache;
    let verdicts = source
        .functions
        .iter()
        .map(|function| &function.value)
        .filter(|function| function.body.is_some())
        .map(|function| {
            let existing = source_cache
                .as_deref()
                .and_then(|cache| cache.functions.get(&function.name));
            let verdict = match defined(target, &function.name) {
                Some(target_function) => {
                    let (verdict, computed_source, computed_target) = check_function_cached(
                        (&mut source_interpreter, function),
                        existing,
                        (&mut target_interpreter, target_function),
                        options,
                    );
                    if let (Some(cache), Some(data)) =
                        (source_cache.as_deref_mut(), computed_source)
                    {
                        cache.functions.insert(function.name.clone(), data);
                    }
                    if let Some(data) = computed_target {
                        next_cache.functions.insert(function.name.clone(), data);
                    }
                    verdict
                }
                None => Verdict::Mismatch("not defined in target".to_owned()),
            };
            (function.name.clone(), verdict)
        })
        .collect();
    (verdicts, next_cache)
}

pub(crate) fn check_pinned(
    source: &Module,
    target: &Module,
    function_name: &str,
    input: &[Scalar],
) -> Option<Judgement> {
    let source_function = defined(source, function_name)?;
    let target_function = defined(target, function_name)?;
    let mut source_interp = Interpreter::new(source);
    let mut target_interp = Interpreter::new(target);
    let src_params = source_interp.parameter_types(source_function).ok()?;
    let src_ret = source_interp.return_type(source_function).ok()?;
    let tgt_params = target_interp.parameter_types(target_function).ok()?;
    let tgt_ret = target_interp.return_type(target_function).ok()?;
    if src_params != tgt_params || src_ret != tgt_ret {
        return None;
    }
    source_interp.set_fuse_contraction(false);
    target_interp.set_fuse_contraction(false);
    let src_out = source_interp.run(source_function, input.to_vec());
    if source_interp.saw_contractible() {
        return None;
    }
    let tgt_out = target_interp.run(target_function, input.to_vec());
    Some(judge(&src_out, &tgt_out))
}

pub fn check(source: &Module, target: &Module, options: &Options) -> Vec<(String, Verdict)> {
    check_cached(source, None, target, options).0
}
