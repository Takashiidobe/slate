#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

struct inner {
  int a, b;
};

struct mixed {
  bool a;
  short b;
  unsigned int c __attribute__((aligned(16)));
  size_t d;
  char e;
  unsigned long long f;
  union {
    struct inner shuffled;
    uintptr_t g;
  };
  union {
    void *ptr;
    char h;
  };
};

struct pair {
  short b;
  unsigned c __attribute__((aligned(16)));
};

static struct pair global_pair = {.b = 4, .c = 6};

int main(void) {
  struct mixed m = {.a = 1, .b = 3, .c = 5, .d = 7, .e = 11, .f = 13, .g = 17, .h = 19};
  struct pair p = {.b = 3, .c = 5};
  printf("%d %d %u %zu %d %llu %lu %d %zu\n", m.a, m.b, m.c, m.d, m.e, m.f, (unsigned long)m.g, m.h, sizeof m);
  printf("%d %u %zu %zu\n", p.b, p.c, offsetof(struct pair, c), sizeof p);
  printf("%d %u\n", global_pair.b, global_pair.c);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct inner {
// CHECK-NEXT:     a: i32,
// CHECK-NEXT:     b: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct mixed {
// CHECK-NEXT:     a: bool,
// CHECK-NEXT:     b: i16,
// CHECK-NEXT:     __slate_pad_2: [u8; 12],
// CHECK-NEXT:     c: u32,
// CHECK-NEXT:     d: u64,
// CHECK-NEXT:     e: i8,
// CHECK-NEXT:     f: u64,
// CHECK-NEXT:     [[SLATE_ANON_0:__slate_anon_[0-9]+]]: __SlateRecord_struct_literal_overaligned_member_padding_c_17,
// CHECK-NEXT:     [[SLATE_ANON_1:__slate_anon_[0-9]+]]: __SlateRecord_struct_literal_overaligned_member_padding_c_21,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_struct_literal_overaligned_member_padding_c_17 {
// CHECK-NEXT:     shuffled: inner,
// CHECK-NEXT:     g: u64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_struct_literal_overaligned_member_padding_c_21 {
// CHECK-NEXT:     ptr: *mut (),
// CHECK-NEXT:     h: i8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct pair {
// CHECK-NEXT:     b: i16,
// CHECK-NEXT:     __slate_pad_1: [u8; 14],
// CHECK-NEXT:     c: u32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut global_pair: pair = pair {
// CHECK-NEXT:     b: 4i16,
// CHECK-NEXT:     c: 6u32,
// CHECK-NEXT:     __slate_pad_1: [0u8; 14],
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let m: mixed = mixed {
// CHECK-NEXT:         a: true,
// CHECK-NEXT:         b: 3,
// CHECK-NEXT:         c: 5,
// CHECK-NEXT:         d: 7,
// CHECK-NEXT:         e: 11,
// CHECK-NEXT:         f: 13,
// CHECK-NEXT:         [[SLATE_ANON_0]]: __SlateRecord_struct_literal_overaligned_member_padding_c_17 {
// CHECK-NEXT:             g: 17,
// CHECK-NEXT:         },
// CHECK-NEXT:         [[SLATE_ANON_1]]: {
// CHECK-NEXT:             let mut [[T_0:__t[0-9]+]]: __SlateRecord_struct_literal_overaligned_member_padding_c_21 = unsafe {
// CHECK-NEXT:                 core::mem::zeroed()
// CHECK-NEXT:             };
// CHECK-NEXT:             [[T_0]].h = 19i8;
// CHECK-NEXT:             [[T_0]]
// CHECK-NEXT:         },
// CHECK-NEXT:         __slate_pad_2: [0u8; 12],
// CHECK-NEXT:     };
// CHECK-NEXT:     let p: pair = pair {
// CHECK-NEXT:         b: 3,
// CHECK-NEXT:         c: 5,
// CHECK-NEXT:         __slate_pad_1: [0u8; 14],
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %u %zu %d %llu %lu %d %zu\n".as_ptr(),
// CHECK-NEXT:             m.a as i32,
// CHECK-NEXT:             m.b as i32,
// CHECK-NEXT:             m.c,
// CHECK-NEXT:             m.d,
// CHECK-NEXT:             m.e as i32,
// CHECK-NEXT:             m.f,
// CHECK-NEXT:             m.[[SLATE_ANON_0]].g as u64,
// CHECK-NEXT:             m.[[SLATE_ANON_1]].h as i32,
// CHECK-NEXT:             core::mem::size_of::<mixed>() as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %u %zu %zu\n".as_ptr(),
// CHECK-NEXT:             p.b as i32,
// CHECK-NEXT:             p.c,
// CHECK-NEXT:             core::mem::offset_of!(pair, c) as u64,
// CHECK-NEXT:             core::mem::size_of::<pair>() as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%d %u\n".as_ptr(), global_pair.b as i32, global_pair.c)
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
