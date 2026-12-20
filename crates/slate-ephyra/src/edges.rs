use crate::interp::IntType;
use num_bigint::BigInt;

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
}
