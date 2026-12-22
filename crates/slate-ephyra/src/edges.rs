use crate::interp::IntType;
use num_bigint::BigInt;
use slate_ir::{
    ArithOp, Function, Number, ReadVisitor, Statement, Value, ValueKind, walk_function_body_ref,
};

const MAX_IR_CONSTANTS: usize = 64;
const MAX_IR_EDGES_PER_TYPE: usize = 32;

pub fn collect_ir_constants(function: &Function) -> Vec<BigInt> {
    struct Collect {
        constants: Vec<BigInt>,
    }

    impl Collect {
        fn push_number(&mut self, number: &Number) {
            match number {
                Number::Integer(u) => self.constants.push(BigInt::from(u.clone())),
                Number::SignedInteger(i) => self.constants.push(i.clone()),
                _ => {}
            }
        }
    }

    impl ReadVisitor for Collect {
        fn value(&mut self, value: &Value) {
            match &value.node.value {
                ValueKind::Constant(number) => self.push_number(number),
                ValueKind::Arith {
                    op: ArithOp::Div | ArithOp::Rem,
                    right,
                    ..
                } => {
                    if let ValueKind::Constant(number) = &right.node.value
                        && let Some(c) = match number {
                            Number::Integer(u) => Some(BigInt::from(u.clone())),
                            Number::SignedInteger(i) => Some(i.clone()),
                            _ => None,
                        }
                    {
                        self.constants.push(&c * 2);
                        self.constants.push(-&c * 2);
                    }
                }
                _ => {}
            }
        }

        fn statement(&mut self, statement: &Statement) {
            if let Statement::Case { start, end, .. } = statement {
                if let ValueKind::Constant(n) = &start.node.value {
                    self.push_number(n);
                }
                if let Some(end) = end
                    && let ValueKind::Constant(n) = &end.node.value
                {
                    self.push_number(n);
                }
            }
        }
    }

    let mut collect = Collect {
        constants: Vec::new(),
    };
    if let Some(body) = &function.body {
        walk_function_body_ref(body, &mut collect);
    }
    collect.constants.sort();
    collect.constants.dedup();
    collect.constants.truncate(MAX_IR_CONSTANTS);
    collect.constants
}

pub fn ir_edges_for_type(constants: &[BigInt], ty: IntType) -> Vec<BigInt> {
    let mut values = Vec::new();
    for c in constants {
        for candidate in [c - 1, c.clone(), c + 1, -c] {
            if ty.fits(&candidate) {
                values.push(candidate);
            }
        }
    }
    values.sort();
    values.dedup();
    values.truncate(MAX_IR_EDGES_PER_TYPE);
    values
}

pub fn boundaries(ty: IntType) -> Vec<BigInt> {
    let width = BigInt::from(ty.width);
    let (min, max) = (ty.min(), ty.max());
    let mut values = vec![
        min.clone(),
        &min + 1,
        max.clone(),
        &max - 1,
        (-2).into(),
        (-1).into(),
        0.into(),
        1.into(),
        2.into(),
        3.into(),
        &width - 1,
        width,
        BigInt::from(1) << (ty.width / 2),
        BigInt::from(1) << (ty.width - 1),
    ];
    values.retain(|v| *v >= min && *v <= max);
    values.sort();
    values.dedup();
    values
}

pub fn edges(ty: IntType) -> Vec<BigInt> {
    let mut values = boundaries(ty);
    let (min, max) = (ty.min(), ty.max());
    values.push(BigInt::from(ty.width) + 1);
    // bound the table for very wide _BitInt parameters
    for bit in (0..ty.width.min(128)).chain([ty.width / 2, ty.width - 1]) {
        let power = BigInt::from(1) << bit;
        values.extend([&power - 1, power.clone(), &power + 1]);
    }
    let mask = (BigInt::from(1) << ty.width) - 1u32;
    let alternating = &mask / 3u32;
    values.extend([ty.wrap(&alternating), ty.wrap(&(mask ^ alternating))]);
    values.retain(|v| *v >= min && *v <= max);
    values.sort();
    values.dedup();
    values
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn integer_boundaries() {
        for width in [8, 16, 32, 64, 128] {
            for signed in [false, true] {
                let ty = IntType {
                    width,
                    signed,
                    boolean: false,
                    bit_precise: false,
                };
                let set = edges(ty);
                assert!(set.windows(2).all(|w| w[0] < w[1]));
                assert_eq!(set.first(), Some(&ty.min()));
                assert_eq!(set.last(), Some(&ty.max()));
                for n in [width - 1, width, width + 1] {
                    assert!(set.contains(&n.into()));
                }
                for bit in 0..width - 1 {
                    let p = BigInt::from(1) << bit;
                    for v in [&p - 1, p.clone(), &p + 1] {
                        assert!(set.contains(&v));
                    }
                }
                if width == 8 {
                    assert!(set.contains(&85.into()));
                    assert!(set.contains(&ty.wrap(&170.into())));
                }
            }
        }
    }

    #[test]
    fn ir_edges_include_neighbors_and_negation() {
        let constants = vec![BigInt::from(42), BigInt::from(127)];
        let i8_ty = IntType {
            width: 8,
            signed: true,
            boolean: false,
            bit_precise: false,
        };
        let derived = ir_edges_for_type(&constants, i8_ty);
        for expected in [-127, -42, 41, 42, 43, 126, 127] {
            assert!(
                derived.contains(&BigInt::from(expected)),
                "missing {expected} in {derived:?}"
            );
        }
        assert!(!derived.contains(&BigInt::from(128)));
    }
}
