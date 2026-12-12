#include <stdio.h>

static int n = 4;

static int fill(int *values, int *out) {
    int i, count;
    for (int once = 1; once; ({ goto done; }))
        if (0) {
        done:
            break;
        } else {
            count = n;
            for (i = 0; i < count; i++)
                values[i] = i * 3;
        }
    __asm__ goto("cbz %w0, %l[empty]" : : "r"(count) : : empty);
    *out = count;
    return 0;
empty:
    return -1;
}

int main(void) {
    int values[8] = {0};
    int out = 0;
    int result = fill(values, &out);
    printf("%d %d %d %d\n", result, out, values[1], values[3]);
    n = 0;
    printf("%d\n", fill(values, &out));
    return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static mut n: i32 = 4;
// CHECK-EMPTY:
// CHECK-NEXT: fn fill(values: &mut [i32], out: &mut i32) -> i32 {
// CHECK-NEXT:     let mut count: i32 = 0;
// CHECK-NEXT:     let once: bool = true;
// CHECK-NEXT:     if once {
// CHECK-NEXT:         if true {
// CHECK-NEXT:             count = unsafe { n };
// CHECK-NEXT:             let mut i: i32 = 0;
// CHECK-NEXT:             loop {
// CHECK-NEXT:                 if i < count {
// CHECK-NEXT:                     values[i as usize] = i * 3;
// CHECK-NEXT:                     i += 1;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     break;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut __slate_asm_target: bool = false;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "cbz {0:w}, {1}",
// CHECK-NEXT:             in(reg) count,
// CHECK-NEXT:             label {
// CHECK-NEXT:                 __slate_asm_target = true;
// CHECK-NEXT:             },
// CHECK-NEXT:             options(nostack, preserves_flags),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if __slate_asm_target {
// CHECK-NEXT:         return -1;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         *out = count;
// CHECK-NEXT:         return 0;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut values: [i32; 8] = [0i32; 8];
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     let result: i32 = fill(values.as_mut_slice(), &mut out);
// CHECK-NEXT:     println!("{} {} {} {}", result, out, values[1], values[3]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         n = 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     let __slate_printf_arg0 = fill(values.as_mut_slice(), &mut out);
// CHECK-NEXT:     println!("{}", __slate_printf_arg0);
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
