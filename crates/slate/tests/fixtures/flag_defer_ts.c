/* { dg-options "-fdefer-ts" } */
#include <stdio.h>
#include <stddefer.h>

static int unwind(int limit) {
  int total = 0;
  for (int i = 0; i < limit; i++) {
    defer total += i;
    if (i == 2)
      continue;
    defer printf("leave %d\n", i);
  }
  return total;
}

int main(void) {
  {
    defer puts("outer");
    puts("inner");
  }
  printf("%d %d\n", unwind(4), __STDC_DEFER_TS25755__ > 0);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-fdefer-ts" }
// CHECK-NEXT: fn unwind(limit: i32) -> i32 {
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for i in 0..limit {
// CHECK-NEXT:         let __slate_defer___t0 = ::slate_support::Guard(
// CHECK-NEXT:             &mut || {
// CHECK-NEXT:                 total += i;
// CHECK-NEXT:             },
// CHECK-NEXT:         );
// CHECK-NEXT:         if i == 2 {
// CHECK-NEXT:             continue;
// CHECK-NEXT:         }
// CHECK-NEXT:         let __slate_defer___t1 = ::slate_support::Guard(
// CHECK-NEXT:             &mut || {
// CHECK-NEXT:                 println!("leave {}", i);
// CHECK-NEXT:             },
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let __slate_defer___t0 = ::slate_support::Guard(
// CHECK-NEXT:             &mut || {
// CHECK-NEXT:                 let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:                 unsafe { slate_support::puts(c"outer".as_ptr()) };
// CHECK-NEXT:                 slate_support::__slate_flush_stdout();
// CHECK-NEXT:             },
// CHECK-NEXT:         );
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::puts(c"inner".as_ptr()) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("{} {}", unwind(4i32), true as i32);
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
