static _BitInt(17) abs17(_BitInt(17) value) {
  return __builtin_elementwise_abs(value);
}

static _BitInt(65) abs65(_BitInt(65) value) {
  return __builtin_elementwise_abs(value);
}

int main(void) {
  _BitInt(65) high = (_BitInt(65))1 << 63;
  return abs17(-65535) != 65535 || abs17(-65536) != -65536 ||
         abs65(-high) != high;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn abs17(value: i32) -> i32 {
// CHECK-NEXT:     (value.wrapping_abs() as i32) << 15 >> 15
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn abs65(
// CHECK-NEXT:     value: bitint::BInt<65, 2, 16, bitint::A8>,
// CHECK-NEXT: ) -> bitint::BInt<65, 2, 16, bitint::A8> {
// CHECK-NEXT:     return value.wrapping_abs();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let high: bitint::BInt<65, 2, 16, bitint::A8> = <bitint::BInt<65, 2, 16, bitint::A8>>::from_i128(
// CHECK-NEXT:             1 as i128,
// CHECK-NEXT:         )
// CHECK-NEXT:         .shl_bits(63 as usize);
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: bool = (abs17(-65535i32) as i32) != 65535
// CHECK-NEXT:         || (abs17(-65536i32) as i32) != -65536;
// CHECK-NEXT:     ([[V_0]] || abs65(high.wrapping_neg()).compare(high) != 0) as i32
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
