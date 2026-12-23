// { dg-options "-march=armv8.2-a+sve -msve-vector-bits=512" }
#include <arm_sve.h>
#include <stdio.h>

typedef svint32_t fixed_i32 __attribute__((arm_sve_vector_bits(512)));
typedef svfloat64_t fixed_f64 __attribute__((arm_sve_vector_bits(512)));

__asm__(".arch armv8.2-a+sve\n"
        ".text\n"
        ".globl zreg_mul_add\n"
        ".type zreg_mul_add, %function\n"
        "zreg_mul_add:\n"
        "  ptrue p0.s\n"
        "  mul z0.s, p0/m, z0.s, z1.s\n"
        "  mov z2.s, w0\n"
        "  add z0.s, z0.s, z2.s\n"
        "  ret\n"
        ".size zreg_mul_add, .-zreg_mul_add\n"
        ".globl zreg_scale\n"
        ".type zreg_scale, %function\n"
        "zreg_scale:\n"
        "  ptrue p0.d\n"
        "  fmul z0.d, p0/m, z0.d, z1.d\n"
        "  ret\n"
        ".size zreg_scale, .-zreg_scale\n");

fixed_i32 zreg_mul_add(fixed_i32 a, fixed_i32 b, int bias);
fixed_f64 zreg_scale(fixed_f64 a, fixed_f64 b);

int main(void) {
    fixed_i32 a = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    fixed_i32 b = {2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5};
    fixed_i32 r = zreg_mul_add(a, b, 100);
    fixed_f64 x = {0.5, 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5};
    fixed_f64 y = zreg_scale(x, x);
    long sum = 0;
    for (int i = 0; i < 16; i++) sum += r[i] * (i + 1);
    printf("%ld %d %d %g %g\n", sum, r[0], r[15], y[0], y[7]);
    return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(stdarch_aarch64_sve)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-march=armv8.2-a+sve -msve-vector-bits=512" }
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
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     #[link_name = "zreg_mul_add"]
// CHECK-NEXT:     fn __vector_abi_zreg_mul_add(
// CHECK-NEXT:         [[ARG_0:arg[0-9]+]]: core::arch::aarch64::svint32_t,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: core::arch::aarch64::svint32_t,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: i32,
// CHECK-NEXT:     ) -> core::arch::aarch64::svint32_t;
// CHECK-NEXT:     #[link_name = "zreg_scale"]
// CHECK-NEXT:     fn __vector_abi_zreg_scale(
// CHECK-NEXT:         [[ARG_0]]: core::arch::aarch64::svfloat64_t,
// CHECK-NEXT:         [[ARG_1]]: core::arch::aarch64::svfloat64_t,
// CHECK-NEXT:     ) -> core::arch::aarch64::svfloat64_t;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sve")]
// CHECK-NEXT: unsafe fn zreg_mul_add(
// CHECK-NEXT:     [[ARG_0]]: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16>,
// CHECK-NEXT:     [[ARG_1]]: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16>,
// CHECK-NEXT:     [[ARG_2]]: i32,
// CHECK-NEXT: ) -> __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16> {
// CHECK-NEXT:     return {
// CHECK-NEXT:         let mut __sve_lanes: [i32; 16] = [0i32; 16];
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::svst1_s32(
// CHECK-NEXT:                 core::arch::aarch64::svptrue_b32(),
// CHECK-NEXT:                 __sve_lanes.as_mut_ptr(),
// CHECK-NEXT:                 __vector_abi_zreg_mul_add(
// CHECK-NEXT:                     core::arch::aarch64::svld1_s32(
// CHECK-NEXT:                         core::arch::aarch64::svptrue_b32(),
// CHECK-NEXT:                         [[ARG_0]].to_array().as_ptr(),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::arch::aarch64::svld1_s32(
// CHECK-NEXT:                         core::arch::aarch64::svptrue_b32(),
// CHECK-NEXT:                         [[ARG_1]].to_array().as_ptr(),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [[ARG_2]],
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         __slate_vector::__SlateVector::from_array(__sve_lanes)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "sve")]
// CHECK-NEXT: unsafe fn zreg_scale(
// CHECK-NEXT:     [[ARG_0]]: __slate_vector::__SlateVector<f64, 8, __slate_vector::Align16>,
// CHECK-NEXT:     [[ARG_1]]: __slate_vector::__SlateVector<f64, 8, __slate_vector::Align16>,
// CHECK-NEXT: ) -> __slate_vector::__SlateVector<f64, 8, __slate_vector::Align16> {
// CHECK-NEXT:     return {
// CHECK-NEXT:         let mut __sve_lanes: [f64; 8] = [0 as f64; 8];
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::svst1_f64(
// CHECK-NEXT:                 core::arch::aarch64::svptrue_b64(),
// CHECK-NEXT:                 __sve_lanes.as_mut_ptr(),
// CHECK-NEXT:                 __vector_abi_zreg_scale(
// CHECK-NEXT:                     core::arch::aarch64::svld1_f64(
// CHECK-NEXT:                         core::arch::aarch64::svptrue_b64(),
// CHECK-NEXT:                         [[ARG_0]].to_array().as_ptr(),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::arch::aarch64::svld1_f64(
// CHECK-NEXT:                         core::arch::aarch64::svptrue_b64(),
// CHECK-NEXT:                         [[ARG_1]].to_array().as_ptr(),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         __slate_vector::__SlateVector::from_array(__sve_lanes)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: core::arch::global_asm!(
// CHECK-NEXT:     ".arch armv8.2-a+sve\n.text\n.globl zreg_mul_add\n.type zreg_mul_add, %function\nzreg_mul_add:\n  ptrue p0.s\n  mul z0.s, p0/m, z0.s, z1.s\n  mov z2.s, w0\n  add z0.s, z0.s, z2.s\n  ret\n.size zreg_mul_add, .-zreg_mul_add\n.globl zreg_scale\n.type zreg_scale, %function\nzreg_scale:\n  ptrue p0.d\n  fmul z0.d, p0/m, z0.d, z1.d\n  ret\n.size zreg_scale, .-zreg_scale\n",
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fcma,fp16,lse,rdm,sve")]
// CHECK-NEXT: unsafe fn __slate_main() -> i32 {
// CHECK-NEXT:     let a: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16> = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:         [
// CHECK-NEXT:             1i32, 2i32, 3i32, 4i32, 5i32, 6i32, 7i32, 8i32, 9i32, 10i32, 11i32, 12i32,
// CHECK-NEXT:             13i32, 14i32, 15i32, 16i32,
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let b: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16> = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:         [
// CHECK-NEXT:             2i32, 2i32, 2i32, 2i32, 3i32, 3i32, 3i32, 3i32, 4i32, 4i32, 4i32, 4i32, 5i32,
// CHECK-NEXT:             5i32, 5i32, 5i32,
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let r: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16> = unsafe {
// CHECK-NEXT:         zreg_mul_add(a, b, 100)
// CHECK-NEXT:     };
// CHECK-NEXT:     let x: __slate_vector::__SlateVector<f64, 8, __slate_vector::Align16> = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:         [0.5f64, 1.5f64, 2.5f64, 3.5f64, 4.5f64, 5.5f64, 6.5f64, 7.5f64],
// CHECK-NEXT:     );
// CHECK-NEXT:     let y: __slate_vector::__SlateVector<f64, 8, __slate_vector::Align16> = unsafe {
// CHECK-NEXT:         zreg_scale(x, x)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut sum: i64 = 0;
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         sum += (r[i as usize] * (i + 1)) as i64;
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%ld %d %d %g %g\n".as_ptr(),
// CHECK-NEXT:             sum,
// CHECK-NEXT:             r[0],
// CHECK-NEXT:             r[15],
// CHECK-NEXT:             y[0],
// CHECK-NEXT:             y[7],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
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
