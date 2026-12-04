static _BitInt(65) signed_max(_BitInt(65) left, _BitInt(65) right) {
  return __builtin_elementwise_max(left, right);
}

static unsigned _BitInt(65) unsigned_min(unsigned _BitInt(65) left,
                                         unsigned _BitInt(65) right) {
  return __builtin_elementwise_min(left, right);
}

int main(void) {
  _BitInt(65) signed_high = (_BitInt(65))1 << 63;
  unsigned _BitInt(65) unsigned_high = (unsigned _BitInt(65))1 << 64;
  return signed_max(-1, signed_high) != signed_high ||
         unsigned_min(unsigned_high, 1) != 1;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn signed_max(
// CHECK-NEXT:     left: bitint::BInt<65, 2, 16, bitint::A8>,
// CHECK-NEXT:     right: bitint::BInt<65, 2, 16, bitint::A8>,
// CHECK-NEXT: ) -> bitint::BInt<65, 2, 16, bitint::A8> {
// CHECK-NEXT:     return left.max(right);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn unsigned_min(
// CHECK-NEXT:     left: bitint::BUint<65, 2, 16, bitint::A8>,
// CHECK-NEXT:     right: bitint::BUint<65, 2, 16, bitint::A8>,
// CHECK-NEXT: ) -> bitint::BUint<65, 2, 16, bitint::A8> {
// CHECK-NEXT:     return left.min(right);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let signed_high: bitint::BInt<65, 2, 16, bitint::A8> = <bitint::BInt<65, 2, 16, bitint::A8>>::from_i128(
// CHECK-NEXT:             1 as i128,
// CHECK-NEXT:         )
// CHECK-NEXT:         .shl_bits(63 as usize);
// CHECK-NEXT:     let unsigned_high: bitint::BUint<65, 2, 16, bitint::A8> = <bitint::BUint<65, 2, 16, bitint::A8>>::from_bint(
// CHECK-NEXT:             <bitint::BInt<65, 2, 16, bitint::A8>>::from_i128(1 as i128),
// CHECK-NEXT:         )
// CHECK-NEXT:         .shl_bits(64 as usize);
// CHECK-NEXT:     (signed_max(<bitint::BInt<65, 2, 16, bitint::A8>>::from_i128(-1), signed_high)
// CHECK-NEXT:         .compare(signed_high) != 0
// CHECK-NEXT:         || unsigned_min(
// CHECK-NEXT:                 unsigned_high,
// CHECK-NEXT:                 <bitint::BUint<65, 2, 16, bitint::A8>>::from_u128(1),
// CHECK-NEXT:             )
// CHECK-NEXT:             .compare(<bitint::BUint<65, 2, 16, bitint::A8>>::from_u128(1)) != 0) as i32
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
