#include <stdio.h>
#include <string.h>

#define BIG __attribute__((scalar_storage_order("big-endian")))

struct BIG bits {
  unsigned x : 3, y : 13;
  unsigned long long wide : 40;
  int s : 5;
  _Bool flag : 1;
  int after;
};

struct BIG __attribute__((packed)) straddle {
  unsigned a : 2;
  unsigned word : 32;
  signed b : 9;
  unsigned long long big : 61;
  unsigned c : 1;
};

union BIG overlay {
  struct BIG { unsigned version : 4, length : 4, tos : 8, total : 16; } f;
  unsigned char bytes[4];
};

struct bits global = {5, 0x91a, 0x0102030405, -3, 1, 0x11223344};
struct straddle packed = {2, 0x12345678, -5, 0x123456789abcdefull, 1};

static void dump(const char *name, const void *p, size_t n) {
  const unsigned char *bytes = p;
  printf("%s:", name);
  for (size_t i = 0; i < n; i++)
    printf(" %02x", bytes[i]);
  printf("\n");
}

int main(void) {
  dump("global", &global, sizeof global);
  dump("packed", &packed, sizeof packed);
  struct bits b;
  memset(&b, 0, sizeof b);
  b.x = 7;
  b.y = 0x1555;
  b.wide = 0xaabbccddeeull;
  b.s = 9;
  b.flag = 2;
  b.after = 1;
  dump("stored", &b, sizeof b);
  b.x++;
  b.y -= 0x1000;
  b.wide >>= 4;
  int s = b.s = -20;
  b.s--;
  printf("%u %x %llx %d %d %d %d\n", b.x, b.y, (unsigned long long)b.wide, s,
         b.s, b.flag, b.after);
  dump("updated", &b, sizeof b);
  struct straddle p = packed;
  p.word += 1;
  p.b = 200;
  p.big ^= 0xff;
  printf("%u %x %d %llx %u\n", p.a, p.word, p.b, (unsigned long long)p.big, p.c);
  dump("straddle", &p, sizeof p);
  union overlay o = {.bytes = {0x45, 0x10, 0x01, 0x54}};
  printf("%u %u %u %u\n", o.f.version, o.f.length, o.f.tos, o.f.total);
  o.f.total = 40;
  printf("%02x %02x\n", o.bytes[2], o.bytes[3]);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(8))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct bits {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits1U0,
// CHECK-NEXT:     after: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct straddle {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits2U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union overlay {
// CHECK-NEXT:     f: __SlateRecord_scalar_storage_order_bitfields_c_23,
// CHECK-NEXT:     bytes: [u8; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(4))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_scalar_storage_order_bitfields_c_23 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits4U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits1U0 {
// CHECK-NEXT:         pub bytes: [u8; 8],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits2U0 {
// CHECK-NEXT:         pub bytes: [u8; 14],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits4U0 {
// CHECK-NEXT:         pub bytes: [u8; 4],
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits1U0 {
// CHECK-NEXT:     const fn __get_x(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits_be(&self.bytes, 0, 3) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_x(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 0, 3, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_y(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits_be(&self.bytes, 3, 13) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_y(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 3, 13, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_wide(&self) -> u64 {
// CHECK-NEXT:         bitint::load_bits_be(&self.bytes, 16, 40) as u64
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_wide(&mut self, value: u64) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 16, 40, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_s(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_be_signed(&self.bytes, 56, 5) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_s(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 56, 5, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_flag(&self) -> bool {
// CHECK-NEXT:         bitint::load_bits_be(&self.bytes, 61, 1) != 0
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_flag(&mut self, value: bool) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 61, 1, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits2U0 {
// CHECK-NEXT:     const fn __get_a(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits_be(&self.bytes, 0, 2) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_a(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 0, 2, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_word(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits_be(&self.bytes, 2, 32) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_word(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 2, 32, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_b(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_be_signed(&self.bytes, 34, 9) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_b(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 34, 9, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_big(&self) -> u64 {
// CHECK-NEXT:         bitint::load_bits_be(&self.bytes, 43, 61) as u64
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_big(&mut self, value: u64) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 43, 61, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_c(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits_be(&self.bytes, 104, 1) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_c(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 104, 1, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits4U0 {
// CHECK-NEXT:     const fn __get_version(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits_be(&self.bytes, 0, 4) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_version(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 0, 4, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_length(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits_be(&self.bytes, 4, 4) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_length(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 4, 4, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_tos(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits_be(&self.bytes, 8, 8) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_tos(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 8, 8, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_total(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits_be(&self.bytes, 16, 16) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_total(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits_be(&mut self.bytes, 16, 16, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut global: bits = {
// CHECK-NEXT:     let mut [[T_0:__t[0-9]+]]: bits = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_x(5u32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_y(0x91au32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_wide(0x0102030405u64);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_s(-3i32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_flag(true);
// CHECK-NEXT:     [[T_0]].after = 0x11223344i32.swap_bytes();
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut packed: straddle = {
// CHECK-NEXT:     let mut [[T_0]]: straddle = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_a(2u32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_word(0x12345678u32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_b(-5i32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_big(0x123456789abcdefu64);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_c(1u32);
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: fn dump(name: *const i8, p: *const (), n: u64) {
// CHECK-NEXT:     let bytes: *const u8 = p as *const u8;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s:".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c" %02x".as_ptr(), *bytes.add(i as usize) as i32)
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"global".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(global) as *const (),
// CHECK-NEXT:         core::mem::size_of::<bits>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"packed".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(packed) as *const (),
// CHECK-NEXT:         core::mem::size_of::<straddle>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut b: bits = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(b) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<bits>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     b.__slate_bits_0.__set_x(7u32);
// CHECK-NEXT:     b.__slate_bits_0.__set_y(0x1555u32);
// CHECK-NEXT:     b.__slate_bits_0.__set_wide(0xaabbccddeeu64);
// CHECK-NEXT:     b.__slate_bits_0.__set_s(9i32);
// CHECK-NEXT:     b.__slate_bits_0.__set_flag(true);
// CHECK-NEXT:     b.after = 1i32.swap_bytes();
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"stored".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(b) as *const (),
// CHECK-NEXT:         core::mem::size_of::<bits>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     b.__slate_bits_0.__set_x(((b.__slate_bits_0.__get_x() as i32) + 1) as u32);
// CHECK-NEXT:     b.__slate_bits_0.__set_y(((b.__slate_bits_0.__get_y() as i32) - 0x1000) as u32);
// CHECK-NEXT:     b.__slate_bits_0.__set_wide(b.__slate_bits_0.__get_wide() >> 4i32);
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = -20;
// CHECK-NEXT:     b.__slate_bits_0.__set_s([[V_0]]);
// CHECK-NEXT:     let s: i32 = (([[V_0]] as i8) << 3 >> 3) as i32;
// CHECK-NEXT:     b.__slate_bits_0.__set_s(b.__slate_bits_0.__get_s() - 1);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %x %llx %d %d %d %d\n".as_ptr(),
// CHECK-NEXT:             b.__slate_bits_0.__get_x() as i32,
// CHECK-NEXT:             b.__slate_bits_0.__get_y() as i32,
// CHECK-NEXT:             b.__slate_bits_0.__get_wide(),
// CHECK-NEXT:             s,
// CHECK-NEXT:             b.__slate_bits_0.__get_s(),
// CHECK-NEXT:             b.__slate_bits_0.__get_flag() as i32,
// CHECK-NEXT:             b.after.swap_bytes(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"updated".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(b) as *const (),
// CHECK-NEXT:         core::mem::size_of::<bits>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut p: straddle = unsafe { packed };
// CHECK-NEXT:     let [[T_0]] = p.__slate_bits_0.__get_word().wrapping_add(1);
// CHECK-NEXT:     p.__slate_bits_0.__set_word([[T_0]]);
// CHECK-NEXT:     p.__slate_bits_0.__set_b(200i32);
// CHECK-NEXT:     p.__slate_bits_0.__set_big(p.__slate_bits_0.__get_big() ^ 0xff);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %x %d %llx %u\n".as_ptr(),
// CHECK-NEXT:             p.__slate_bits_0.__get_a() as i32,
// CHECK-NEXT:             p.__slate_bits_0.__get_word(),
// CHECK-NEXT:             p.__slate_bits_0.__get_b(),
// CHECK-NEXT:             p.__slate_bits_0.__get_big(),
// CHECK-NEXT:             p.__slate_bits_0.__get_c() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     dump(
// CHECK-NEXT:         c"straddle".as_ptr(),
// CHECK-NEXT:         core::ptr::addr_of_mut!(p) as *const (),
// CHECK-NEXT:         core::mem::size_of::<straddle>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut o: overlay = overlay {
// CHECK-NEXT:         bytes: [0x45, 0x10, 0x01, 0x54],
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %u %u %u\n".as_ptr(),
// CHECK-NEXT:             o.f.__slate_bits_0.__get_version() as i32,
// CHECK-NEXT:             o.f.__slate_bits_0.__get_length() as i32,
// CHECK-NEXT:             o.f.__slate_bits_0.__get_tos() as i32,
// CHECK-NEXT:             o.f.__slate_bits_0.__get_total() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe { o.f.__slate_bits_0.__set_total(40u32) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%02x %02x\n".as_ptr(),
// CHECK-NEXT:             o.bytes[2] as i32,
// CHECK-NEXT:             o.bytes[3] as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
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
