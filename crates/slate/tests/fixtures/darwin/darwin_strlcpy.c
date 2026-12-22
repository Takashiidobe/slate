#include <stdio.h>
#include <string.h>

int main(void) {
    char dst[6];
    size_t length = strlcpy(dst, "Darling", sizeof dst);
    printf("%s %zu\n", dst, length);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-apple-darwin aarch64-apple-darwin
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn strlcpy([[ARG_0:arg[0-9]+]]: *mut i8, [[ARG_1:arg[0-9]+]]: *const i8, [[ARG_2:arg[0-9]+]]: u64) -> u64;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut dst: [i8; 6] = [0i8; 6];
// CHECK-NEXT:     let length: u64 = unsafe {
// CHECK-NEXT:         strlcpy(
// CHECK-NEXT:             dst.as_mut_ptr(),
// CHECK-NEXT:             c"Darling".as_ptr(),
// CHECK-NEXT:             core::mem::size_of::<[i8; 6]>() as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s %zu\n".as_ptr(), dst.as_mut_ptr(), length) };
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
