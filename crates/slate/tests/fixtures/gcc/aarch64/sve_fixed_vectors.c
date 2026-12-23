// { dg-options "-march=armv8.2-a+sve -msve-vector-bits=512" }
#include <arm_sve.h>
#include <stdio.h>

typedef svint32_t fixed_i32 __attribute__((arm_sve_vector_bits(512)));
typedef svfloat64_t fixed_f64 __attribute__((arm_sve_vector_bits(512)));
typedef svuint8_t fixed_u8 __attribute__((arm_sve_vector_bits(512)));
typedef svbool_t fixed_bool __attribute__((arm_sve_vector_bits(512)));
typedef int gnu_i32 __attribute__((vector_size(64)));
typedef unsigned char gnu_u8x8 __attribute__((vector_size(8)));

struct holder {
    fixed_i32 vector;
    fixed_bool predicate;
    int tail;
};

static fixed_i32 counters = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};

static fixed_i32 scale(fixed_i32 a, int factor) { return a * factor + (a >> 1); }

static fixed_f64 halve(fixed_f64 a) { return a / 2.0; }

static gnu_i32 as_gnu(fixed_i32 a) { return a; }

static fixed_bool predicate_of(gnu_u8x8 bytes) { return (fixed_bool)bytes; }

int main(void) {
    struct holder h = {counters, predicate_of((gnu_u8x8){0xff, 0x0f, 0xf0, 0x55, 0xaa, 0x01, 0x80, 0x3c}), 42};
    fixed_i32 scaled = scale(h.vector, 3);
    gnu_i32 plain = as_gnu(scaled);
    gnu_i32 mask = scaled > counters * 3;
    fixed_f64 doubles = {1.0, 3.0, 5.0, 7.0, 9.0, 11.0, 13.0, 15.0};
    fixed_f64 halves = halve(doubles);
    fixed_u8 bytes = (fixed_u8)scaled;
    fixed_bool high = predicate_of((gnu_u8x8){0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0});
    fixed_bool predicates = (h.predicate & high) | ~h.predicate;
    long sum = 0;
    for (int i = 0; i < 16; i++) {
        sum += scaled[i] * (i + 1) + plain[i] - mask[i];
    }
    for (int i = 0; i < 8; i++) {
        printf("%g %d ", halves[i], predicates[i]);
    }
    printf("\n%ld %u %u %zu %zu %zu %d\n", sum, bytes[0], bytes[5], sizeof(fixed_i32),
           sizeof(fixed_bool), sizeof(struct holder), h.tail);
    return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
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
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct holder {
// CHECK-NEXT:     vector: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16>,
// CHECK-NEXT:     predicate: core::simd::Simd<i8, 8>,
// CHECK-NEXT:     tail: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut counters: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16> = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:     [
// CHECK-NEXT:         1i32, 2i32, 3i32, 4i32, 5i32, 6i32, 7i32, 8i32, 9i32, 10i32, 11i32, 12i32, 13i32,
// CHECK-NEXT:         14i32, 15i32, 16i32,
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fcma,fp16,lse,rdm,sve")]
// CHECK-NEXT: unsafe fn scale(
// CHECK-NEXT:     a: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16>,
// CHECK-NEXT:     factor: i32,
// CHECK-NEXT: ) -> __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16> {
// CHECK-NEXT:     return a * __slate_vector::__SlateVector::splat(factor)
// CHECK-NEXT:         + (a >> __slate_vector::__SlateVector::splat(1i32));
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fcma,fp16,lse,rdm,sve")]
// CHECK-NEXT: unsafe fn halve(
// CHECK-NEXT:     a: __slate_vector::__SlateVector<f64, 8, __slate_vector::Align16>,
// CHECK-NEXT: ) -> __slate_vector::__SlateVector<f64, 8, __slate_vector::Align16> {
// CHECK-NEXT:     return a / __slate_vector::__SlateVector::splat(2.0f64);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fcma,fp16,lse,rdm,sve")]
// CHECK-NEXT: unsafe fn as_gnu(
// CHECK-NEXT:     a: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16>,
// CHECK-NEXT: ) -> __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<__slate_vector::__SlateVector<i32, 16, __slate_vector::Align16>, __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16>>(
// CHECK-NEXT:             a,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fcma,fp16,lse,rdm,sve")]
// CHECK-NEXT: unsafe fn predicate_of(bytes: core::simd::Simd<u8, 8>) -> core::simd::Simd<i8, 8> {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(bytes)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,fcma,fp16,lse,rdm,sve")]
// CHECK-NEXT: unsafe fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: core::simd::Simd<u8, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let h: holder = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: holder = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].vector = unsafe { counters };
// CHECK-NEXT:         [[T_0]].predicate = unsafe {
// CHECK-NEXT:             predicate_of(
// CHECK-NEXT:                 *{
// CHECK-NEXT:                     [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                         [255u8, 0x0fu8, 240u8, 0x55u8, 170u8, 0x01u8, 128u8, 0x3cu8],
// CHECK-NEXT:                     );
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:                 },
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         [[T_0]].tail = 42i32;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let scaled: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16> = unsafe {
// CHECK-NEXT:         scale(h.vector, 3)
// CHECK-NEXT:     };
// CHECK-NEXT:     let plain: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16> = unsafe {
// CHECK-NEXT:         as_gnu(scaled)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mask: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16> = {
// CHECK-NEXT:         let [[T_1:__t[0-9]+]] = scaled.to_array();
// CHECK-NEXT:         let [[T_2:__t[0-9]+]]: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16> = (unsafe {
// CHECK-NEXT:             counters
// CHECK-NEXT:         }) * __slate_vector::__SlateVector::splat(3i32);
// CHECK-NEXT:         let [[T_3:__t[0-9]+]] = [[T_2]].to_array();
// CHECK-NEXT:         let [[T_4:__t[0-9]+]]: __slate_vector::__SlateVector<i32, 16, __slate_vector::Align16> = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:             core::array::from_fn(|__lane| -(([[T_1]][__lane] > [[T_3]][__lane]) as i32)),
// CHECK-NEXT:         );
// CHECK-NEXT:         [[T_4]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let doubles: __slate_vector::__SlateVector<f64, 8, __slate_vector::Align16> = __slate_vector::__SlateVector::from_array(
// CHECK-NEXT:         [1.0f64, 3.0f64, 5.0f64, 7.0f64, 9.0f64, 11.0f64, 13.0f64, 15.0f64],
// CHECK-NEXT:     );
// CHECK-NEXT:     let halves: __slate_vector::__SlateVector<f64, 8, __slate_vector::Align16> = unsafe {
// CHECK-NEXT:         halve(doubles)
// CHECK-NEXT:     };
// CHECK-NEXT:     let bytes: __slate_vector::__SlateVector<u8, 64, __slate_vector::Align16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<__slate_vector::__SlateVector<i32, 16, __slate_vector::Align16>, __slate_vector::__SlateVector<u8, 64, __slate_vector::Align16>>(
// CHECK-NEXT:             scaled,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let high: core::simd::Simd<i8, 8> = unsafe {
// CHECK-NEXT:         predicate_of(
// CHECK-NEXT:             *{
// CHECK-NEXT:                 [[SLATE_COMPOUND_1]] = core::simd::Simd::from_array(
// CHECK-NEXT:                     [240u8, 240u8, 240u8, 240u8, 240u8, 240u8, 240u8, 240u8],
// CHECK-NEXT:                 );
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let predicates: core::simd::Simd<i8, 8> = h.predicate & high | !h.predicate;
// CHECK-NEXT:     let mut sum: i64 = 0;
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         sum += (scaled[i as usize] * (i + 1) + plain[i as usize] - mask[i as usize])
// CHECK-NEXT:             as i64;
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%g %d ".as_ptr(),
// CHECK-NEXT:                 halves[i as usize],
// CHECK-NEXT:                 predicates[i as usize] as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"\n%ld %u %u %zu %zu %zu %d\n".as_ptr(),
// CHECK-NEXT:             sum,
// CHECK-NEXT:             bytes[0] as i32,
// CHECK-NEXT:             bytes[5] as i32,
// CHECK-NEXT:             64u64,
// CHECK-NEXT:             8u64,
// CHECK-NEXT:             80u64,
// CHECK-NEXT:             h.tail,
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
