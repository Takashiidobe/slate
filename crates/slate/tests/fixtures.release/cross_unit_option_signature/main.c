#include <stdio.h>
#include "api.h"

int main(void) {
    int out = 0;
    int values[3] = {1, 2, 3};
    struct T item = {5};
    struct T *ref = &item;
    printf("%d\n", put_length(&out, "abc"));
    printf("%d\n", put_length(0, "abcd"));
    printf("%d\n", out);
    printf("%d\n", put_sum(&out, values, 3));
    printf("%d\n", put_sum(0, values, 3));
    printf("%d\n", out);
    printf("%d\n", tagged(&ref, "tag"));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_types;
// CHECK-NEXT: #[path = "api.rs"]
// CHECK-NEXT: mod __slate_unit_api;
// CHECK-EMPTY:
// CHECK-NEXT: use crate::__slate_types::T;
// CHECK-NEXT: use crate::__slate_unit_api::put_length;
// CHECK-NEXT: use crate::__slate_unit_api::put_sum;
// CHECK-NEXT: use crate::__slate_unit_api::tagged;
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     let values: [i32; 3] = [1, 2, 3];
// CHECK-NEXT:     let mut item: T = T { value: 5 };
// CHECK-NEXT:     let r#ref: *mut T = core::ptr::addr_of_mut!(item);
// CHECK-NEXT:     let __slate_printf_arg0 = put_length(Some(&mut out), c"abc");
// CHECK-NEXT:     println!("{}", __slate_printf_arg0);
// CHECK-NEXT:     println!("{}", put_length(None, c"abcd"));
// CHECK-NEXT:     println!("{}", out);
// CHECK-NEXT:     let __slate_printf_arg0 = put_sum(Some(&mut out), values.as_slice());
// CHECK-NEXT:     println!("{}", __slate_printf_arg0);
// CHECK-NEXT:     println!("{}", put_sum(None, values.as_slice()));
// CHECK-NEXT:     println!("{}", out);
// CHECK-NEXT:     println!("{}", tagged(&r#ref, c"tag"));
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
