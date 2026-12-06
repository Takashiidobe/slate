#include <stdio.h>

typedef unsigned char my_char_t;

struct buffer {
  my_char_t *start;
  my_char_t *end;
};

int main(void) {
  my_char_t     data[4] = {65, 66, 67, 0};
  struct buffer b;
  b.start = data;
  b.end   = data + 3;
  printf("%c%c%c\n", b.start[0], b.start[1], b.start[2]);
  printf("%d\n", (int)(b.end - b.start));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct buffer {
// CHECK-NEXT:     start: *mut u8,
// CHECK-NEXT:     end: *mut u8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl buffer {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         start: core::ptr::null_mut::<u8>(),
// CHECK-NEXT:         end: core::ptr::null_mut::<u8>(),
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut data: [u8; 4] = [65, 66, 67, 0];
// CHECK-NEXT:     let mut b: buffer = buffer::ZERO;
// CHECK-NEXT:     b.start = data.as_mut_ptr();
// CHECK-NEXT:     b.end = unsafe { data.as_mut_ptr().add(3) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%c%c%c\n".as_ptr(),
// CHECK-NEXT:             *b.start.add(0) as i32,
// CHECK-NEXT:             *b.start.add(1) as i32,
// CHECK-NEXT:             *b.start.add(2) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("{}", unsafe { (b.end.offset_from(b.start as *mut u8) as i64) as i32 });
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
