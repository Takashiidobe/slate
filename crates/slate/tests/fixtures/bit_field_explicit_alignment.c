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
  int a : 6;
  int b : 3 __attribute__((aligned(8)));
  int c : 4;
} aligned_member;

typedef struct __attribute__((packed)) {
  char a;
  unsigned b : 17 __attribute__((aligned(2)));
  unsigned c : 5;
} packed_record;

typedef struct {
  aligned_member inner;
  short a : 9;
  char b : 2 __attribute__((aligned(4)));
} nested;

int main(void) {
  SHOW(aligned_member, value.a = 21; value.b = 3; value.c = 5;);
  SHOW(packed_record, value.a = 1; value.b = 70000; value.c = 21;);
  SHOW(nested, value.inner.b = 2; value.a = 77; value.b = 1;);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(8))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_bit_field_explicit_alignment_c_17 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits1U0,
// CHECK-NEXT:     __slate_pad_1: [u8; 7],
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits1U1,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(2))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_bit_field_explicit_alignment_c_23 {
// CHECK-NEXT:     a: i8,
// CHECK-NEXT:     __slate_pad_1: [u8; 1],
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits3U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_bit_field_explicit_alignment_c_29 {
// CHECK-NEXT:     inner: __SlateRecord_bit_field_explicit_alignment_c_17,
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits5U0,
// CHECK-NEXT:     __slate_pad_2: [u8; 2],
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits5U1,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_bit_field_explicit_alignment_c_36 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_bit_field_explicit_alignment_c_17,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_bit_field_explicit_alignment_c_37 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_bit_field_explicit_alignment_c_23,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_bit_field_explicit_alignment_c_38 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_bit_field_explicit_alignment_c_29,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits1U0 {
// CHECK-NEXT:         #[bits(6)]
// CHECK-NEXT:         pub a: i32,
// CHECK-NEXT:         #[bits(2, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits1U1 {
// CHECK-NEXT:         #[bits(3)]
// CHECK-NEXT:         pub b: i32,
// CHECK-NEXT:         #[bits(4)]
// CHECK-NEXT:         pub c: i32,
// CHECK-NEXT:         #[bits(1, access = na)]
// CHECK-NEXT:         pub __slate_pad_2: u8,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits3U0 {
// CHECK-NEXT:         pub bytes: [u8; 3],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u16, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits5U0 {
// CHECK-NEXT:         #[bits(9)]
// CHECK-NEXT:         pub a: i16,
// CHECK-NEXT:         #[bits(7, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits5U1 {
// CHECK-NEXT:         #[bits(2)]
// CHECK-NEXT:         pub b: i8,
// CHECK-NEXT:         #[bits(6, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits3U0 {
// CHECK-NEXT:     const fn __get_b(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 0, 17) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_b(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 17, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_c(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 17, 5) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_c(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 17, 5, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut placed: __SlateRecord_bit_field_explicit_alignment_c_36 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut value: __SlateRecord_bit_field_explicit_alignment_c_17 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_bit_field_explicit_alignment_c_17>()
// CHECK-NEXT:                 as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.__slate_bits_0.__set_a(21i32);
// CHECK-NEXT:     value.__slate_bits_1.__set_b(3i32);
// CHECK-NEXT:     value.__slate_bits_1.__set_c(5i32);
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "aligned_member {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_bit_field_explicit_alignment_c_17>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_bit_field_explicit_alignment_c_17>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_bit_field_explicit_alignment_c_17>()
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
// CHECK-NEXT:     let mut placed: __SlateRecord_bit_field_explicit_alignment_c_37 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut value: __SlateRecord_bit_field_explicit_alignment_c_23 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_bit_field_explicit_alignment_c_23>()
// CHECK-NEXT:                 as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.a = 1;
// CHECK-NEXT:     value.__slate_bits_0.__set_b(70000u32);
// CHECK-NEXT:     value.__slate_bits_0.__set_c(21u32);
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "packed_record {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_bit_field_explicit_alignment_c_23>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_bit_field_explicit_alignment_c_23>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_bit_field_explicit_alignment_c_23>()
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
// CHECK-NEXT:     let mut placed: __SlateRecord_bit_field_explicit_alignment_c_38 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut value: __SlateRecord_bit_field_explicit_alignment_c_29 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_bit_field_explicit_alignment_c_29>()
// CHECK-NEXT:                 as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.inner.__slate_bits_1.__set_b(2i32);
// CHECK-NEXT:     value.__slate_bits_0.__set_a(77i16);
// CHECK-NEXT:     value.__slate_bits_1.__set_b(1i8);
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "nested {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_bit_field_explicit_alignment_c_29>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_bit_field_explicit_alignment_c_29>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_bit_field_explicit_alignment_c_29>()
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
