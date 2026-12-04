typedef _BitInt(128) lanes128 __attribute__((ext_vector_type(2)));

static lanes128 combine(lanes128 left, lanes128 right) {
  return (left + right) * 3 - (left ^ right) + (-left >> 1) + (~right & 7);
}

static lanes128 abs128(lanes128 value) {
  return __builtin_elementwise_abs(value);
}

static lanes128 max128(lanes128 left, lanes128 right) {
  return __builtin_elementwise_max(left, right);
}

#if __BITINT_MAXWIDTH__ >= 256
typedef unsigned _BitInt(256) ulanes256 __attribute__((ext_vector_type(2)));

static ulanes256 shift256(ulanes256 value, ulanes256 amount) {
  return (value << amount) | (value >> 200);
}

static ulanes256 min256(ulanes256 left, ulanes256 right) {
  return __builtin_elementwise_min(left, right);
}

static int check256(void) {
  unsigned _BitInt(256) top = (unsigned _BitInt(256))1 << 255;
  ulanes256 wide = {top | 1, 0xff};
  ulanes256 amounts = {1, 248};
  ulanes256 shifted = shift256(wide, amounts);
  if (shifted[0] != (2 | (top >> 200)) ||
      shifted[1] != ((unsigned _BitInt(256))0xff << 248))
    return 1;
  ulanes256 smaller = min256(wide, (ulanes256){top, 0x100});
  return smaller[0] != top || smaller[1] != 0xff ||
         sizeof(ulanes256) != 64;
}
#else
static int check256(void) { return 0; }
#endif

int main(void) {
  _BitInt(128) big = (_BitInt(128))1 << 100;
  lanes128 left = {big, -5};
  lanes128 right = {3, -(big + 1)};
  lanes128 mixed = combine(left, right);
  _BitInt(128) expect0 =
      (big + 3) * 3 - (big ^ 3) + (-big >> 1) + (~(_BitInt(128))3 & 7);
  _BitInt(128) expect1 = (-5 + -(big + 1)) * 3 - (-5 ^ -(big + 1)) +
                         (5 >> 1) + (~-(big + 1) & 7);
  if (mixed[0] != expect0 || mixed[1] != expect1)
    return 1;
  _BitInt(128) lowest =
      -(_BitInt(128))(((unsigned _BitInt(128))1 << 127) - 1) - 1;
  lanes128 minimum = {-big, lowest};
  lanes128 absolute = abs128(minimum);
  if (absolute[0] != big || absolute[1] != minimum[1])
    return 2;
  lanes128 larger = max128(left, right);
  if (larger[0] != big || larger[1] != -5)
    return 3;
  lanes128 copy = left;
  copy[1] = 42;
  if (copy[0] != big || copy[1] != 42)
    return 4;
  if (check256())
    return 5;
  return sizeof(lanes128) != 32;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_vector {
// CHECK-NEXT:     use core::ops::*;
// CHECK-EMPTY:
// CHECK-NEXT:     #[repr(C)]
// CHECK-NEXT:     pub struct __SlateVector<T, const N: usize, A>(pub [T; N], pub [A; 0]);
// CHECK-EMPTY:
// CHECK-NEXT:     impl<T: Copy, const N: usize, A: Copy> Clone for __SlateVector<T, N, A> {
// CHECK-NEXT:         fn clone(&self) -> Self {
// CHECK-NEXT:             *self
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     impl<T: Copy, const N: usize, A: Copy> Copy for __SlateVector<T, N, A> {}
// CHECK-EMPTY:
// CHECK-NEXT:     macro_rules! alignments {
// CHECK-NEXT:         ($($name:ident = $align:literal),*) => {$(
// CHECK-NEXT:             #[repr(align($align))]
// CHECK-NEXT:             #[derive(Clone, Copy)]
// CHECK-NEXT:             pub struct $name;
// CHECK-NEXT:         )*};
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     alignments!(
// CHECK-NEXT:         Align1 = 1,
// CHECK-NEXT:         Align2 = 2,
// CHECK-NEXT:         Align4 = 4,
// CHECK-NEXT:         Align8 = 8,
// CHECK-NEXT:         Align16 = 16,
// CHECK-NEXT:         Align32 = 32,
// CHECK-NEXT:         Align64 = 64,
// CHECK-NEXT:         Align128 = 128,
// CHECK-NEXT:         Align256 = 256,
// CHECK-NEXT:         Align512 = 512,
// CHECK-NEXT:         Align1024 = 1024,
// CHECK-NEXT:         Align2048 = 2048,
// CHECK-NEXT:         Align4096 = 4096
// CHECK-NEXT:     );
// CHECK-EMPTY:
// CHECK-NEXT:     impl<T: Copy, const N: usize, A: Copy> __SlateVector<T, N, A> {
// CHECK-NEXT:         pub const fn from_array(lanes: [T; N]) -> Self {
// CHECK-NEXT:             Self(lanes, [])
// CHECK-NEXT:         }
// CHECK-EMPTY:
// CHECK-NEXT:         pub const fn splat(lane: T) -> Self {
// CHECK-NEXT:             Self([lane; N], [])
// CHECK-NEXT:         }
// CHECK-EMPTY:
// CHECK-NEXT:         pub const fn to_array(self) -> [T; N] {
// CHECK-NEXT:             self.0
// CHECK-NEXT:         }
// CHECK-EMPTY:
// CHECK-NEXT:         fn map(self, f: impl Fn(T) -> T) -> Self {
// CHECK-NEXT:             Self(self.0.map(f), [])
// CHECK-NEXT:         }
// CHECK-EMPTY:
// CHECK-NEXT:         fn zip(self, other: Self, f: impl Fn(T, T) -> T) -> Self {
// CHECK-NEXT:             let mut lanes = self.0;
// CHECK-NEXT:             for (lane, other) in lanes.iter_mut().zip(other.0) {
// CHECK-NEXT:                 *lane = f(*lane, other);
// CHECK-NEXT:             }
// CHECK-NEXT:             Self(lanes, [])
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     impl<T, const N: usize, A> Index<usize> for __SlateVector<T, N, A> {
// CHECK-NEXT:         type Output = T;
// CHECK-EMPTY:
// CHECK-NEXT:         fn index(&self, index: usize) -> &T {
// CHECK-NEXT:             &self.0[index]
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     impl<T, const N: usize, A> IndexMut<usize> for __SlateVector<T, N, A> {
// CHECK-NEXT:         fn index_mut(&mut self, index: usize) -> &mut T {
// CHECK-NEXT:             &mut self.0[index]
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     macro_rules! binary {
// CHECK-NEXT:         ($t:ty, $($trait:ident $method:ident $assign:ident $assign_method:ident $f:expr),*) => {$(
// CHECK-NEXT:             impl<const N: usize, A: Copy> $trait for __SlateVector<$t, N, A> {
// CHECK-NEXT:                 type Output = Self;
// CHECK-EMPTY:
// CHECK-NEXT:                 fn $method(self, other: Self) -> Self {
// CHECK-NEXT:                     self.zip(other, $f)
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-EMPTY:
// CHECK-NEXT:             impl<const N: usize, A: Copy> $assign for __SlateVector<$t, N, A> {
// CHECK-NEXT:                 fn $assign_method(&mut self, other: Self) {
// CHECK-NEXT:                     *self = self.zip(other, $f);
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:         )*};
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     macro_rules! integer {
// CHECK-NEXT:         ($($t:ty),*) => {$(
// CHECK-NEXT:             binary!(
// CHECK-NEXT:                 $t,
// CHECK-NEXT:                 Add add AddAssign add_assign <$t>::wrapping_add,
// CHECK-NEXT:                 Sub sub SubAssign sub_assign <$t>::wrapping_sub,
// CHECK-NEXT:                 Mul mul MulAssign mul_assign <$t>::wrapping_mul,
// CHECK-NEXT:                 Div div DivAssign div_assign <$t>::wrapping_div,
// CHECK-NEXT:                 Rem rem RemAssign rem_assign <$t>::wrapping_rem,
// CHECK-NEXT:                 BitAnd bitand BitAndAssign bitand_assign |a: $t, b: $t| a & b,
// CHECK-NEXT:                 BitOr bitor BitOrAssign bitor_assign |a: $t, b: $t| a | b,
// CHECK-NEXT:                 BitXor bitxor BitXorAssign bitxor_assign |a: $t, b: $t| a ^ b,
// CHECK-NEXT:                 Shl shl ShlAssign shl_assign |a: $t, b: $t| a.wrapping_shl(b as u32),
// CHECK-NEXT:                 Shr shr ShrAssign shr_assign |a: $t, b: $t| a.wrapping_shr(b as u32)
// CHECK-NEXT:             );
// CHECK-EMPTY:
// CHECK-NEXT:             impl<const N: usize, A: Copy> Neg for __SlateVector<$t, N, A> {
// CHECK-NEXT:                 type Output = Self;
// CHECK-EMPTY:
// CHECK-NEXT:                 fn neg(self) -> Self {
// CHECK-NEXT:                     self.map(<$t>::wrapping_neg)
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-EMPTY:
// CHECK-NEXT:             impl<const N: usize, A: Copy> Not for __SlateVector<$t, N, A> {
// CHECK-NEXT:                 type Output = Self;
// CHECK-EMPTY:
// CHECK-NEXT:                 fn not(self) -> Self {
// CHECK-NEXT:                     self.map(|a| !a)
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:         )*};
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     macro_rules! float {
// CHECK-NEXT:         ($($t:ty),*) => {$(
// CHECK-NEXT:             binary!(
// CHECK-NEXT:                 $t,
// CHECK-NEXT:                 Add add AddAssign add_assign |a: $t, b: $t| a + b,
// CHECK-NEXT:                 Sub sub SubAssign sub_assign |a: $t, b: $t| a - b,
// CHECK-NEXT:                 Mul mul MulAssign mul_assign |a: $t, b: $t| a * b,
// CHECK-NEXT:                 Div div DivAssign div_assign |a: $t, b: $t| a / b,
// CHECK-NEXT:                 Rem rem RemAssign rem_assign |a: $t, b: $t| a % b
// CHECK-NEXT:             );
// CHECK-EMPTY:
// CHECK-NEXT:             impl<const N: usize, A: Copy> Neg for __SlateVector<$t, N, A> {
// CHECK-NEXT:                 type Output = Self;
// CHECK-EMPTY:
// CHECK-NEXT:                 fn neg(self) -> Self {
// CHECK-NEXT:                     self.map(|a| -a)
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:         )*};
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     integer!(i8, u8, i16, u16, i32, u32, i64, u64, i128, u128);
// CHECK-NEXT:     float!(f32, f64);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_vector_ops {
// CHECK-NEXT:     use super::__slate_vector::__SlateVector;
// CHECK-NEXT:     use core::ops::*;
// CHECK-EMPTY:
// CHECK-NEXT:     fn zip<T: Copy, const N: usize, A: Copy>(
// CHECK-NEXT:         left: __SlateVector<T, N, A>,
// CHECK-NEXT:         right: __SlateVector<T, N, A>,
// CHECK-NEXT:         f: impl Fn(T, T) -> T,
// CHECK-NEXT:     ) -> __SlateVector<T, N, A> {
// CHECK-NEXT:         let mut lanes = left.to_array();
// CHECK-NEXT:         for (lane, other) in lanes.iter_mut().zip(right.to_array()) {
// CHECK-NEXT:             *lane = f(*lane, other);
// CHECK-NEXT:         }
// CHECK-NEXT:         __SlateVector::from_array(lanes)
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     pub fn lanes_max<T: Ord + Copy, const N: usize, A: Copy>(
// CHECK-NEXT:         left: __SlateVector<T, N, A>,
// CHECK-NEXT:         right: __SlateVector<T, N, A>,
// CHECK-NEXT:     ) -> __SlateVector<T, N, A> {
// CHECK-NEXT:         zip(left, right, Ord::max)
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     pub fn lanes_min<T: Ord + Copy, const N: usize, A: Copy>(
// CHECK-NEXT:         left: __SlateVector<T, N, A>,
// CHECK-NEXT:         right: __SlateVector<T, N, A>,
// CHECK-NEXT:     ) -> __SlateVector<T, N, A> {
// CHECK-NEXT:         zip(left, right, Ord::min)
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     macro_rules! binary {
// CHECK-NEXT:         ($lane:ident, $($trait:ident $method:ident $assign:ident $assign_method:ident $op:tt),*) => {$(
// CHECK-NEXT:             impl<
// CHECK-NEXT:                 const BITS: usize,
// CHECK-NEXT:                 const LIMBS: usize,
// CHECK-NEXT:                 const BYTES: usize,
// CHECK-NEXT:                 L: bitint::Alignment,
// CHECK-NEXT:                 const N: usize,
// CHECK-NEXT:                 A: Copy,
// CHECK-NEXT:             > $trait for __SlateVector<bitint::$lane<BITS, LIMBS, BYTES, L>, N, A>
// CHECK-NEXT:             {
// CHECK-NEXT:                 type Output = Self;
// CHECK-EMPTY:
// CHECK-NEXT:                 fn $method(self, other: Self) -> Self {
// CHECK-NEXT:                     zip(self, other, |a, b| a $op b)
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-EMPTY:
// CHECK-NEXT:             impl<
// CHECK-NEXT:                 const BITS: usize,
// CHECK-NEXT:                 const LIMBS: usize,
// CHECK-NEXT:                 const BYTES: usize,
// CHECK-NEXT:                 L: bitint::Alignment,
// CHECK-NEXT:                 const N: usize,
// CHECK-NEXT:                 A: Copy,
// CHECK-NEXT:             > $assign for __SlateVector<bitint::$lane<BITS, LIMBS, BYTES, L>, N, A>
// CHECK-NEXT:             {
// CHECK-NEXT:                 fn $assign_method(&mut self, other: Self) {
// CHECK-NEXT:                     *self = zip(*self, other, |a, b| a $op b);
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:         )*};
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     macro_rules! lanes {
// CHECK-NEXT:         ($($lane:ident),*) => {$(
// CHECK-NEXT:             binary!(
// CHECK-NEXT:                 $lane,
// CHECK-NEXT:                 Add add AddAssign add_assign +,
// CHECK-NEXT:                 Sub sub SubAssign sub_assign -,
// CHECK-NEXT:                 Mul mul MulAssign mul_assign *,
// CHECK-NEXT:                 Div div DivAssign div_assign /,
// CHECK-NEXT:                 Rem rem RemAssign rem_assign %,
// CHECK-NEXT:                 BitAnd bitand BitAndAssign bitand_assign &,
// CHECK-NEXT:                 BitOr bitor BitOrAssign bitor_assign |,
// CHECK-NEXT:                 BitXor bitxor BitXorAssign bitxor_assign ^,
// CHECK-NEXT:                 Shl shl ShlAssign shl_assign <<,
// CHECK-NEXT:                 Shr shr ShrAssign shr_assign >>
// CHECK-NEXT:             );
// CHECK-EMPTY:
// CHECK-NEXT:             impl<
// CHECK-NEXT:                 const BITS: usize,
// CHECK-NEXT:                 const LIMBS: usize,
// CHECK-NEXT:                 const BYTES: usize,
// CHECK-NEXT:                 L: bitint::Alignment,
// CHECK-NEXT:                 const N: usize,
// CHECK-NEXT:                 A: Copy,
// CHECK-NEXT:             > Neg for __SlateVector<bitint::$lane<BITS, LIMBS, BYTES, L>, N, A>
// CHECK-NEXT:             {
// CHECK-NEXT:                 type Output = Self;
// CHECK-EMPTY:
// CHECK-NEXT:                 fn neg(self) -> Self {
// CHECK-NEXT:                     __SlateVector::from_array(self.to_array().map(|a| a.wrapping_neg()))
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-EMPTY:
// CHECK-NEXT:             impl<
// CHECK-NEXT:                 const BITS: usize,
// CHECK-NEXT:                 const LIMBS: usize,
// CHECK-NEXT:                 const BYTES: usize,
// CHECK-NEXT:                 L: bitint::Alignment,
// CHECK-NEXT:                 const N: usize,
// CHECK-NEXT:                 A: Copy,
// CHECK-NEXT:             > Not for __SlateVector<bitint::$lane<BITS, LIMBS, BYTES, L>, N, A>
// CHECK-NEXT:             {
// CHECK-NEXT:                 type Output = Self;
// CHECK-EMPTY:
// CHECK-NEXT:                 fn not(self) -> Self {
// CHECK-NEXT:                     __SlateVector::from_array(self.to_array().map(|a| a.bitnot()))
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:         )*};
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     lanes!(BInt, BUint);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn combine(
// CHECK-NEXT:     left: __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32>,
// CHECK-NEXT:     right: __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32>,
// CHECK-NEXT: ) -> __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32> {
// CHECK-NEXT:     return (left + right)
// CHECK-NEXT:         * __slate_vector::__SlateVector::splat(
// CHECK-NEXT:             <bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(3),
// CHECK-NEXT:         ) - (left ^ right)
// CHECK-NEXT:         + (-left
// CHECK-NEXT:             >> __slate_vector::__SlateVector::splat(
// CHECK-NEXT:                 <bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(1),
// CHECK-NEXT:             ))
// CHECK-NEXT:         + (!right
// CHECK-NEXT:             & __slate_vector::__SlateVector::splat(
// CHECK-NEXT:                 <bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(7),
// CHECK-NEXT:             ));
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn abs128(
// CHECK-NEXT:     value: __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32>,
// CHECK-NEXT: ) -> __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32> {
// CHECK-NEXT:     return __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:         value.to_array().map(|__lane| __lane.wrapping_abs()),
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn max128(
// CHECK-NEXT:     left: __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32>,
// CHECK-NEXT:     right: __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32>,
// CHECK-NEXT: ) -> __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32> {
// CHECK-NEXT:     return __slate_vector_ops::lanes_max(left, right);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn shift256(
// CHECK-NEXT:     value: __slate_vector::__SlateVector<bitint::BUint<256, 4, 32, bitint::A8>, 2, __slate_vector::Align64>,
// CHECK-NEXT:     amount: __slate_vector::__SlateVector<bitint::BUint<256, 4, 32, bitint::A8>, 2, __slate_vector::Align64>,
// CHECK-NEXT: ) -> __slate_vector::__SlateVector<bitint::BUint<256, 4, 32, bitint::A8>, 2, __slate_vector::Align64> {
// CHECK-NEXT:     return value << amount
// CHECK-NEXT:         | value
// CHECK-NEXT:             >> __slate_vector::__SlateVector::splat(
// CHECK-NEXT:                 <bitint::BUint<256, 4, 32, bitint::A8>>::from_bint(
// CHECK-NEXT:                     <bitint::BInt<256, 4, 32, bitint::A8>>::from_i128(200 as i128),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn min256(
// CHECK-NEXT:     left: __slate_vector::__SlateVector<bitint::BUint<256, 4, 32, bitint::A8>, 2, __slate_vector::Align64>,
// CHECK-NEXT:     right: __slate_vector::__SlateVector<bitint::BUint<256, 4, 32, bitint::A8>, 2, __slate_vector::Align64>,
// CHECK-NEXT: ) -> __slate_vector::__SlateVector<bitint::BUint<256, 4, 32, bitint::A8>, 2, __slate_vector::Align64> {
// CHECK-NEXT:     return __slate_vector_ops::lanes_min(left, right);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn check256() -> i32 {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: __slate_vector::__SlateVector<bitint::BUint<256, 4, 32, bitint::A8>, 2, __slate_vector::Align64> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let top: bitint::BUint<256, 4, 32, bitint::A8> = <bitint::BUint<256, 4, 32, bitint::A8>>::from_bint(
// CHECK-NEXT:             <bitint::BInt<256, 4, 32, bitint::A8>>::from_i128(1 as i128),
// CHECK-NEXT:         )
// CHECK-NEXT:         .shl_bits(255 as usize);
// CHECK-NEXT:     let wide: __slate_vector::__SlateVector<bitint::BUint<256, 4, 32, bitint::A8>, 2, __slate_vector::Align64> = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:         [
// CHECK-NEXT:             top
// CHECK-NEXT:                 .bitor_bits(
// CHECK-NEXT:                     <bitint::BUint<256, 4, 32, bitint::A8>>::from_bint(
// CHECK-NEXT:                         <bitint::BInt<256, 4, 32, bitint::A8>>::from_i128(1 as i128),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             <bitint::BUint<256, 4, 32, bitint::A8>>::from_bint(
// CHECK-NEXT:                 <bitint::BInt<256, 4, 32, bitint::A8>>::from_i128(0xff as i128),
// CHECK-NEXT:             ),
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let amounts: __slate_vector::__SlateVector<bitint::BUint<256, 4, 32, bitint::A8>, 2, __slate_vector::Align64> = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:         [
// CHECK-NEXT:             <bitint::BUint<256, 4, 32, bitint::A8>>::from_bint(
// CHECK-NEXT:                 <bitint::BInt<256, 4, 32, bitint::A8>>::from_i128(1 as i128),
// CHECK-NEXT:             ),
// CHECK-NEXT:             <bitint::BUint<256, 4, 32, bitint::A8>>::from_bint(
// CHECK-NEXT:                 <bitint::BInt<256, 4, 32, bitint::A8>>::from_i128(248 as i128),
// CHECK-NEXT:             ),
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let shifted: __slate_vector::__SlateVector<bitint::BUint<256, 4, 32, bitint::A8>, 2, __slate_vector::Align64> = shift256(
// CHECK-NEXT:         wide,
// CHECK-NEXT:         amounts,
// CHECK-NEXT:     );
// CHECK-NEXT:     if shifted[0]
// CHECK-NEXT:         .compare(
// CHECK-NEXT:             <bitint::BUint<256, 4, 32, bitint::A8>>::from_bint(
// CHECK-NEXT:                     <bitint::BInt<256, 4, 32, bitint::A8>>::from_i128(2 as i128),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .bitor_bits(top.shr_bits(200 as usize)),
// CHECK-NEXT:         ) != 0
// CHECK-NEXT:         || shifted[1]
// CHECK-NEXT:             .compare(
// CHECK-NEXT:                 <bitint::BUint<256, 4, 32, bitint::A8>>::from_bint(
// CHECK-NEXT:                         <bitint::BInt<256, 4, 32, bitint::A8>>::from_i128(0xff as i128),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .shl_bits(248 as usize),
// CHECK-NEXT:             ) != 0 {
// CHECK-NEXT:         return 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     let smaller: __slate_vector::__SlateVector<bitint::BUint<256, 4, 32, bitint::A8>, 2, __slate_vector::Align64> = min256(
// CHECK-NEXT:         wide,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:                     [
// CHECK-NEXT:                         top,
// CHECK-NEXT:                         <bitint::BUint<256, 4, 32, bitint::A8>>::from_bint(
// CHECK-NEXT:                             <bitint::BInt<256, 4, 32, bitint::A8>>::from_i128(
// CHECK-NEXT:                                 0x100 as i128,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             }
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     (smaller[0].compare(top) != 0
// CHECK-NEXT:         || smaller[1]
// CHECK-NEXT:             .compare(
// CHECK-NEXT:                 <bitint::BUint<256, 4, 32, bitint::A8>>::from_bint(
// CHECK-NEXT:                     <bitint::BInt<256, 4, 32, bitint::A8>>::from_i128(0xff as i128),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) != 0 || 64u64 != 64u64) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let big: bitint::BInt<128, 2, 16, bitint::A8> = <bitint::BInt<128, 2, 16, bitint::A8>>::from_i128(
// CHECK-NEXT:             1 as i128,
// CHECK-NEXT:         )
// CHECK-NEXT:         .shl_bits(100 as usize);
// CHECK-NEXT:     let left: __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32> = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:         [big, <bitint::BInt<128, 2, 16, bitint::A8>>::from_i128(-5)],
// CHECK-NEXT:     );
// CHECK-NEXT:     let right: __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32> = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:         [
// CHECK-NEXT:             <bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(3),
// CHECK-NEXT:             big
// CHECK-NEXT:                 .wrapping_add(<bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(1))
// CHECK-NEXT:                 .wrapping_neg(),
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mixed: __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32> = combine(
// CHECK-NEXT:         left,
// CHECK-NEXT:         right,
// CHECK-NEXT:     );
// CHECK-NEXT:     let expect0: bitint::BInt<128, 2, 16, bitint::A8> = big
// CHECK-NEXT:         .wrapping_add(<bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(3))
// CHECK-NEXT:         .wrapping_mul(<bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(3))
// CHECK-NEXT:         .wrapping_sub(
// CHECK-NEXT:             big.bitxor_bits(<bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(3)),
// CHECK-NEXT:         )
// CHECK-NEXT:         .wrapping_add(big.wrapping_neg().shr_bits(1 as usize))
// CHECK-NEXT:         .wrapping_add(
// CHECK-NEXT:             <bitint::BInt<128, 2, 16, bitint::A8>>::from_i128(3 as i128)
// CHECK-NEXT:                 .bitnot()
// CHECK-NEXT:                 .bitand_bits(<bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(7)),
// CHECK-NEXT:         );
// CHECK-NEXT:     let expect1: bitint::BInt<128, 2, 16, bitint::A8> = <bitint::BInt<128, 2, 16, bitint::A8>>::from_i128(
// CHECK-NEXT:             -5,
// CHECK-NEXT:         )
// CHECK-NEXT:         .wrapping_add(
// CHECK-NEXT:             big
// CHECK-NEXT:                 .wrapping_add(<bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(1))
// CHECK-NEXT:                 .wrapping_neg(),
// CHECK-NEXT:         )
// CHECK-NEXT:         .wrapping_mul(<bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(3))
// CHECK-NEXT:         .wrapping_sub(
// CHECK-NEXT:             <bitint::BInt<128, 2, 16, bitint::A8>>::from_i128(-5)
// CHECK-NEXT:                 .bitxor_bits(
// CHECK-NEXT:                     big
// CHECK-NEXT:                         .wrapping_add(
// CHECK-NEXT:                             <bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(1),
// CHECK-NEXT:                         )
// CHECK-NEXT:                         .wrapping_neg(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:         )
// CHECK-NEXT:         .wrapping_add(
// CHECK-NEXT:             <bitint::BInt<128, 2, 16, bitint::A8>>::from_i128((5i32 >> 1i32) as i128),
// CHECK-NEXT:         )
// CHECK-NEXT:         .wrapping_add(
// CHECK-NEXT:             big
// CHECK-NEXT:                 .wrapping_add(<bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(1))
// CHECK-NEXT:                 .wrapping_neg()
// CHECK-NEXT:                 .bitnot()
// CHECK-NEXT:                 .bitand_bits(<bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(7)),
// CHECK-NEXT:         );
// CHECK-NEXT:     if mixed[0].compare(expect0) != 0 || mixed[1].compare(expect1) != 0 {
// CHECK-NEXT:         return 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     let lowest: bitint::BInt<128, 2, 16, bitint::A8> = <bitint::BInt<128, 2, 16, bitint::A8>>::from_buint(
// CHECK-NEXT:             <bitint::BUint<128, 2, 16, bitint::A8>>::from_bint(
// CHECK-NEXT:                     <bitint::BInt<128, 2, 16, bitint::A8>>::from_i128(1 as i128),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .shl_bits(127 as usize)
// CHECK-NEXT:                 .wrapping_sub(<bitint::BUint<128, 2, 16, bitint::A8>>::from_u128(1)),
// CHECK-NEXT:         )
// CHECK-NEXT:         .wrapping_neg()
// CHECK-NEXT:         .wrapping_sub(<bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(1));
// CHECK-NEXT:     let minimum: __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32> = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:         [big.wrapping_neg(), lowest],
// CHECK-NEXT:     );
// CHECK-NEXT:     let absolute: __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32> = abs128(
// CHECK-NEXT:         minimum,
// CHECK-NEXT:     );
// CHECK-NEXT:     if absolute[0].compare(big) != 0 || absolute[1].compare(minimum[1]) != 0 {
// CHECK-NEXT:         return 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     let larger: __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32> = max128(
// CHECK-NEXT:         left,
// CHECK-NEXT:         right,
// CHECK-NEXT:     );
// CHECK-NEXT:     if larger[0].compare(big) != 0
// CHECK-NEXT:         || larger[1].compare(<bitint::BInt<128, 2, 16, bitint::A8>>::from_i128(-5))
// CHECK-NEXT:             != 0 {
// CHECK-NEXT:         return 3;
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut copy: __slate_vector::__SlateVector<bitint::BInt<128, 2, 16, bitint::A8>, 2, __slate_vector::Align32> = left;
// CHECK-NEXT:     copy[1] = <bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(42);
// CHECK-NEXT:     if copy[0].compare(big) != 0
// CHECK-NEXT:         || copy[1].compare(<bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(42)) != 0 {
// CHECK-NEXT:         return 4;
// CHECK-NEXT:     }
// CHECK-NEXT:     if check256() != 0 {
// CHECK-NEXT:         return 5;
// CHECK-NEXT:     }
// CHECK-NEXT:     (32u64 != 32u64) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
