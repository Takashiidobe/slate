/* { dg-options "-fpack-struct=1" } */
#include <stdio.h>
#include <string.h>

#define SHOW(type, ...) \
  do { \
    struct { char c; type t; } placed; \
    type value; \
    memset(&value, 0, sizeof value); \
    __VA_ARGS__ \
    printf(#type " %d %d %d:", (int)sizeof(type), (int)_Alignof(type), \
           (int)((char *)&placed.t - (char *)&placed)); \
    for (unsigned i = 0; i < sizeof value; i++) \
      printf(" %02x", ((unsigned char *)&value)[i]); \
    printf("\n"); \
  } while (0)

typedef struct {
  long long a : 20;
  long long : 0;
  unsigned b : 15;
  short c[2];
} flagged;

#pragma pack(2)
typedef struct {
  char a : 3;
  int : 0;
  int b : 9;
  char c;
} pragma_wider;
#pragma pack()

typedef struct __attribute__((aligned(32))) {
  char a;
  long long : 0;
  short b;
} over_aligned;

int main(void) {
  SHOW(flagged, value.a = 1234; value.b = 4321; value.c[1] = 77;);
  SHOW(pragma_wider, value.a = 2; value.b = 200; value.c = 9;);
  SHOW(over_aligned, value.a = 3; value.b = 300;);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-fpack-struct=1" }
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_flag_pack_struct_zero_width_c_18 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits1U0,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits1U1,
// CHECK-NEXT:     c: [i16; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(2))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_flag_pack_struct_zero_width_c_26 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits3U0,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits3U1,
// CHECK-NEXT:     c: i8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(32))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_flag_pack_struct_zero_width_c_34 {
// CHECK-NEXT:     a: core::mem::MaybeUninit<[u8; 1]>,
// CHECK-NEXT:     b: core::mem::MaybeUninit<[u8; 2]>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_flag_pack_struct_zero_width_c_41 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_flag_pack_struct_zero_width_c_18,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_flag_pack_struct_zero_width_c_42 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: core::mem::MaybeUninit<[u8; 4]>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_flag_pack_struct_zero_width_c_43 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: core::mem::MaybeUninit<[u8; 32]>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits1U0 {
// CHECK-NEXT:         pub bytes: [u8; 3],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits1U1 {
// CHECK-NEXT:         pub bytes: [u8; 2],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits3U0 {
// CHECK-NEXT:         #[bits(3)]
// CHECK-NEXT:         pub a: i8,
// CHECK-NEXT:         #[bits(5, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits3U1 {
// CHECK-NEXT:         pub bytes: [u8; 2],
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits1U0 {
// CHECK-NEXT:     const fn __get_a(&self) -> i64 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 0, 20) as i64
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_a(&mut self, value: i64) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 20, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits1U1 {
// CHECK-NEXT:     const fn __get_b(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 0, 15) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_b(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 15, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits3U1 {
// CHECK-NEXT:     const fn __get_b(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 0, 9) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_b(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 9, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut placed: __SlateRecord_flag_pack_struct_zero_width_c_41 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut value: __SlateRecord_flag_pack_struct_zero_width_c_18 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_flag_pack_struct_zero_width_c_18>()
// CHECK-NEXT:                 as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.__slate_bits_0.__set_a(1234i64);
// CHECK-NEXT:     value.__slate_bits_1.__set_b(4321u32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!(value.c) as *mut i16).add(1).write_unaligned(77i16)
// CHECK-NEXT:     };
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "flagged {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_flag_pack_struct_zero_width_c_18>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_flag_pack_struct_zero_width_c_18>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_flag_pack_struct_zero_width_c_18>()
// CHECK-NEXT:             as u64) {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_flag_pack_struct_zero_width_c_42 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut value: __SlateRecord_flag_pack_struct_zero_width_c_26 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_flag_pack_struct_zero_width_c_26>()
// CHECK-NEXT:                 as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.__slate_bits_0.__set_a(2i8);
// CHECK-NEXT:     value.__slate_bits_1.__set_b(200i32);
// CHECK-NEXT:     value.c = 9;
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "pragma_wider {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_flag_pack_struct_zero_width_c_26>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_flag_pack_struct_zero_width_c_26>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((((core::ptr::addr_of_mut!(placed.t)
// CHECK-NEXT:                     as *mut __SlateRecord_flag_pack_struct_zero_width_c_26)
// CHECK-NEXT:                     as *mut __SlateRecord_flag_pack_struct_zero_width_c_26) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_flag_pack_struct_zero_width_c_26>()
// CHECK-NEXT:             as u64) {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     let mut placed: __SlateRecord_flag_pack_struct_zero_width_c_43 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut value: __SlateRecord_flag_pack_struct_zero_width_c_34 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_flag_pack_struct_zero_width_c_34>()
// CHECK-NEXT:                 as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { (core::ptr::addr_of_mut!(value.a) as *mut i8).write_unaligned(3i8) };
// CHECK-NEXT:     unsafe { (core::ptr::addr_of_mut!(value.b) as *mut i16).write_unaligned(300i16) };
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "over_aligned {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_flag_pack_struct_zero_width_c_34>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_flag_pack_struct_zero_width_c_34>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((((core::ptr::addr_of_mut!(placed.t)
// CHECK-NEXT:                     as *mut __SlateRecord_flag_pack_struct_zero_width_c_34)
// CHECK-NEXT:                     as *mut __SlateRecord_flag_pack_struct_zero_width_c_34) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_flag_pack_struct_zero_width_c_34>()
// CHECK-NEXT:             as u64) {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c" %02x".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(value) as *mut u8).add(i as usize) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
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
