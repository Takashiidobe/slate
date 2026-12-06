#include <stdio.h>
#include <string.h>
struct str { char *z; int n, alloc; unsigned char err; };
struct check { void *bt; unsigned pages; struct str msg; int counts[3]; struct str extra[2]; double ratio; };
union word { unsigned u; float f; };
struct flags { unsigned ready : 1; unsigned count : 7; int id; };
static int use(struct check *c) { return c->pages + c->msg.n + c->counts[1] + c->extra[1].alloc + (c->bt == 0) + (int)c->ratio; }
int main(void) {
  struct check c;
  struct str list[4];
  c.pages = 3;
  c.bt = 0;
  memset(&c.msg, 0, sizeof c.msg);
  c.counts[0] = c.counts[1] = c.counts[2] = 1;
  c.extra[0] = c.extra[1] = c.msg;
  c.ratio = 2.0;
  list[0] = c.msg;
  union word w;
  struct flags f;
  w.u = 7;
  f.ready = 1;
  f.count = 5;
  f.id = 2;
  printf("%d %d %u %d\n", use(&c), list[0].n, w.u, f.ready + f.count + f.id);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct str {
// CHECK-NEXT:     z: *mut i8,
// CHECK-NEXT:     n: i32,
// CHECK-NEXT:     alloc: i32,
// CHECK-NEXT:     err: u8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl str {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         z: core::ptr::null_mut(),
// CHECK-NEXT:         n: 0i32,
// CHECK-NEXT:         alloc: 0i32,
// CHECK-NEXT:         err: 0u8,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct check {
// CHECK-NEXT:     bt: *mut (),
// CHECK-NEXT:     pages: u32,
// CHECK-NEXT:     msg: str,
// CHECK-NEXT:     counts: [i32; 3],
// CHECK-NEXT:     extra: [str; 2],
// CHECK-NEXT:     ratio: f64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl check {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         bt: core::ptr::null_mut(),
// CHECK-NEXT:         pages: 0u32,
// CHECK-NEXT:         msg: str::ZERO,
// CHECK-NEXT:         counts: [0i32; 3],
// CHECK-NEXT:         extra: [str::ZERO; 2],
// CHECK-NEXT:         ratio: 0 as f64,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union word {
// CHECK-NEXT:     u: u32,
// CHECK-NEXT:     f: f32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl word {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         u: 0u32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct flags {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits4U0,
// CHECK-NEXT:     id: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits4U0 {
// CHECK-NEXT:         #[bits(1)]
// CHECK-NEXT:         pub ready: u32,
// CHECK-NEXT:         #[bits(7)]
// CHECK-NEXT:         pub count: u32,
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn r#use(c: &check) -> i32 {
// CHECK-NEXT:     (*c).pages
// CHECK-NEXT:         .wrapping_add((*c).msg.n as u32)
// CHECK-NEXT:         .wrapping_add(unsafe { *((*c).counts.as_ptr() as *mut i32).add(1) as u32 })
// CHECK-NEXT:         .wrapping_add(
// CHECK-NEXT:             unsafe { (*((*c).extra.as_ptr() as *mut str).add(1)).alloc as u32 },
// CHECK-NEXT:         )
// CHECK-NEXT:         .wrapping_add(((*c).bt.is_null() as i32) as u32)
// CHECK-NEXT:         .wrapping_add(((*c).ratio as i32) as u32) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut c: check = check::ZERO;
// CHECK-NEXT:     let mut list: __SlateAlign16<[str; 4]> = __SlateAlign16([str::ZERO; 4]);
// CHECK-NEXT:     c.pages = 3;
// CHECK-NEXT:     c.bt = core::ptr::null_mut::<()>();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(c.msg) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<str>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     c.counts[2] = 1;
// CHECK-NEXT:     c.counts[1] = 1;
// CHECK-NEXT:     c.counts[0] = 1;
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: str = c.msg;
// CHECK-NEXT:     c.extra[1] = [[V_0]];
// CHECK-NEXT:     c.extra[0] = [[V_0]];
// CHECK-NEXT:     c.ratio = 2.0f64;
// CHECK-NEXT:     list.0[0] = c.msg;
// CHECK-NEXT:     let mut w: word = word::ZERO;
// CHECK-NEXT:     let mut f: flags = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     w.u = 7;
// CHECK-NEXT:     f.__slate_bits_0.__set_ready(1u32);
// CHECK-NEXT:     f.__slate_bits_0.__set_count(5u32);
// CHECK-NEXT:     f.id = 2;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %u %d\n".as_ptr(),
// CHECK-NEXT:             r#use(&c),
// CHECK-NEXT:             list.0[0].n,
// CHECK-NEXT:             w.u,
// CHECK-NEXT:             (f.__slate_bits_0.__get_ready() as i32)
// CHECK-NEXT:                 + (f.__slate_bits_0.__get_count() as i32) + f.id,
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
