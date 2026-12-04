mod __slate_vector_ops {
    use super::__slate_vector::__SlateVector;
    use core::ops::*;

    fn zip<T: Copy, const N: usize, A: Copy>(
        left: __SlateVector<T, N, A>,
        right: __SlateVector<T, N, A>,
        f: impl Fn(T, T) -> T,
    ) -> __SlateVector<T, N, A> {
        let mut lanes = left.to_array();
        for (lane, other) in lanes.iter_mut().zip(right.to_array()) {
            *lane = f(*lane, other);
        }
        __SlateVector::from_array(lanes)
    }

    pub fn lanes_max<T: Ord + Copy, const N: usize, A: Copy>(
        left: __SlateVector<T, N, A>,
        right: __SlateVector<T, N, A>,
    ) -> __SlateVector<T, N, A> {
        zip(left, right, Ord::max)
    }

    pub fn lanes_min<T: Ord + Copy, const N: usize, A: Copy>(
        left: __SlateVector<T, N, A>,
        right: __SlateVector<T, N, A>,
    ) -> __SlateVector<T, N, A> {
        zip(left, right, Ord::min)
    }

    macro_rules! binary {
        ($lane:ident, $($trait:ident $method:ident $assign:ident $assign_method:ident $op:tt),*) => {$(
            impl<
                const BITS: usize,
                const LIMBS: usize,
                const BYTES: usize,
                L: bitint::Alignment,
                const N: usize,
                A: Copy,
            > $trait for __SlateVector<bitint::$lane<BITS, LIMBS, BYTES, L>, N, A>
            {
                type Output = Self;

                fn $method(self, other: Self) -> Self {
                    zip(self, other, |a, b| a $op b)
                }
            }

            impl<
                const BITS: usize,
                const LIMBS: usize,
                const BYTES: usize,
                L: bitint::Alignment,
                const N: usize,
                A: Copy,
            > $assign for __SlateVector<bitint::$lane<BITS, LIMBS, BYTES, L>, N, A>
            {
                fn $assign_method(&mut self, other: Self) {
                    *self = zip(*self, other, |a, b| a $op b);
                }
            }
        )*};
    }

    macro_rules! lanes {
        ($($lane:ident),*) => {$(
            binary!(
                $lane,
                Add add AddAssign add_assign +,
                Sub sub SubAssign sub_assign -,
                Mul mul MulAssign mul_assign *,
                Div div DivAssign div_assign /,
                Rem rem RemAssign rem_assign %,
                BitAnd bitand BitAndAssign bitand_assign &,
                BitOr bitor BitOrAssign bitor_assign |,
                BitXor bitxor BitXorAssign bitxor_assign ^,
                Shl shl ShlAssign shl_assign <<,
                Shr shr ShrAssign shr_assign >>
            );

            impl<
                const BITS: usize,
                const LIMBS: usize,
                const BYTES: usize,
                L: bitint::Alignment,
                const N: usize,
                A: Copy,
            > Neg for __SlateVector<bitint::$lane<BITS, LIMBS, BYTES, L>, N, A>
            {
                type Output = Self;

                fn neg(self) -> Self {
                    __SlateVector::from_array(self.to_array().map(|a| a.wrapping_neg()))
                }
            }

            impl<
                const BITS: usize,
                const LIMBS: usize,
                const BYTES: usize,
                L: bitint::Alignment,
                const N: usize,
                A: Copy,
            > Not for __SlateVector<bitint::$lane<BITS, LIMBS, BYTES, L>, N, A>
            {
                type Output = Self;

                fn not(self) -> Self {
                    __SlateVector::from_array(self.to_array().map(|a| a.bitnot()))
                }
            }
        )*};
    }

    lanes!(BInt, BUint);
}
