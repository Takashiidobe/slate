#include <immintrin.h>
#include <stdio.h>

typedef double Vec __attribute__((vector_size(32)));

struct Plain {
    char tag;
    Vec value;
};

struct Holder {
    char tag;
    __m256d value;
};

__attribute__((target("avx"))) static void scale(struct Plain *out, const struct Holder *in) {
    __m256d value = _mm256_add_pd(in->value, _mm256_set1_pd(1.0));
    Vec plain = (Vec)_mm256_mul_pd(value, value);
    plain = plain + out->value;
    out->value = plain;
    _mm256_storeu_pd((double *)&out->value, _mm256_sub_pd((__m256d)out->value, value));
}

int main(void) {
    struct Holder in = {1, {1, 2, 3, 4}};
    struct Plain out = {2, {10, 20, 30, 40}};
    scale(&out, &in);
    Vec result = out.value;
    printf("%g %g %g %g\n", result[0], result[1], result[2], result[3]);
    printf("%d %d\n", (int)sizeof(struct Holder), (int)((char *)&in.value - (char *)&in));
    printf("%d %d\n", (int)sizeof(struct Plain), (int)((char *)&out.value - (char *)&out));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-apple-darwin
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
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Plain {
// CHECK-NEXT:     tag: i8,
// CHECK-NEXT:     value: __slate_vector::__SlateVector<f64, 4, __slate_vector::Align16>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(32))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Holder {
// CHECK-NEXT:     tag: i8,
// CHECK-NEXT:     __slate_pad_1: [u8; 31],
// CHECK-NEXT:     value: __slate_vector::__SlateVector<f64, 4, __slate_vector::Align16>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(32))]
// CHECK-NEXT: struct __SlateAlign32<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign32<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx")]
// CHECK-NEXT: unsafe fn scale(out: &mut [Plain], r#in: &Holder) {
// CHECK-NEXT:     let value: __SlateAlign32<core::arch::x86_64::__m256d> = __SlateAlign32(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm256_add_pd(
// CHECK-NEXT:                 core::mem::transmute::<__slate_vector::__SlateVector<f64, 4, __slate_vector::Align16>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     (*r#in).value,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::arch::x86_64::_mm256_set1_pd(1.0f64),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut plain: __slate_vector::__SlateVector<f64, 4, __slate_vector::Align16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256d, __slate_vector::__SlateVector<f64, 4, __slate_vector::Align16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_mul_pd(value.0, value.0),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     plain = plain + out[0usize].value;
// CHECK-NEXT:     out[0usize].value = plain;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_pd(
// CHECK-NEXT:             core::ptr::addr_of_mut!(out[0usize].value) as *mut f64,
// CHECK-NEXT:             core::arch::x86_64::_mm256_sub_pd(
// CHECK-NEXT:                 core::mem::transmute::<__slate_vector::__SlateVector<f64, 4, __slate_vector::Align16>, core::arch::x86_64::__m256d>(
// CHECK-NEXT:                     out[0usize].value,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 value.0,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut r#in: Holder = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: Holder = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].tag = 1i8;
// CHECK-NEXT:         [[T_0]].value = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:             [1i32 as f64, 2i32 as f64, 3i32 as f64, 4i32 as f64],
// CHECK-NEXT:         );
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut out: Plain = {
// CHECK-NEXT:         let mut [[T_1:__t[0-9]+]]: Plain = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_1]].tag = 2i8;
// CHECK-NEXT:         [[T_1]].value = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:             [10i32 as f64, 20i32 as f64, 30i32 as f64, 40i32 as f64],
// CHECK-NEXT:         );
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { scale(core::slice::from_mut(&mut out), &r#in) };
// CHECK-NEXT:     let result: __slate_vector::__SlateVector<f64, 4, __slate_vector::Align16> = out.value;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             result[0],
// CHECK-NEXT:             result[1],
// CHECK-NEXT:             result[2],
// CHECK-NEXT:             result[3],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         64u64 as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(r#in.value) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(r#in) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         48u64 as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(out.value) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(out) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     0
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
