#include <stdio.h>

struct cursor {
  unsigned char *p;
  unsigned char  buf[8];
};

static void fill(struct cursor *c, unsigned char n) {
  c->p = c->buf;
  while (c->p < &c->buf[sizeof(c->buf)]) {
    *c->p = n;
    n++;
    c->p++;
  }
}

int main(void) {
  struct cursor c;
  fill(&c, 1);

  int total = 0;
  for (int i = 0; i < 8; i++) {
    total += c.buf[i];
  }
  printf("%d\n", total);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct cursor {
// CHECK-NEXT:     p: *mut u8,
// CHECK-NEXT:     buf: [u8; 8],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl cursor {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         p: core::ptr::null_mut::<u8>(),
// CHECK-NEXT:         buf: [0u8; 8],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn fill(c: *mut cursor, mut n: u8) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*c).p = (*c).buf.as_mut_ptr();
// CHECK-NEXT:     }
// CHECK-NEXT:     while unsafe {
// CHECK-NEXT:         (*c).p
// CHECK-NEXT:             < (*c).buf
// CHECK-NEXT:                 .as_mut_ptr()
// CHECK-NEXT:                 .add((core::mem::size_of::<[u8; 8]>() as u64) as usize)
// CHECK-NEXT:     } {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *(*c).p = n;
// CHECK-NEXT:         }
// CHECK-NEXT:         n = ((n as i32) + 1) as u8;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             (*c).p = (*c).p.add(1);
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut c: cursor = cursor::ZERO;
// CHECK-NEXT:     fill(core::ptr::addr_of_mut!(c), 1u8);
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         total += c.buf[i as usize] as i32;
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("{}", total);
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
