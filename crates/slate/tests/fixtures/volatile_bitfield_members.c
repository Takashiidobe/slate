#include <stdio.h>

struct flags {
  volatile int g : 3;
  const volatile int h : 4;
  volatile unsigned u : 9;
  int x;
};

struct __attribute__((packed)) wide {
  char tag;
  volatile unsigned long long big : 40;
  volatile long long neg : 20;
};

static struct flags global = {.g = -1, .h = 5, .u = 300, .x = 7};

static void bump(volatile struct flags *f) {
  f->g += 1;
  f->u = f->u * 2 + 1;
}

static int read_h(const volatile struct flags *f) { return f->h; }

int main(void) {
  struct flags w = {.g = 3, .h = -2, .u = 17, .x = 9};
  w.g = 2;
  w.g++;
  bump(&w);
  bump(&global);
  struct wide p = {.tag = 'a', .big = 0x12345678ULL, .neg = -1000};
  p.big += 0x100000000ULL;
  p.neg -= 5;
  printf("%d %d %u %d\n", w.g, read_h(&w), w.u, w.x);
  printf("%d %d %u %d\n", global.g, read_h(&global), global.u, global.x);
  printf("%c %llx %lld %zu\n", p.tag, (unsigned long long)p.big, (long long)p.neg, sizeof p);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct flags {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits0U0,
// CHECK-NEXT:     x: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct wide {
// CHECK-NEXT:     tag: i8,
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits1U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[bitfields::bitfield(u16, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits0U0 {
// CHECK-NEXT:         #[bits(3)]
// CHECK-NEXT:         pub g: i32,
// CHECK-NEXT:         #[bits(4)]
// CHECK-NEXT:         pub h: i32,
// CHECK-NEXT:         #[bits(9)]
// CHECK-NEXT:         pub u: u32,
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits1U0 {
// CHECK-NEXT:         pub bytes: [u8; 8],
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn fflush(_0: *mut slate_support::FILE) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits1U0 {
// CHECK-NEXT:     const fn __get_big(&self) -> u64 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 0, 40) as u64
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_big(&mut self, value: u64) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 40, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_neg(&self) -> i64 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 40, 20) as i64
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_neg(&mut self, value: i64) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 40, 20, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut global: flags = {
// CHECK-NEXT:     let mut [[T_0:__t[0-9]+]]: flags = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_g(-1i32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_h(5i32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_u(300u32);
// CHECK-NEXT:     [[T_0]].x = 7i32;
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: fn bump(f: *mut flags) {
// CHECK-NEXT:     let [[T_0]] = (unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!((*f).__slate_bits_0)).__get_g()
// CHECK-NEXT:     }) + 1;
// CHECK-NEXT:     let mut [[T_1:__t[0-9]+]] = unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of_mut!((*f).__slate_bits_0))
// CHECK-NEXT:     };
// CHECK-NEXT:     [[T_1]].__set_g([[T_0]]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(core::ptr::addr_of_mut!((*f).__slate_bits_0), [[T_1]])
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[T_2:__t[0-9]+]] = ((unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!((*f).__slate_bits_0)).__get_u()
// CHECK-NEXT:             as i32
// CHECK-NEXT:     }) * 2 + 1) as u32;
// CHECK-NEXT:     let mut [[T_3:__t[0-9]+]] = unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of_mut!((*f).__slate_bits_0))
// CHECK-NEXT:     };
// CHECK-NEXT:     [[T_3]].__set_u([[T_2]]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(core::ptr::addr_of_mut!((*f).__slate_bits_0), [[T_3]])
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn read_h(f: *const flags) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!((*f).__slate_bits_0)).__get_h()
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut w: flags = {
// CHECK-NEXT:         let mut [[T_0]]: flags = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].__slate_bits_0.__set_g(3i32);
// CHECK-NEXT:         [[T_0]].__slate_bits_0.__set_h(-2i32);
// CHECK-NEXT:         [[T_0]].__slate_bits_0.__set_u(17u32);
// CHECK-NEXT:         [[T_0]].x = 9i32;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[T_1]] = 2i32;
// CHECK-NEXT:     let mut [[T_2]] = unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of_mut!(w.__slate_bits_0))
// CHECK-NEXT:     };
// CHECK-NEXT:     [[T_2]].__set_g([[T_1]]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(core::ptr::addr_of_mut!(w.__slate_bits_0), [[T_2]])
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[T_3]] = (unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(w.__slate_bits_0)).__get_g()
// CHECK-NEXT:     }) + 1;
// CHECK-NEXT:     let mut [[T_4:__t[0-9]+]] = unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of_mut!(w.__slate_bits_0))
// CHECK-NEXT:     };
// CHECK-NEXT:     [[T_4]].__set_g([[T_3]]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(core::ptr::addr_of_mut!(w.__slate_bits_0), [[T_4]])
// CHECK-NEXT:     };
// CHECK-NEXT:     bump(core::ptr::addr_of_mut!(w) as *mut flags);
// CHECK-NEXT:     bump(core::ptr::addr_of_mut!(global) as *mut flags);
// CHECK-NEXT:     let mut p: wide = {
// CHECK-NEXT:         let mut [[T_5:__t[0-9]+]]: wide = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_5]].tag = 97i8;
// CHECK-NEXT:         [[T_5]].__slate_bits_0.__set_big(305419896u64);
// CHECK-NEXT:         [[T_5]].__slate_bits_0.__set_neg(-1000i64);
// CHECK-NEXT:         [[T_5]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[T_6:__t[0-9]+]] = unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(p.__slate_bits_0))
// CHECK-NEXT:             .__get_big()
// CHECK-NEXT:             .wrapping_add(4294967296)
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[T_7:__t[0-9]+]] = unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of_mut!(p.__slate_bits_0))
// CHECK-NEXT:     };
// CHECK-NEXT:     [[T_7]].__set_big([[T_6]]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(core::ptr::addr_of_mut!(p.__slate_bits_0), [[T_7]])
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[T_8:__t[0-9]+]] = ((unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(p.__slate_bits_0)).__get_neg()
// CHECK-NEXT:             as i32
// CHECK-NEXT:     }) - 5) as i64;
// CHECK-NEXT:     let mut [[T_9:__t[0-9]+]] = unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of_mut!(p.__slate_bits_0))
// CHECK-NEXT:     };
// CHECK-NEXT:     [[T_9]].__set_neg([[T_8]]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(core::ptr::addr_of_mut!(p.__slate_bits_0), [[T_9]])
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %u %d\n".as_ptr(),
// CHECK-NEXT:             core::ptr::read_volatile(core::ptr::addr_of!(w.__slate_bits_0)).__get_g(),
// CHECK-NEXT:             read_h(core::ptr::addr_of_mut!(w) as *const flags),
// CHECK-NEXT:             core::ptr::read_volatile(core::ptr::addr_of!(w.__slate_bits_0)).__get_u()
// CHECK-NEXT:                 as i32,
// CHECK-NEXT:             w.x,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %u %d\n".as_ptr(),
// CHECK-NEXT:             core::ptr::read_volatile(
// CHECK-NEXT:                     core::ptr::addr_of!(*core::ptr::addr_of!(global.__slate_bits_0)),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .__get_g(),
// CHECK-NEXT:             read_h(core::ptr::addr_of_mut!(global) as *const flags),
// CHECK-NEXT:             core::ptr::read_volatile(
// CHECK-NEXT:                     core::ptr::addr_of!(*core::ptr::addr_of!(global.__slate_bits_0)),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .__get_u() as i32,
// CHECK-NEXT:             global.x,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%c %llx %lld %zu\n".as_ptr(),
// CHECK-NEXT:             p.tag as i32,
// CHECK-NEXT:             core::ptr::read_volatile(core::ptr::addr_of!(p.__slate_bits_0)).__get_big(),
// CHECK-NEXT:             (core::ptr::read_volatile(core::ptr::addr_of!(p.__slate_bits_0)).__get_neg()
// CHECK-NEXT:                 as i32) as i64,
// CHECK-NEXT:             core::mem::size_of::<wide>() as u64,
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
