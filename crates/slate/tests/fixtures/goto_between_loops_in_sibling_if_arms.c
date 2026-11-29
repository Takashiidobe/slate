#include <stdio.h>
static int parse(const char *p) {
    int n = 0;
    if (p[0] == '&') {
        for (;;) {
            if (*p == ']')
                break;
            else if (*p == '&')
                p += 2;
            else
                goto invalid;
            n += 1;
        }
    } else if (p[0] == '-') {
        for (;;) {
            if (*p == ']') {
                break;
            } else if (*p == '-') {
                p += 2;
            } else {
            invalid:
                return -1;
            }
            n += 10;
        }
    }
    return n;
}
int main(void) {
    printf("%d %d %d %d\n", parse("&&&&]"), parse("&&x]"), parse("----]"), parse("--x]"));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn parse(mut p: *const i8) -> i32 {
// CHECK-NEXT:     let mut n: i32 = 0;
// CHECK-NEXT:     '[[JOIN_0:__join_[0-9]+]]: {
// CHECK-NEXT:         if (unsafe { *p.add(0) as i32 }) == (b'&' as i32) {
// CHECK-NEXT:             loop {
// CHECK-NEXT:                 if (unsafe { *p as i32 }) == (b']' as i32) {
// CHECK-NEXT:                     break '[[JOIN_0]];
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if (unsafe { *p as i32 }) == (b'&' as i32) {
// CHECK-NEXT:                         p = unsafe { p.add(2) };
// CHECK-NEXT:                         n += 1;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         break;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:         } else {
// CHECK-NEXT:             if (unsafe { *p.add(0) as i32 }) == (b'-' as i32) {
// CHECK-NEXT:                 loop {
// CHECK-NEXT:                     if (unsafe { *p as i32 }) == (b']' as i32) {
// CHECK-NEXT:                         break '[[JOIN_0]];
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         if (unsafe { *p as i32 }) == (b'-' as i32) {
// CHECK-NEXT:                             p = unsafe { p.add(2) };
// CHECK-NEXT:                             n += 10;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             break;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             } else {
// CHECK-NEXT:                 break '[[JOIN_0]];
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:         return -1;
// CHECK-NEXT:     }
// CHECK-NEXT:     n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         parse(c"&&&&]".as_ptr()),
// CHECK-NEXT:         parse(c"&&x]".as_ptr()),
// CHECK-NEXT:         parse(c"----]".as_ptr()),
// CHECK-NEXT:         parse(c"--x]".as_ptr())
// CHECK-NEXT:     );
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
