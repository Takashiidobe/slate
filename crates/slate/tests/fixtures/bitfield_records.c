#include <stdio.h>

struct Flags {
  unsigned  x : 3;
  unsigned  set_x : 3;
  int       a : 4;
  unsigned  A : 4;
  int       type : 5;
  int       : 4;
  _Bool     ready : 1;
  char      tag;
  int       _flags2 : 24;
  long long wide : 40;
  _Bool     last : 1;
  int       : 0;
  short     after;
};

union Overlay {
  unsigned whole;
  struct {
    unsigned low : 12;
    unsigned high : 20;
  } parts;
  int signed_bits : 7;
};

static struct Flags global = {5, 2, -3, 9, -11, 1, 'g', -200, -5000000000LL, 1, 77};

static void bump(struct Flags *flags) {
  flags->a += 3;
  flags->wide++;
  flags->_flags2 = flags->_flags2 * 2;
  flags->ready = !flags->ready;
}

int main(void) {
  struct Flags local = {0};
  local.x       = 9;
  local.set_x   = 7;
  local.a       = -8;
  local.A       = 15;
  local.type    = 15;
  local.ready   = 1;
  local.tag     = 't';
  local._flags2 = 0x7fffff;
  local.wide    = 549755813887LL;
  local.last    = 1;
  local.after   = -2;
  int assigned  = (local.x = 12);
  printf("%d %u %u %d %u %d %d %c %d %lld %d %d %d\n", assigned, local.x, local.set_x,
         local.a, local.A, local.type, local.ready, local.tag, local._flags2,
         local.wide, local.last, local.after, (int)sizeof(struct Flags));
  bump(&local);
  bump(&global);
  printf("%d %lld %d %d\n", local.a, local.wide, local._flags2, local.ready);
  printf("%u %u %d %u %d %d %c %d %lld %d %d\n", global.x, global.set_x, global.a,
         global.A, global.type, global.ready, global.tag, global._flags2, global.wide,
         global.last, global.after);

  union Overlay overlay;
  overlay.whole = 0xabcdef12u;
  printf("%x %x %d\n", overlay.parts.low, overlay.parts.high, overlay.signed_bits);
  overlay.parts.high = 0x12345;
  overlay.signed_bits = -1;
  printf("%x %d\n", overlay.whole, (int)sizeof(union Overlay));

  fprintf(stdout, "%s\n", "file ok");
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(8))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Flags {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits9U0,
// CHECK-NEXT:     tag: i8,
// CHECK-NEXT:     __slate_bits_1: __slate_bits::__SlateBits9U1,
// CHECK-NEXT:     __slate_pad_3: [u8; 1],
// CHECK-NEXT:     __slate_bits_2: __slate_bits::__SlateBits9U2,
// CHECK-NEXT:     __slate_pad_5: [u8; 2],
// CHECK-NEXT:     after: i16,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union Overlay {
// CHECK-NEXT:     whole: u32,
// CHECK-NEXT:     parts: __SlateRecord_bitfield_records_c_21,
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits10U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_bitfield_records_c_21 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits11U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits9U0 {
// CHECK-NEXT:         pub bytes: [u8; 3],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits9U1 {
// CHECK-NEXT:         pub bytes: [u8; 3],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits9U2 {
// CHECK-NEXT:         pub bytes: [u8; 6],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u32, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits11U0 {
// CHECK-NEXT:         #[bits(12)]
// CHECK-NEXT:         pub low: u32,
// CHECK-NEXT:         #[bits(20)]
// CHECK-NEXT:         pub high: u32,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits10U0 {
// CHECK-NEXT:         #[bits(7)]
// CHECK-NEXT:         pub signed_bits: i32,
// CHECK-NEXT:         #[bits(1, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn fflush(_0: *mut slate_support::FILE) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits9U0 {
// CHECK-NEXT:     const fn __get_x(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 0, 3) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_x(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 3, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_set_x(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 3, 3) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_set_x(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 3, 3, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_a(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 6, 4) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_a(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 6, 4, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_A(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 10, 4) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_A(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 10, 4, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_type(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 14, 5) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_type(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 14, 5, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_ready(&self) -> bool {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 23, 1) != 0
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_ready(&mut self, value: bool) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 23, 1, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits9U1 {
// CHECK-NEXT:     const fn __get__flags2(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 0, 24) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set__flags2(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 24, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits9U2 {
// CHECK-NEXT:     const fn __get_wide(&self) -> i64 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 0, 40) as i64
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_wide(&mut self, value: i64) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 40, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_last(&self) -> bool {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 40, 1) != 0
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_last(&mut self, value: bool) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 40, 1, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut global: Flags = {
// CHECK-NEXT:     let mut [[T_0:__t[0-9]+]]: Flags = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_x(5u32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_set_x(2u32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_a(-3i32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_A(9u32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_type(-11i32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_ready(true);
// CHECK-NEXT:     [[T_0]].tag = 103i8;
// CHECK-NEXT:     [[T_0]].__slate_bits_1.__set__flags2(-200i32);
// CHECK-NEXT:     [[T_0]].__slate_bits_2.__set_wide(-5000000000i64);
// CHECK-NEXT:     [[T_0]].__slate_bits_2.__set_last(true);
// CHECK-NEXT:     [[T_0]].after = 77i16;
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: fn bump(flags: *mut Flags) {
// CHECK-NEXT:     let [[T_0]] = (unsafe { (*flags).__slate_bits_0.__get_a() }) + 3;
// CHECK-NEXT:     unsafe { (*flags).__slate_bits_0.__set_a([[T_0]]) };
// CHECK-NEXT:     let [[T_1:__t[0-9]+]] = (unsafe { (*flags).__slate_bits_2.__get_wide() }) + 1;
// CHECK-NEXT:     unsafe { (*flags).__slate_bits_2.__set_wide([[T_1]]) };
// CHECK-NEXT:     let [[T_2:__t[0-9]+]] = (unsafe { (*flags).__slate_bits_1.__get__flags2() }) * 2;
// CHECK-NEXT:     unsafe { (*flags).__slate_bits_1.__set__flags2([[T_2]]) };
// CHECK-NEXT:     let [[T_3:__t[0-9]+]] = !unsafe { (*flags).__slate_bits_0.__get_ready() };
// CHECK-NEXT:     unsafe { (*flags).__slate_bits_0.__set_ready([[T_3]]) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut local: Flags = {
// CHECK-NEXT:         let mut [[T_0]]: Flags = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].__slate_bits_0.__set_x(0u32);
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     local.__slate_bits_0.__set_x(9u32);
// CHECK-NEXT:     local.__slate_bits_0.__set_set_x(7u32);
// CHECK-NEXT:     local.__slate_bits_0.__set_a(-8i32);
// CHECK-NEXT:     local.__slate_bits_0.__set_A(15u32);
// CHECK-NEXT:     local.__slate_bits_0.__set_type(15i32);
// CHECK-NEXT:     local.__slate_bits_0.__set_ready(true);
// CHECK-NEXT:     local.tag = 116;
// CHECK-NEXT:     local.__slate_bits_1.__set__flags2(8388607i32);
// CHECK-NEXT:     local.__slate_bits_2.__set_wide(549755813887i64);
// CHECK-NEXT:     local.__slate_bits_2.__set_last(true);
// CHECK-NEXT:     local.after = -2;
// CHECK-NEXT:     local.__slate_bits_0.__set_x(12u32);
// CHECK-NEXT:     let assigned: i32 = 4;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %u %u %d %u %d %d %c %d %lld %d %d %d\n".as_ptr(),
// CHECK-NEXT:             assigned,
// CHECK-NEXT:             local.__slate_bits_0.__get_x() as i32,
// CHECK-NEXT:             local.__slate_bits_0.__get_set_x() as i32,
// CHECK-NEXT:             local.__slate_bits_0.__get_a(),
// CHECK-NEXT:             local.__slate_bits_0.__get_A() as i32,
// CHECK-NEXT:             local.__slate_bits_0.__get_type(),
// CHECK-NEXT:             local.__slate_bits_0.__get_ready() as i32,
// CHECK-NEXT:             local.tag as i32,
// CHECK-NEXT:             local.__slate_bits_1.__get__flags2(),
// CHECK-NEXT:             local.__slate_bits_2.__get_wide(),
// CHECK-NEXT:             local.__slate_bits_2.__get_last() as i32,
// CHECK-NEXT:             local.after as i32,
// CHECK-NEXT:             core::mem::size_of::<Flags>() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     bump(core::ptr::addr_of_mut!(local));
// CHECK-NEXT:     bump(core::ptr::addr_of_mut!(global));
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %lld %d %d\n".as_ptr(),
// CHECK-NEXT:             local.__slate_bits_0.__get_a(),
// CHECK-NEXT:             local.__slate_bits_2.__get_wide(),
// CHECK-NEXT:             local.__slate_bits_1.__get__flags2(),
// CHECK-NEXT:             local.__slate_bits_0.__get_ready() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %u %d %u %d %d %c %d %lld %d %d\n".as_ptr(),
// CHECK-NEXT:             (*core::ptr::addr_of!(global.__slate_bits_0)).__get_x() as i32,
// CHECK-NEXT:             (*core::ptr::addr_of!(global.__slate_bits_0)).__get_set_x() as i32,
// CHECK-NEXT:             (*core::ptr::addr_of!(global.__slate_bits_0)).__get_a(),
// CHECK-NEXT:             (*core::ptr::addr_of!(global.__slate_bits_0)).__get_A() as i32,
// CHECK-NEXT:             (*core::ptr::addr_of!(global.__slate_bits_0)).__get_type(),
// CHECK-NEXT:             (*core::ptr::addr_of!(global.__slate_bits_0)).__get_ready() as i32,
// CHECK-NEXT:             global.tag as i32,
// CHECK-NEXT:             (*core::ptr::addr_of!(global.__slate_bits_1)).__get__flags2(),
// CHECK-NEXT:             (*core::ptr::addr_of!(global.__slate_bits_2)).__get_wide(),
// CHECK-NEXT:             (*core::ptr::addr_of!(global.__slate_bits_2)).__get_last() as i32,
// CHECK-NEXT:             global.after as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     let mut overlay: Overlay = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     overlay.whole = 2882400018;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%x %x %d\n".as_ptr(),
// CHECK-NEXT:             overlay.parts.__slate_bits_0.__get_low() as i32,
// CHECK-NEXT:             overlay.parts.__slate_bits_0.__get_high() as i32,
// CHECK-NEXT:             overlay.__slate_bits_0.__get_signed_bits(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     unsafe { overlay.parts.__slate_bits_0.__set_high(74565u32) };
// CHECK-NEXT:     unsafe { overlay.__slate_bits_0.__set_signed_bits(-1i32) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%x %d\n".as_ptr(),
// CHECK-NEXT:             overlay.whole,
// CHECK-NEXT:             core::mem::size_of::<Overlay>() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::fprintf(
// CHECK-NEXT:             slate_support::stdout(),
// CHECK-NEXT:             c"%s\n".as_ptr(),
// CHECK-NEXT:             c"file ok".as_ptr() as *mut i8,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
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
