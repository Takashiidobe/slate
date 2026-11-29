use crate::backend::rust_ast::{Pattern, PatternInt};

const MIN_RUN: usize = 3;

fn integer(pattern: &Pattern) -> Option<PatternInt> {
    match pattern {
        Pattern::I64(n) => Some(PatternInt::signed(i128::from(*n))),
        Pattern::Int(n) => Some(*n),
        _ => None,
    }
}

fn flush_run(run: &mut Vec<(PatternInt, Pattern)>, out: &mut Vec<Pattern>) {
    if run.len() >= MIN_RUN {
        out.push(Pattern::InclusiveRange {
            start: run[0].0,
            end: run[run.len() - 1].0,
        });
        run.clear();
        return;
    }
    out.extend(run.drain(..).map(|(_, pattern)| pattern));
}

fn folded_alts(alts: &[Pattern]) -> Option<Vec<Pattern>> {
    let mut values = alts
        .iter()
        .map(|alt| integer(alt).map(|value| (value, alt.clone())))
        .collect::<Option<Vec<_>>>()?;
    values.sort_by(|(left, _), (right, _)| left.compare(*right));
    values.dedup_by(|(left, _), (right, _)| left.compare(*right).is_eq());

    let mut out = Vec::new();
    let mut run: Vec<(PatternInt, Pattern)> = Vec::new();
    for entry in values {
        if run.last().is_some_and(|(prev, _)| !prev.precedes(entry.0)) {
            flush_run(&mut run, &mut out);
        }
        run.push(entry);
    }
    flush_run(&mut run, &mut out);
    Some(out)
}

pub(super) fn fold_case_runs(pattern: Pattern) -> Pattern {
    let Pattern::Or(alts) = &pattern else {
        return pattern;
    };
    let Some(folded) = folded_alts(alts) else {
        return pattern;
    };
    match <[Pattern; 1]>::try_from(folded) {
        Ok([single]) => single,
        Err(alts) => Pattern::Or(alts),
    }
}
