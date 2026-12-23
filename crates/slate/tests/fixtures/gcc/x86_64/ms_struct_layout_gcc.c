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

#define MS __attribute__((ms_struct))

typedef union MS { long long a; } wide_union;
typedef union MS { unsigned a : 20; unsigned b : 9; long long c; long d[2]; } mixed_union;
typedef union MS { int a : 9; int : 0; signed b : 7; } bit_union;
typedef union MS { unsigned char a : 7; long b : 20; long c : 31; } narrow_bits;
typedef union MS { char : 0; short a : 15; } leading_zero;
typedef struct MS { long long a[0]; int b; } empty_array;
typedef struct MS { char a : 3; char : 0; long long b : 40; short c; } runs;
typedef struct MS { int a; long long b : 7; } trailing_bits;
typedef struct MS __attribute__((packed)) { short a : 4; long b; int c : 17; long long : 0; } packed_bits;
typedef struct MS { char a; wide_union b; } nested_ms;
typedef struct { char a; wide_union b; trailing_bits c; } nested_plain;
typedef struct MS { char a; union { long long b; long c[3]; } d; double e; } blocks;

int main(void) {
  SHOW(wide_union, value.a = 12345678901ll;);
  SHOW(mixed_union, value.a = 500000;);
  SHOW(mixed_union, value.d[1] = 7;);
  SHOW(bit_union, value.a = 200;);
  SHOW(narrow_bits, value.c = 100000;);
  SHOW(leading_zero, value.a = 3000;);
  SHOW(empty_array, value.b = 9;);
  SHOW(runs, value.a = 2; value.b = 98765432; value.c = 8;);
  SHOW(trailing_bits, value.a = 4; value.b = 33;);
  SHOW(packed_bits, value.a = 5; value.b = 6; value.c = 1234;);
  SHOW(nested_ms, value.a = 1; value.b.a = 2;);
  SHOW(nested_plain, value.a = 1; value.b.a = 2; value.c.a = 3; value.c.b = 4;);
  SHOW(blocks, value.a = 1; value.d.c[2] = 2; value.e = 0.5;);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_ms_struct_layout_gcc_c_19 {
// CHECK-NEXT:     a: i64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_gcc_c_19 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         a: 0i64,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_ms_struct_layout_gcc_c_20 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits3U0,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits3U1,
// CHECK-NEXT:     c: i64,
// CHECK-NEXT:     d: [i64; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_gcc_c_20 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         d: [0i64; 2],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_ms_struct_layout_gcc_c_21 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits5U0,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits5U1,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_ms_struct_layout_gcc_c_22 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits7U0,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits7U1,
// CHECK-NEXT:     __slate_bits_2: __slate_bits::__SlateBits7U2,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_ms_struct_layout_gcc_c_23 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits9U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_24 {
// CHECK-NEXT:     a: [i64; 0],
// CHECK-NEXT:     b: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_gcc_c_24 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         a: [0i64; 0],
// CHECK-NEXT:         b: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_25 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits13U0,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits13U1,
// CHECK-NEXT:     c: i16,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_26 {
// CHECK-NEXT:     a: i32,
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits15U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(8))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_27 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits17U0,
// CHECK-NEXT:     b: core::mem::MaybeUninit<[u8; 8]>,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits17U1,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_28 {
// CHECK-NEXT:     a: i8,
// CHECK-NEXT:     b: __SlateRecord_ms_struct_layout_gcc_c_19,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_gcc_c_28 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         a: 0i8,
// CHECK-NEXT:         b: __SlateRecord_ms_struct_layout_gcc_c_19::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_29 {
// CHECK-NEXT:     a: i8,
// CHECK-NEXT:     b: __SlateRecord_ms_struct_layout_gcc_c_19,
// CHECK-NEXT:     c: __SlateRecord_ms_struct_layout_gcc_c_26,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_30 {
// CHECK-NEXT:     a: i8,
// CHECK-NEXT:     d: __SlateRecord_ms_struct_layout_gcc_c_30_2,
// CHECK-NEXT:     e: f64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_gcc_c_30 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         a: 0i8,
// CHECK-NEXT:         d: __SlateRecord_ms_struct_layout_gcc_c_30_2::ZERO,
// CHECK-NEXT:         e: 0 as f64,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_ms_struct_layout_gcc_c_30_2 {
// CHECK-NEXT:     b: i64,
// CHECK-NEXT:     c: [i64; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_gcc_c_30_2 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: [0i64; 3],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_33 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_gcc_c_19,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_gcc_c_33 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: 0i8,
// CHECK-NEXT:         t: __SlateRecord_ms_struct_layout_gcc_c_19::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_34 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_gcc_c_20,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_gcc_c_34 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: 0i8,
// CHECK-NEXT:         t: __SlateRecord_ms_struct_layout_gcc_c_20::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_35 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_gcc_c_20,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_gcc_c_35 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: 0i8,
// CHECK-NEXT:         t: __SlateRecord_ms_struct_layout_gcc_c_20::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_36 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_gcc_c_21,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_37 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_gcc_c_22,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_38 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_gcc_c_23,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_39 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_gcc_c_24,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_gcc_c_39 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: 0i8,
// CHECK-NEXT:         t: __SlateRecord_ms_struct_layout_gcc_c_24::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_40 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_gcc_c_25,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_41 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_gcc_c_26,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_42 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_gcc_c_27,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_43 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_gcc_c_28,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_gcc_c_43 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: 0i8,
// CHECK-NEXT:         t: __SlateRecord_ms_struct_layout_gcc_c_28::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_44 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_gcc_c_29,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_ms_struct_layout_gcc_c_45 {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     t: __SlateRecord_ms_struct_layout_gcc_c_30,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_ms_struct_layout_gcc_c_45 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         c: 0i8,
// CHECK-NEXT:         t: __SlateRecord_ms_struct_layout_gcc_c_30::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[bitfields::bitfield(u32, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits3U0 {
// CHECK-NEXT:         #[bits(20)]
// CHECK-NEXT:         pub a: u32,
// CHECK-NEXT:         #[bits(12, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u16,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u32, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits3U1 {
// CHECK-NEXT:         #[bits(9)]
// CHECK-NEXT:         pub b: u32,
// CHECK-NEXT:         #[bits(23, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u32,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u32, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits5U0 {
// CHECK-NEXT:         #[bits(9)]
// CHECK-NEXT:         pub a: i32,
// CHECK-NEXT:         #[bits(23, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u32,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u32, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits5U1 {
// CHECK-NEXT:         #[bits(7)]
// CHECK-NEXT:         pub b: i32,
// CHECK-NEXT:         #[bits(25, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u32,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits7U0 {
// CHECK-NEXT:         #[bits(7)]
// CHECK-NEXT:         pub a: u8,
// CHECK-NEXT:         #[bits(1, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u64, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits7U1 {
// CHECK-NEXT:         #[bits(20)]
// CHECK-NEXT:         pub b: i64,
// CHECK-NEXT:         #[bits(44, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u64,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u64, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits7U2 {
// CHECK-NEXT:         #[bits(31)]
// CHECK-NEXT:         pub c: i64,
// CHECK-NEXT:         #[bits(33, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u64,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u16, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits9U0 {
// CHECK-NEXT:         #[bits(15)]
// CHECK-NEXT:         pub a: i16,
// CHECK-NEXT:         #[bits(1, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits13U0 {
// CHECK-NEXT:         #[bits(3)]
// CHECK-NEXT:         pub a: i8,
// CHECK-NEXT:         #[bits(5, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u64, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits13U1 {
// CHECK-NEXT:         #[bits(40)]
// CHECK-NEXT:         pub b: i64,
// CHECK-NEXT:         #[bits(24, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u32,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u64, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits15U0 {
// CHECK-NEXT:         #[bits(7)]
// CHECK-NEXT:         pub b: i64,
// CHECK-NEXT:         #[bits(57, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u64,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u16, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits17U0 {
// CHECK-NEXT:         #[bits(4)]
// CHECK-NEXT:         pub a: i16,
// CHECK-NEXT:         #[bits(12, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u16,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits17U1 {
// CHECK-NEXT:         pub bytes: [u8; 4],
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits17U1 {
// CHECK-NEXT:     const fn __get_c(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 0, 17) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_c(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 17, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_gcc_c_33 = __SlateRecord_ms_struct_layout_gcc_c_33::ZERO;
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_gcc_c_19 = __SlateRecord_ms_struct_layout_gcc_c_19::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_19>() as u64)
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.a = 12345678901;
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "wide_union {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_19>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_gcc_c_19>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_19>() as u64) {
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
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_gcc_c_34 = __SlateRecord_ms_struct_layout_gcc_c_34::ZERO;
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_gcc_c_20 = __SlateRecord_ms_struct_layout_gcc_c_20::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_20>() as u64)
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { value.__slate_bits_0.__set_a(500000u32) };
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "mixed_union {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_20>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_gcc_c_20>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_20>() as u64) {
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
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_gcc_c_35 = __SlateRecord_ms_struct_layout_gcc_c_35::ZERO;
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_gcc_c_20 = __SlateRecord_ms_struct_layout_gcc_c_20::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_20>() as u64)
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         value.d[1] = 7;
// CHECK-NEXT:     }
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "mixed_union {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_20>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_gcc_c_20>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_20>() as u64) {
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
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_gcc_c_36 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_gcc_c_21 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_21>() as u64)
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { value.__slate_bits_0.__set_a(200i32) };
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "bit_union {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_21>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_gcc_c_21>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_21>() as u64) {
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
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_gcc_c_37 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_gcc_c_22 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_22>() as u64)
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { value.__slate_bits_2.__set_c(100000i64) };
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "narrow_bits {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_22>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_gcc_c_22>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_22>() as u64) {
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
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_gcc_c_38 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_gcc_c_23 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_23>() as u64)
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { value.__slate_bits_0.__set_a(3000i16) };
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "leading_zero {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_23>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_gcc_c_23>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_23>() as u64) {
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
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_gcc_c_39 = __SlateRecord_ms_struct_layout_gcc_c_39::ZERO;
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_gcc_c_24 = __SlateRecord_ms_struct_layout_gcc_c_24::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_24>() as u64)
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.b = 9;
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "empty_array {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_24>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_gcc_c_24>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_24>() as u64) {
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
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_gcc_c_40 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_gcc_c_25 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_25>() as u64)
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.__slate_bits_0.__set_a(2i8);
// CHECK-NEXT:     value.__slate_bits_1.__set_b(98765432i64);
// CHECK-NEXT:     value.c = 8;
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "runs {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_25>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_gcc_c_25>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_25>() as u64) {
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
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_gcc_c_41 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_gcc_c_26 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_26>() as u64)
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.a = 4;
// CHECK-NEXT:     value.__slate_bits_0.__set_b(33i64);
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "trailing_bits {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_26>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_gcc_c_26>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_26>() as u64) {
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
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_gcc_c_42 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_gcc_c_27 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_27>() as u64)
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.__slate_bits_0.__set_a(5i16);
// CHECK-NEXT:     unsafe { (core::ptr::addr_of_mut!(value.b) as *mut i64).write_unaligned(6i64) };
// CHECK-NEXT:     value.__slate_bits_1.__set_c(1234i32);
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "packed_bits {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_27>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_gcc_c_27>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_27>() as u64) {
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
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_gcc_c_43 = __SlateRecord_ms_struct_layout_gcc_c_43::ZERO;
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_gcc_c_28 = __SlateRecord_ms_struct_layout_gcc_c_28::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_28>() as u64)
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.a = 1;
// CHECK-NEXT:     value.b.a = 2;
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "nested_ms {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_28>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_gcc_c_28>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_28>() as u64) {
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
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_gcc_c_44 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_gcc_c_29 = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_29>() as u64)
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.a = 1;
// CHECK-NEXT:     value.b.a = 2;
// CHECK-NEXT:     value.c.a = 3;
// CHECK-NEXT:     value.c.__slate_bits_0.__set_b(4i64);
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "nested_plain {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_29>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_gcc_c_29>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_29>() as u64) {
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
// CHECK-NEXT:     let mut placed: __SlateRecord_ms_struct_layout_gcc_c_45 = __SlateRecord_ms_struct_layout_gcc_c_45::ZERO;
// CHECK-NEXT:     let mut value: __SlateRecord_ms_struct_layout_gcc_c_30 = __SlateRecord_ms_struct_layout_gcc_c_30::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_30>() as u64)
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     value.a = 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         value.d.c[2] = 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     value.e = 0.5f64;
// CHECK-NEXT:     print!(
// CHECK-NEXT:         "blocks {} {} {}:",
// CHECK-NEXT:         core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_30>() as i32,
// CHECK-NEXT:         core::mem::align_of::<__SlateRecord_ms_struct_layout_gcc_c_30>() as i32,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((core::ptr::addr_of_mut!(placed.t) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(placed) as *mut i8) as *mut i8)
// CHECK-NEXT:                 as i64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<__SlateRecord_ms_struct_layout_gcc_c_30>() as u64) {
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
