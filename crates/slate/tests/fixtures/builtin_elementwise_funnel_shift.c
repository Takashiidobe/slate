typedef unsigned _BitInt(17) u17;
typedef unsigned v4u __attribute__((vector_size(16)));

static int check17(u17 high, u17 low, u17 count) {
  u17 left = __builtin_elementwise_fshl(high, low, count);
  u17 right = __builtin_elementwise_fshr(high, low, count);
  return left != 2 || right != 0x10001;
}

typedef signed _BitInt(17) s17;

static int check_signed17(s17 high, s17 low, s17 count) {
  s17 left = __builtin_elementwise_fshl(high, low, count);
  s17 right = __builtin_elementwise_fshr(high, low, count);
  return left != -8 || right != -16384;
}

#if __SIZEOF_POINTER__ == 8
typedef unsigned _BitInt(65) u65;

static int check65(u65 high, u65 low, u65 count) {
  u65 left = __builtin_elementwise_fshl(high, low, count);
  u65 right = __builtin_elementwise_fshr(high, low, count);
  return left != ((u65)1 << 16) || right != ((u65)1 << 49);
}

typedef signed _BitInt(65) s65;

static int check_signed65(s65 high, s65 low, s65 count) {
  s65 left = __builtin_elementwise_fshl(high, low, count);
  s65 right = __builtin_elementwise_fshr(high, low, count);
  return left != -8 || right != -((s65)1 << 62);
}
#endif

static int check_lanes(v4u high, v4u low, v4u count) {
  v4u left = __builtin_elementwise_fshl(high, low, count);
  v4u right = __builtin_elementwise_fshr(high, low, count);
  return left[0] != 1 || left[1] != 2 || left[2] != 1 || left[3] != 2 ||
         right[0] != 2 || right[1] != 0x80000001U || right[2] != 2 ||
         right[3] != 0x80000001U;
}

int main(void) {
  int failures = check17(1, 2, 18) + 8 * check_signed17(-1, 0, 3);
#if __SIZEOF_POINTER__ == 8
  failures += 2 * check65(1, 0, (u65)1 << 64) + 16 * check_signed65(-1, 0, 68);
#endif
  return failures + 4 * check_lanes((v4u){1, 1, 1, 1}, (v4u){2, 2, 2, 2},
                                    (v4u){0, 1, 32, 33});
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.fshl.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_1c9fa7efe2818004(
// CHECK-NEXT:         [[ARG_0:arg[0-9]+]]: core::simd::Simd<u32, 4>,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: core::simd::Simd<u32, 4>,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<u32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.fshr.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_cd63b76161e5bc63(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u32, 4>,
// CHECK-NEXT:         [[ARG_2]]: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<u32, 4>;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn check17(high: u32, low: u32, count: u32) -> i32 {
// CHECK-NEXT:     let left: u32 = (((((high as u128) & 131071) << 17 | (low as u128) & 131071)
// CHECK-NEXT:         << ((count as u128) & 131071) % 17 >> 17) as u32) & 131071;
// CHECK-NEXT:     let right: u32 = (((((high as u128) & 131071) << 17 | (low as u128) & 131071)
// CHECK-NEXT:         >> ((count as u128) & 131071) % 17) as u32) & 131071;
// CHECK-NEXT:     (((left as u32) as i32) != 2 || ((right as u32) as i32) != 0x10001) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn check_signed17(high: i32, low: i32, count: i32) -> i32 {
// CHECK-NEXT:     let left: i32 = (((((high as u128) & 131071) << 17 | (low as u128) & 131071)
// CHECK-NEXT:         << ((count as u128) & 131071) % 17 >> 17) as i32) << 15 >> 15;
// CHECK-NEXT:     let right: i32 = (((((high as u128) & 131071) << 17 | (low as u128) & 131071)
// CHECK-NEXT:         >> ((count as u128) & 131071) % 17) as i32) << 15 >> 15;
// CHECK-NEXT:     ((left as i32) != -8 || (right as i32) != -16384) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn check65(
// CHECK-NEXT:     high: bitint::BUint<65, 2, 16, bitint::A8>,
// CHECK-NEXT:     low: bitint::BUint<65, 2, 16, bitint::A8>,
// CHECK-NEXT:     count: bitint::BUint<65, 2, 16, bitint::A8>,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     let left: bitint::BUint<65, 2, 16, bitint::A8> = high.funnel_shl(low, count);
// CHECK-NEXT:     let right: bitint::BUint<65, 2, 16, bitint::A8> = high.funnel_shr(low, count);
// CHECK-NEXT:     (left
// CHECK-NEXT:         .compare(
// CHECK-NEXT:             <bitint::BUint<65, 2, 16, bitint::A8>>::from_bint(
// CHECK-NEXT:                     <bitint::BInt<65, 2, 16, bitint::A8>>::from_i128(1 as i128),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .shl_bits(16 as usize),
// CHECK-NEXT:         ) != 0
// CHECK-NEXT:         || right
// CHECK-NEXT:             .compare(
// CHECK-NEXT:                 <bitint::BUint<65, 2, 16, bitint::A8>>::from_bint(
// CHECK-NEXT:                         <bitint::BInt<65, 2, 16, bitint::A8>>::from_i128(1 as i128),
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .shl_bits(49 as usize),
// CHECK-NEXT:             ) != 0) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn check_signed65(
// CHECK-NEXT:     high: bitint::BInt<65, 2, 16, bitint::A8>,
// CHECK-NEXT:     low: bitint::BInt<65, 2, 16, bitint::A8>,
// CHECK-NEXT:     count: bitint::BInt<65, 2, 16, bitint::A8>,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     let left: bitint::BInt<65, 2, 16, bitint::A8> = high.funnel_shl(low, count);
// CHECK-NEXT:     let right: bitint::BInt<65, 2, 16, bitint::A8> = high.funnel_shr(low, count);
// CHECK-NEXT:     (left.compare(<bitint::BInt<65, 2, 16, bitint::A8>>::from_i128(-8)) != 0
// CHECK-NEXT:         || right
// CHECK-NEXT:             .compare(
// CHECK-NEXT:                 <bitint::BInt<65, 2, 16, bitint::A8>>::from_i128(1 as i128)
// CHECK-NEXT:                     .shl_bits(62 as usize)
// CHECK-NEXT:                     .wrapping_neg(),
// CHECK-NEXT:             ) != 0) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn check_lanes(
// CHECK-NEXT:     high: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     low: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     count: core::simd::Simd<u32, 4>,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     let left: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         __slate_intrinsic_1c9fa7efe2818004(high, low, count)
// CHECK-NEXT:     };
// CHECK-NEXT:     let right: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         __slate_intrinsic_cd63b76161e5bc63(high, low, count)
// CHECK-NEXT:     };
// CHECK-NEXT:     (left[0] != 1 || left[1] != 2 || left[2] != 1 || left[3] != 2 || right[0] != 2
// CHECK-NEXT:         || right[1] != 0x80000001 || right[2] != 2 || right[3] != 0x80000001) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_2:__slate_compound_[0-9]+]]: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut failures: i32 = check17(1u32, 2u32, 18u32)
// CHECK-NEXT:         + 8 * check_signed17(-1i32, 0i32, 3i32);
// CHECK-NEXT:     failures += 2
// CHECK-NEXT:         * check65(
// CHECK-NEXT:             <bitint::BUint<65, 2, 16, bitint::A8>>::from_u128(1),
// CHECK-NEXT:             <bitint::BUint<65, 2, 16, bitint::A8>>::from_u128(0),
// CHECK-NEXT:             <bitint::BUint<65, 2, 16, bitint::A8>>::from_bint(
// CHECK-NEXT:                     <bitint::BInt<65, 2, 16, bitint::A8>>::from_i128(1 as i128),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .shl_bits(64 as usize),
// CHECK-NEXT:         )
// CHECK-NEXT:         + 16
// CHECK-NEXT:             * check_signed65(
// CHECK-NEXT:                 <bitint::BInt<65, 2, 16, bitint::A8>>::from_i128(-1),
// CHECK-NEXT:                 <bitint::BInt<65, 2, 16, bitint::A8>>::from_u128(0),
// CHECK-NEXT:                 <bitint::BInt<65, 2, 16, bitint::A8>>::from_u128(68),
// CHECK-NEXT:             );
// CHECK-NEXT:     failures
// CHECK-NEXT:         + 4
// CHECK-NEXT:             * unsafe {
// CHECK-NEXT:                 check_lanes(
// CHECK-NEXT:                     *{
// CHECK-NEXT:                         [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                             [1u32, 1u32, 1u32, 1u32],
// CHECK-NEXT:                         );
// CHECK-NEXT:                         core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:                     },
// CHECK-NEXT:                     *{
// CHECK-NEXT:                         [[SLATE_COMPOUND_1]] = core::simd::Simd::from_array(
// CHECK-NEXT:                             [2u32, 2u32, 2u32, 2u32],
// CHECK-NEXT:                         );
// CHECK-NEXT:                         core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:                     },
// CHECK-NEXT:                     *{
// CHECK-NEXT:                         [[SLATE_COMPOUND_2]] = core::simd::Simd::from_array(
// CHECK-NEXT:                             [0u32, 1u32, 32u32, 33u32],
// CHECK-NEXT:                         );
// CHECK-NEXT:                         core::ptr::addr_of_mut!([[SLATE_COMPOUND_2]])
// CHECK-NEXT:                     },
// CHECK-NEXT:                 )
// CHECK-NEXT:             }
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
