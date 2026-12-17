/* { dg-options "-march=armv8.2-a+fp16fml+rng+fp8+fp8dot4+faminmax+lut" } */
#include <stdio.h>

static int check_macros(void) {
  int sum = 0;
#ifdef __ARM_FEATURE_FP16_FML
  sum += 1;
#endif
#ifdef __ARM_FEATURE_RNG
  sum += 2;
#endif
#ifdef __ARM_FEATURE_FP8
  sum += 4;
#endif
#ifdef __ARM_FEATURE_FP8DOT4
  sum += 8;
#endif
  return sum;
}

int main(void) {
  printf("%d\n", check_macros());
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(aarch64_unstable_target_feature)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-march=armv8.2-a+fp16fml+rng+fp8+fp8dot4+faminmax+lut" }
// CHECK-NEXT: #[target_feature(enable = "crc,faminmax,fhm,fp16,fp8,fp8dot4,lse,lut,rand,rdm")]
// CHECK-NEXT: unsafe fn check_macros() -> i32 {
// CHECK-NEXT:     let mut sum: i32 = 0;
// CHECK-NEXT:     sum += 1;
// CHECK-NEXT:     sum += 2;
// CHECK-NEXT:     sum += 4;
// CHECK-NEXT:     sum += 8;
// CHECK-NEXT:     sum
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc,faminmax,fhm,fp16,fp8,fp8dot4,lse,lut,rand,rdm")]
// CHECK-NEXT: unsafe fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("{}", unsafe { check_macros() });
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
