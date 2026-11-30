#include <stdio.h>

int main(void) {
  __int128 a = ((__int128)1 << 126), b = ((__int128)1 << 126), r;
  int o = __builtin_add_overflow(a, b, &r);
  printf("%d %d\n", o, (int)(r >> 100));
  unsigned __int128 ua = ~(unsigned __int128)0, ur;
  o = __builtin_add_overflow(ua, (unsigned __int128)1, &ur);
  printf("%d %d\n", o, (int)ur);
  o = __builtin_mul_overflow(ua, (unsigned __int128)2, &ur);
  printf("%d %d\n", o, (int)(ur >> 120));
  o = __builtin_sub_overflow(a, (__int128)-1, &r);
  printf("%d\n", o);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let a: i128 = (1i32 as i128) << 126i32;
// CHECK-NEXT:     let b: i128 = (1i32 as i128) << 126i32;
// CHECK-NEXT:     let mut r: i128 = 0;
// CHECK-NEXT:     let mut o: i32 = ({
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: bitint::BInt<258, 5, 40, bitint::A8> = <bitint::BInt<258, 5, 40, bitint::A8>>::from_i128(
// CHECK-NEXT:                 a as i128,
// CHECK-NEXT:             )
// CHECK-NEXT:             .wrapping_add(<bitint::BInt<258, 5, 40, bitint::A8>>::from_i128(b as i128));
// CHECK-NEXT:         let [[T_1:__t[0-9]+]]: i128 = [[T_0]].to_i128() as i128;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(r) = [[T_1]];
// CHECK-NEXT:         }
// CHECK-NEXT:         [[T_0]].compare(<bitint::BInt<258, 5, 40, bitint::A8>>::from_i128([[T_1]] as i128))
// CHECK-NEXT:             != 0
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     println!("{} {}", o, (r >> 100i32) as i32);
// CHECK-NEXT:     let ua: u128 = !(0i32 as u128);
// CHECK-NEXT:     let mut ur: u128 = 0;
// CHECK-NEXT:     o = ({
// CHECK-NEXT:         let [[T_2:__t[0-9]+]]: bitint::BInt<258, 5, 40, bitint::A8> = <bitint::BInt<258, 5, 40, bitint::A8>>::from_u128(
// CHECK-NEXT:                 ua as u128,
// CHECK-NEXT:             )
// CHECK-NEXT:             .wrapping_add(
// CHECK-NEXT:                 <bitint::BInt<258, 5, 40, bitint::A8>>::from_u128((1i32 as u128) as u128),
// CHECK-NEXT:             );
// CHECK-NEXT:         let [[T_3:__t[0-9]+]]: u128 = [[T_2]].to_i128() as u128;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(ur) = [[T_3]];
// CHECK-NEXT:         }
// CHECK-NEXT:         [[T_2]].compare(<bitint::BInt<258, 5, 40, bitint::A8>>::from_u128([[T_3]] as u128))
// CHECK-NEXT:             != 0
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     println!("{} {}", o, ur as i32);
// CHECK-NEXT:     o = ({
// CHECK-NEXT:         let [[T_4:__t[0-9]+]]: bitint::BInt<258, 5, 40, bitint::A8> = <bitint::BInt<258, 5, 40, bitint::A8>>::from_u128(
// CHECK-NEXT:                 ua as u128,
// CHECK-NEXT:             )
// CHECK-NEXT:             .wrapping_mul(
// CHECK-NEXT:                 <bitint::BInt<258, 5, 40, bitint::A8>>::from_u128((2i32 as u128) as u128),
// CHECK-NEXT:             );
// CHECK-NEXT:         let [[T_5:__t[0-9]+]]: u128 = [[T_4]].to_i128() as u128;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(ur) = [[T_5]];
// CHECK-NEXT:         }
// CHECK-NEXT:         [[T_4]].compare(<bitint::BInt<258, 5, 40, bitint::A8>>::from_u128([[T_5]] as u128))
// CHECK-NEXT:             != 0
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     println!("{} {}", o, (ur >> 120i32) as i32);
// CHECK-NEXT:     o = ({
// CHECK-NEXT:         let [[T_6:__t[0-9]+]]: bitint::BInt<258, 5, 40, bitint::A8> = <bitint::BInt<258, 5, 40, bitint::A8>>::from_i128(
// CHECK-NEXT:                 a as i128,
// CHECK-NEXT:             )
// CHECK-NEXT:             .wrapping_sub(
// CHECK-NEXT:                 <bitint::BInt<258, 5, 40, bitint::A8>>::from_i128(
// CHECK-NEXT:                     (-1i32 as i128) as i128,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             );
// CHECK-NEXT:         let [[T_7:__t[0-9]+]]: i128 = [[T_6]].to_i128() as i128;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *core::ptr::addr_of_mut!(r) = [[T_7]];
// CHECK-NEXT:         }
// CHECK-NEXT:         [[T_6]].compare(<bitint::BInt<258, 5, 40, bitint::A8>>::from_i128([[T_7]] as i128))
// CHECK-NEXT:             != 0
// CHECK-NEXT:     }) as i32;
// CHECK-NEXT:     println!("{}", o);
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
