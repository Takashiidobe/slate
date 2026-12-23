use crate::edges::{boundaries, collect_ir_constants, edges, ir_edges_for_type};
use crate::interp::{
    FloatVal, Int, IntType, Interpreter, Outcome, RefineResult, ReturnVal, Scalar, ScalarType,
    Stop, float_edges, refine_state_mismatch,
};
use num_bigint::BigInt;
use slate_ir::{FloatType, Function, Module, Type};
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

#[derive(Debug)]
pub enum Verdict {
    Refines {
        inputs: usize,
        inconclusive: usize,
    },
    Violation {
        input: Vec<Scalar>,
        source: Outcome,
        target: Outcome,
        detail: Option<String>,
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

struct Judged<'r> {
    judgement: Judgement,
    detail: Option<String>,
    target: &'r Outcome,
}

/// Every target behaviour must be one the source allows. Undefined values give
/// either side more than one.
fn judge_refine<'r>(source: &RefineResult, target: &'r RefineResult) -> Judged<'r> {
    let sources = || std::iter::once(source).chain(&source.alternatives);
    let mut inconclusive = None;
    for target in std::iter::once(target).chain(&target.alternatives) {
        let mut violation = None;
        let mut unknown = None;
        let allowed = sources().any(|source| match judge_run(source, target) {
            (Judgement::Refines, _) => true,
            (Judgement::Inconclusive(reason), _) => {
                unknown.get_or_insert(reason);
                false
            }
            (Judgement::Violation, detail) => {
                violation.get_or_insert(detail);
                false
            }
        });
        if allowed {
            continue;
        }
        if source.sampled {
            unknown.get_or_insert("undefined values were only sampled".to_owned());
        }
        match (unknown, violation) {
            (None, Some(detail)) => {
                return Judged {
                    judgement: Judgement::Violation,
                    detail,
                    target: &target.outcome,
                };
            }
            (unknown, _) => inconclusive = inconclusive.or(unknown),
        }
    }
    Judged {
        judgement: inconclusive.map_or(Judgement::Refines, Judgement::Inconclusive),
        detail: None,
        target: &target.outcome,
    }
}

fn judge_run(source: &RefineResult, target: &RefineResult) -> (Judgement, Option<String>) {
    let inconclusive = |stop: &Stop| match stop {
        Stop::Unsupported(what) | Stop::Unspecified(what) => Some(what.clone()),
        Stop::Unwind { .. } | Stop::Longjmp { .. } => Some("unwinding".to_owned()),
        Stop::OutOfFuel => Some("out of fuel".to_owned()),
        Stop::Ub { .. } | Stop::Trap { .. } | Stop::Exit(_) => None,
    };
    if let Err(stop) = &source.outcome {
        if let Some(reason) = inconclusive(stop) {
            return (Judgement::Inconclusive(reason), None);
        }
        if matches!(stop, Stop::Ub { .. }) {
            return (Judgement::Refines, None);
        }
    }
    if let Err(stop) = &target.outcome
        && let Some(reason) = inconclusive(stop)
    {
        return (Judgement::Inconclusive(reason), None);
    }
    match (&source.outcome, &target.outcome) {
        (Err(Stop::Trap { .. }), Err(Stop::Trap { .. })) => (Judgement::Refines, None),
        (Err(Stop::Exit(expected)), Err(Stop::Exit(actual))) if expected == actual => {
            match refine_state_mismatch(source, target) {
                None => (Judgement::Refines, None),
                detail => (Judgement::Violation, detail),
            }
        }
        (Ok(_), Ok(_)) => match refine_state_mismatch(source, target) {
            None => (Judgement::Refines, None),
            Some(detail) => {
                // Only attach `detail` when it isn't a plain scalar mismatch so
                // existing scalar Violation lines keep their exact format.
                let is_plain_scalar = matches!(
                    (&source.outcome, &target.outcome),
                    (Ok(ReturnVal::Scalar(_)), Ok(ReturnVal::Scalar(_)))
                ) && detail.starts_with("return mismatch:");
                (
                    Judgement::Violation,
                    if is_plain_scalar { None } else { Some(detail) },
                )
            }
        },
        _ => (Judgement::Violation, None),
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

#[derive(Clone, PartialEq, Eq)]
enum ReturnSig {
    Scalar(Option<ScalarType>),
    NonScalar(String),
}

pub struct CachedFunction {
    parameters: Vec<ScalarType>,
    returns: ReturnSig,
    inputs: Vec<Vec<Scalar>>,
    outcomes: Vec<RefineResult>,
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
    inputs_with_constants(types, &[], options)
}

pub(crate) fn inputs_with_constants(
    types: &[ScalarType],
    ir_constants: &[BigInt],
    options: &Options,
) -> Vec<Vec<Scalar>> {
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
    let edge_sets: Vec<Vec<Scalar>> = types
        .iter()
        .copied()
        .map(|ty| {
            let mut set = match ty {
                ScalarType::Int(int_ty) if !ir_constants.is_empty() => {
                    ir_edges_for_type(ir_constants, int_ty)
                        .into_iter()
                        .map(|value| Scalar::Int(Int::new(value, int_ty)))
                        .collect()
                }
                _ => Vec::new(),
            };
            for value in scalar_edges(ty) {
                if !set.contains(&value) {
                    set.push(value);
                }
            }
            set
        })
        .collect();
    let ir_sets: Vec<Vec<Scalar>> = types
        .iter()
        .copied()
        .map(|ty| match ty {
            ScalarType::Int(int_ty) if !ir_constants.is_empty() => {
                ir_edges_for_type(ir_constants, int_ty)
                    .into_iter()
                    .map(|value| Scalar::Int(Int::new(value, int_ty)))
                    .collect()
            }
            _ => Vec::new(),
        })
        .collect();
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
        // Prioritize diagonal tuples built from IR-derived constants before generic corners.
        if !ir_constants.is_empty() && !types.is_empty() && options.edge_limit > 0 {
            let max_ir = ir_sets.iter().map(Vec::len).max().unwrap_or(0);
            if max_ir > 0 {
                let budget = max_ir.min(options.edge_limit);
                for i in 0..budget {
                    let tuple: Vec<Scalar> = ir_sets
                        .iter()
                        .zip(&edge_sets)
                        .map(|(ir, fallback)| {
                            if !ir.is_empty() {
                                ir[i % ir.len()].clone()
                            } else {
                                fallback[i % fallback.len()].clone()
                            }
                        })
                        .collect();
                    if !out.contains(&tuple) {
                        out.push(tuple);
                    }
                }
            }
        }
        // When even the compact boundary product exceeds edge_limit, seed deterministic
        // diagonal corners (min, -1, 0, 1, max) before random edge pairs.
        if out.len() < options.edge_limit && !types.is_empty() {
            let corner_sets: Vec<Vec<Scalar>> = types.iter().copied().map(scalar_corners).collect();
            let count = corner_sets.iter().map(Vec::len).max().unwrap_or(0);
            for i in 0..count {
                if out.len() >= options.edge_limit {
                    break;
                }
                let tuple: Vec<Scalar> = corner_sets
                    .iter()
                    .map(|set| set[i % set.len()].clone())
                    .collect();
                if !out.contains(&tuple) {
                    out.push(tuple);
                }
            }
        }
        while out.len() < options.edge_limit {
            out.push(
                edge_sets
                    .iter()
                    .map(|values| values[rng.below(values.len())].clone())
                    .collect(),
            );
        }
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

fn return_sig<'m>(
    interpreter: &Interpreter<'m>,
    function: &'m Function,
) -> Result<ReturnSig, String> {
    match interpreter.return_type(function) {
        Ok(sig) => Ok(ReturnSig::Scalar(sig)),
        Err(_) if interpreter.supports_refine_return(function) => {
            let label = match &function.return_type {
                None | Some(Type::Void) => "void".to_owned(),
                Some(ty) => ty.to_string(),
            };
            Ok(ReturnSig::NonScalar(label))
        }
        Err(stop) => Err(stop.to_string()),
    }
}

fn run_function<'m>(
    interpreter: &mut Interpreter<'m>,
    function: &'m Function,
    options: &Options,
) -> Result<CachedFunction, String> {
    let parameters = interpreter
        .parameter_types(function)
        .map_err(|stop| stop.to_string())?;
    let returns = return_sig(interpreter, function)?;
    let ir_constants = collect_ir_constants(function);
    let inputs = inputs_with_constants(&parameters, &ir_constants, options);
    let mut outcomes = Vec::with_capacity(inputs.len());
    let mut contractible = Vec::with_capacity(inputs.len());
    for input in &inputs {
        interpreter.set_fuse_contraction(false);
        outcomes.push(interpreter.run_refine(function, input.clone()));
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
    let target_params = match target.parameter_types(target_function) {
        Ok(params) => params,
        Err(stop) => {
            return (
                Verdict::Inconclusive(stop.to_string()),
                owned_source_cache,
                None,
            );
        }
    };
    let target_returns = match return_sig(target, target_function) {
        Ok(ret) => ret,
        Err(reason) => return (Verdict::Inconclusive(reason), owned_source_cache, None),
    };
    if target_params != source_data.parameters || target_returns != source_data.returns {
        return (
            Verdict::Mismatch("signature differs".to_owned()),
            owned_source_cache,
            None,
        );
    }
    let mut inconclusive = Vec::new();
    let mut target_outcomes = Vec::with_capacity(source_data.inputs.len());
    let mut target_contractible = Vec::with_capacity(source_data.inputs.len());
    for (idx, input) in source_data.inputs.iter().enumerate() {
        let expected = &source_data.outcomes[idx];
        let contractible = source_data.contractible[idx];
        target.set_fuse_contraction(false);
        let actual = target.run_refine(target_function, input.clone());
        let actual_contractible = target.saw_contractible();
        let judged = judge_refine(expected, &actual);
        match judged.judgement {
            Judgement::Refines => {}
            Judgement::Inconclusive(reason) => inconclusive.push(reason),
            Judgement::Violation => {
                if contractible {
                    source.set_fuse_contraction(true);
                    let fused = source.run_refine(source_function, input.clone());
                    source.set_fuse_contraction(false);
                    if matches!(judge_refine(&fused, &actual).judgement, Judgement::Refines) {
                        target_outcomes.push(actual);
                        target_contractible.push(actual_contractible);
                        continue;
                    }
                }
                return (
                    Verdict::Violation {
                        input: input.clone(),
                        source: expected.outcome.clone(),
                        target: judged.target.clone(),
                        detail: judged.detail,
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
        returns: source_data.returns.clone(),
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
    let src_ret = return_sig(&source_interp, source_function).ok()?;
    let tgt_params = target_interp.parameter_types(target_function).ok()?;
    let tgt_ret = return_sig(&target_interp, target_function).ok()?;
    if src_params != tgt_params || src_ret != tgt_ret {
        return None;
    }
    source_interp.set_fuse_contraction(false);
    target_interp.set_fuse_contraction(false);
    let src_out = source_interp.run_refine(source_function, input.to_vec());
    if source_interp.saw_contractible() {
        return None;
    }
    let tgt_out = target_interp.run_refine(target_function, input.to_vec());
    Some(judge_refine(&src_out, &tgt_out).judgement)
}

pub fn check(source: &Module, target: &Module, options: &Options) -> Vec<(String, Verdict)> {
    check_cached(source, None, target, options).0
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::interp::{RefineByte, TraceEvent, refine_bytes_match};

    fn load_ir(text: &str) -> Module {
        slate_ir::parse::parse_module(text).expect("valid IR")
    }

    #[test]
    fn ir_derived_edges_catch_arbitrary_constant_branch_with_zero_random() {
        let src = load_ir(
            r#"
module {
    target "x86_64-unknown-linux-gnu" {
        endian = little;
        pointer [size=8, align=8];
        stack_alignment = 16;
        long_double = f80;
        storage bool [size=1, align=1];
        storage i8, u8 [size=1, align=1];
        storage i16, u16 [size=2, align=2];
        storage i32, u32 [size=4, align=4];
        storage i64, u64 [size=8, align=8];
        storage i128, u128 [size=16, align=16];
        storage bf16 [size=2, align=2];
        storage f16 [size=2, align=2];
        storage f32 [size=4, align=4];
        storage f64 [size=8, align=8];
        storage f80 [size=16, align=16];
        storage f128 [size=16, align=16];
        storage d32 [size=4, align=4];
        storage d64 [size=8, align=8];
        storage d128 [size=16, align=16];
    }
    atomic_layout = unchanged;
    fn %0 @f(%1 x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
        if eq<i32>(read<i32>(%1), const<i32>(123456))
            return const<i32>(1);
        return const<i32>(0);
    }
}
"#,
        );
        let tgt = load_ir(
            r#"
module {
    target "x86_64-unknown-linux-gnu" {
        endian = little;
        pointer [size=8, align=8];
        stack_alignment = 16;
        long_double = f80;
        storage bool [size=1, align=1];
        storage i8, u8 [size=1, align=1];
        storage i16, u16 [size=2, align=2];
        storage i32, u32 [size=4, align=4];
        storage i64, u64 [size=8, align=8];
        storage i128, u128 [size=16, align=16];
        storage bf16 [size=2, align=2];
        storage f16 [size=2, align=2];
        storage f32 [size=4, align=4];
        storage f64 [size=8, align=8];
        storage f80 [size=16, align=16];
        storage f128 [size=16, align=16];
        storage d32 [size=4, align=4];
        storage d64 [size=8, align=8];
        storage d128 [size=16, align=16];
    }
    atomic_layout = unchanged;
    fn %0 @f(%1 x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
        return const<i32>(0);
    }
}
"#,
        );
        let options = Options {
            random: 0,
            seed: 0,
            exhaustive_bits: 6,
            edge_limit: 32,
        };
        let verdicts = check(&src, &tgt, &options);
        assert!(
            matches!(
                verdicts.first(),
                Some((name, Verdict::Violation { .. })) if name == "f"
            ),
            "expected IR-derived edge to catch x == 123456"
        );
    }

    #[test]
    fn global_memory_and_volatile_trace_violations_are_detected() {
        let src = load_ir(
            r#"
module {
    target "x86_64-unknown-linux-gnu" {
        endian = little;
        pointer [size=8, align=8];
        stack_alignment = 16;
        long_double = f80;
        storage bool [size=1, align=1];
        storage i8, u8 [size=1, align=1];
        storage i16, u16 [size=2, align=2];
        storage i32, u32 [size=4, align=4];
        storage i64, u64 [size=8, align=8];
        storage i128, u128 [size=16, align=16];
        storage bf16 [size=2, align=2];
        storage f16 [size=2, align=2];
        storage f32 [size=4, align=4];
        storage f64 [size=8, align=8];
        storage f80 [size=16, align=16];
        storage f128 [size=16, align=16];
        storage d32 [size=4, align=4];
        storage d64 [size=8, align=8];
        storage d128 [size=16, align=16];
    }
    atomic_layout = unchanged;
    global %0 g: i32 [storage=static] = const<i32>(0) [linkage=external];
    fn %1 @f() -> i32 [linkage=external] [fallthrough=ub_if_used] {
        write<i32>(%0, const<i32>(7));
        return const<i32>(0);
    }
}
"#,
        );
        let tgt = load_ir(
            r#"
module {
    target "x86_64-unknown-linux-gnu" {
        endian = little;
        pointer [size=8, align=8];
        stack_alignment = 16;
        long_double = f80;
        storage bool [size=1, align=1];
        storage i8, u8 [size=1, align=1];
        storage i16, u16 [size=2, align=2];
        storage i32, u32 [size=4, align=4];
        storage i64, u64 [size=8, align=8];
        storage i128, u128 [size=16, align=16];
        storage bf16 [size=2, align=2];
        storage f16 [size=2, align=2];
        storage f32 [size=4, align=4];
        storage f64 [size=8, align=8];
        storage f80 [size=16, align=16];
        storage f128 [size=16, align=16];
        storage d32 [size=4, align=4];
        storage d64 [size=8, align=8];
        storage d128 [size=16, align=16];
    }
    atomic_layout = unchanged;
    global %0 g: i32 [storage=static] = const<i32>(0) [linkage=external];
    fn %1 @f() -> i32 [linkage=external] [fallthrough=ub_if_used] {
        return const<i32>(0);
    }
}
"#,
        );
        let verdicts = check(&src, &tgt, &Options::new(0, 0));
        match verdicts.first() {
            Some((
                name,
                Verdict::Violation {
                    detail: Some(detail),
                    ..
                },
            )) => {
                assert_eq!(name, "f");
                assert!(detail.contains("global @g"), "unexpected detail: {detail}");
            }
            other => panic!("expected global memory violation, got {other:?}"),
        }

        // Fence dropped -> observable trace mismatch
        let fence_src = load_ir(
            r#"
module {
    target "x86_64-unknown-linux-gnu" {
        endian = little;
        pointer [size=8, align=8];
        stack_alignment = 16;
        long_double = f80;
        storage bool [size=1, align=1];
        storage i8, u8 [size=1, align=1];
        storage i16, u16 [size=2, align=2];
        storage i32, u32 [size=4, align=4];
        storage i64, u64 [size=8, align=8];
        storage i128, u128 [size=16, align=16];
        storage bf16 [size=2, align=2];
        storage f16 [size=2, align=2];
        storage f32 [size=4, align=4];
        storage f64 [size=8, align=8];
        storage f80 [size=16, align=16];
        storage f128 [size=16, align=16];
        storage d32 [size=4, align=4];
        storage d64 [size=8, align=8];
        storage d128 [size=16, align=16];
    }
    atomic_layout = unchanged;
    fn %0 @f() -> i32 [linkage=external] [fallthrough=ub_if_used] {
        fence<scope=thread, order=seq_cst>;
        return const<i32>(0);
    }
}
"#,
        );
        let fence_tgt = load_ir(
            r#"
module {
    target "x86_64-unknown-linux-gnu" {
        endian = little;
        pointer [size=8, align=8];
        stack_alignment = 16;
        long_double = f80;
        storage bool [size=1, align=1];
        storage i8, u8 [size=1, align=1];
        storage i16, u16 [size=2, align=2];
        storage i32, u32 [size=4, align=4];
        storage i64, u64 [size=8, align=8];
        storage i128, u128 [size=16, align=16];
        storage bf16 [size=2, align=2];
        storage f16 [size=2, align=2];
        storage f32 [size=4, align=4];
        storage f64 [size=8, align=8];
        storage f80 [size=16, align=16];
        storage f128 [size=16, align=16];
        storage d32 [size=4, align=4];
        storage d64 [size=8, align=8];
        storage d128 [size=16, align=16];
    }
    atomic_layout = unchanged;
    fn %0 @f() -> i32 [linkage=external] [fallthrough=ub_if_used] {
        return const<i32>(0);
    }
}
"#,
        );
        let verdicts = check(&fence_src, &fence_tgt, &Options::new(0, 0));
        match verdicts.first() {
            Some((
                _,
                Verdict::Violation {
                    detail: Some(detail),
                    ..
                },
            )) => assert!(
                detail.contains("observable trace"),
                "unexpected detail: {detail}"
            ),
            other => panic!("expected trace violation, got {other:?}"),
        }
        assert!(matches!(
            TraceEvent::Fence {
                order: "SeqCst".into()
            },
            TraceEvent::Fence { .. }
        ));
    }

    #[test]
    fn refine_bytes_handles_undef_padding_bits() {
        let undef = [RefineByte::Bits { value: 0, init: 0 }];
        let zero = [RefineByte::Bits {
            value: 0,
            init: 0xff,
        }];
        let one = [RefineByte::Bits {
            value: 1,
            init: 0xff,
        }];
        assert!(refine_bytes_match(&undef, &zero));
        assert!(refine_bytes_match(&undef, &one));
        assert!(!refine_bytes_match(&zero, &undef));
        assert!(!refine_bytes_match(&zero, &one));

        let partial = [RefineByte::Bits {
            value: 0x05,
            init: 0x0f,
        }];
        let refined = [RefineByte::Bits {
            value: 0xa5,
            init: 0xff,
        }];
        let wrong = [RefineByte::Bits {
            value: 0x06,
            init: 0x0f,
        }];
        assert!(refine_bytes_match(&partial, &refined));
        assert!(!refine_bytes_match(&partial, &wrong));
    }
}
