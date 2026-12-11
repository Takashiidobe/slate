// { dg-options "-funsigned-char" }
#include <stdio.h>
#include <string.h>
int main(void) {
  char stack[80] = "Test!";
  char other[32];
  strcpy(other, "ab");
  strcat(other, "cd");
  unsigned long n = strlen(stack);
  printf("%lu %s %d %d %lu %lu\n", n, other, strcmp(stack, other) < 0, stack[0] == 'T', strspn(stack, "Tes"), strcspn(other, "c"));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-funsigned-char" }
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::printf;
// CHECK-NEXT: use slate_support::strcpy;
// CHECK-NEXT: use slate_support::strcat;
// CHECK-NEXT: use slate_support::strcmp;
// CHECK-NEXT: use slate_support::strcspn;
// CHECK-NEXT: use slate_support::strspn;
// CHECK-NEXT: use slate_support::strlen;
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut stack: __SlateAlign16<[u8; 80]> = __SlateAlign16(
// CHECK-NEXT:         *b"Test!\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0",
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut other: __SlateAlign16<[u8; 32]> = __SlateAlign16([0u8; 32]);
// CHECK-NEXT:     slate_support::__slate_strcpy(&mut other.0, "ab");
// CHECK-NEXT:     slate_support::__slate_strcat(&mut other.0, "cd");
// CHECK-NEXT:     let n: u64 = slate_support::__slate_c_str(&stack.0).count_bytes() as u64;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         printf(
// CHECK-NEXT:             (c"%lu %s %d %d %lu %lu\n".as_ptr() as *const u8)
// CHECK-NEXT:                 as *const core::ffi::c_char,
// CHECK-NEXT:             n,
// CHECK-NEXT:             other.0.as_mut_ptr(),
// CHECK-NEXT:             (slate_support::__slate_c_str(&stack.0)
// CHECK-NEXT:                 < slate_support::__slate_c_str(&other.0)) as i32,
// CHECK-NEXT:             ((stack.0[0] as i32) == (b'T' as i32)) as i32,
// CHECK-NEXT:             slate_support::__slate_strspn(
// CHECK-NEXT:                 slate_support::__slate_c_str(&stack.0).to_bytes(),
// CHECK-NEXT:                 "Tes",
// CHECK-NEXT:             ) as u64,
// CHECK-NEXT:             slate_support::__slate_strcspn(
// CHECK-NEXT:                 slate_support::__slate_c_str(&other.0).to_bytes(),
// CHECK-NEXT:                 "c",
// CHECK-NEXT:             ) as u64,
// CHECK-NEXT:         ) as i32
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
