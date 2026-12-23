/* { dg-options "-std=c23 -ftrapv" } */
#include <stdio.h>

static _BitInt(24) add24(_BitInt(24) a, _BitInt(24) b) { return a + b; }
static _BitInt(24) sub24(_BitInt(24) a, _BitInt(24) b) { return a - b; }
static _BitInt(24) mul24(_BitInt(24) a, _BitInt(24) b) { return a * b; }
static _BitInt(24) neg24(_BitInt(24) a) { return -a; }

static _BitInt(128) add128(_BitInt(128) a, _BitInt(128) b) { return a + b; }
static _BitInt(128) sub128(_BitInt(128) a, _BitInt(128) b) { return a - b; }
static _BitInt(128) mul128(_BitInt(128) a, _BitInt(128) b) { return a * b; }
static _BitInt(128) neg128(_BitInt(128) a) { return -a; }

int main(void) {
  volatile _BitInt(24) a24 = 100;
  volatile _BitInt(24) b24 = -7;
  volatile _BitInt(128) a128 = 1000000000000LL;
  volatile _BitInt(128) b128 = -3;
  printf("%d %d %d %d %lld %lld %lld %lld\n",
         (int)add24(a24, b24), (int)sub24(a24, b24), (int)mul24(a24, b24),
         (int)neg24(b24), (long long)add128(a128, b128),
         (long long)sub128(a128, b128), (long long)mul128(a128, b128),
         (long long)neg128(b128));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-std=c23 -ftrapv" }
// CHECK-NEXT: fn add24(a: i32, b: i32) -> i32 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: i32 = a.strict_add(b);
// CHECK-NEXT:         let [[T_1:__t[0-9]+]]: i32 = ([[T_0]] as i32) << 8 >> 8;
// CHECK-NEXT:         assert_eq!([[T_1]], [[T_0]], "_BitInt overflow");
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn sub24(a: i32, b: i32) -> i32 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: i32 = a.strict_sub(b);
// CHECK-NEXT:         let [[T_1]]: i32 = ([[T_0]] as i32) << 8 >> 8;
// CHECK-NEXT:         assert_eq!([[T_1]], [[T_0]], "_BitInt overflow");
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn mul24(a: i32, b: i32) -> i32 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: i32 = a.strict_mul(b);
// CHECK-NEXT:         let [[T_1]]: i32 = ([[T_0]] as i32) << 8 >> 8;
// CHECK-NEXT:         assert_eq!([[T_1]], [[T_0]], "_BitInt overflow");
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn neg24(a: i32) -> i32 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: i32 = a.strict_neg();
// CHECK-NEXT:         let [[T_1]]: i32 = ([[T_0]] as i32) << 8 >> 8;
// CHECK-NEXT:         assert_eq!([[T_1]], [[T_0]], "_BitInt overflow");
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn add128(
// CHECK-NEXT:     a: bitint::BInt<128, 2, 16, bitint::A8>,
// CHECK-NEXT:     b: bitint::BInt<128, 2, 16, bitint::A8>,
// CHECK-NEXT: ) -> bitint::BInt<128, 2, 16, bitint::A8> {
// CHECK-NEXT:     return a.strict_add(b);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn sub128(
// CHECK-NEXT:     a: bitint::BInt<128, 2, 16, bitint::A8>,
// CHECK-NEXT:     b: bitint::BInt<128, 2, 16, bitint::A8>,
// CHECK-NEXT: ) -> bitint::BInt<128, 2, 16, bitint::A8> {
// CHECK-NEXT:     return a.strict_sub(b);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn mul128(
// CHECK-NEXT:     a: bitint::BInt<128, 2, 16, bitint::A8>,
// CHECK-NEXT:     b: bitint::BInt<128, 2, 16, bitint::A8>,
// CHECK-NEXT: ) -> bitint::BInt<128, 2, 16, bitint::A8> {
// CHECK-NEXT:     return a.strict_mul(b);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn neg128(
// CHECK-NEXT:     a: bitint::BInt<128, 2, 16, bitint::A8>,
// CHECK-NEXT: ) -> bitint::BInt<128, 2, 16, bitint::A8> {
// CHECK-NEXT:     return a.strict_neg();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let a24: i32 = 100;
// CHECK-NEXT:     let b24: i32 = -7;
// CHECK-NEXT:     let a128: bitint::BInt<128, 2, 16, bitint::A8> = <bitint::BInt<128, 2, 16, bitint::A8>>::from_u128(
// CHECK-NEXT:         1000000000000,
// CHECK-NEXT:     );
// CHECK-NEXT:     let b128: bitint::BInt<128, 2, 16, bitint::A8> = <bitint::BInt<128, 2, 16, bitint::A8>>::from_i128(
// CHECK-NEXT:         -3,
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {} {} {} {} {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             add24(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(a24)),
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(b24)),
// CHECK-NEXT:             ) as i32
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             sub24(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(a24)),
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(b24)),
// CHECK-NEXT:             ) as i32
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             mul24(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(a24)),
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!(b24)),
// CHECK-NEXT:             ) as i32
// CHECK-NEXT:         },
// CHECK-NEXT:         neg24(unsafe { core::ptr::read_volatile(core::ptr::addr_of!(b24)) }) as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             add128(
// CHECK-NEXT:                     core::ptr::read_volatile(core::ptr::addr_of!(a128)),
// CHECK-NEXT:                     core::ptr::read_volatile(core::ptr::addr_of!(b128)),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_i128() as i64
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             sub128(
// CHECK-NEXT:                     core::ptr::read_volatile(core::ptr::addr_of!(a128)),
// CHECK-NEXT:                     core::ptr::read_volatile(core::ptr::addr_of!(b128)),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_i128() as i64
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             mul128(
// CHECK-NEXT:                     core::ptr::read_volatile(core::ptr::addr_of!(a128)),
// CHECK-NEXT:                     core::ptr::read_volatile(core::ptr::addr_of!(b128)),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .to_i128() as i64
// CHECK-NEXT:         },
// CHECK-NEXT:         neg128(unsafe { core::ptr::read_volatile(core::ptr::addr_of!(b128)) }).to_i128()
// CHECK-NEXT:             as i64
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
