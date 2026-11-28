#include "api.h"
#include <stdio.h>

int main(void) {
    struct state *state = make();
    printf("%d %d %d\n", get(state), top(state), named(state, "abc"));
    struct left *left = make_left();
    printf("%d %d\n", left_value(left), right_value(left));
    printf("%d\n", split_value(make_split()));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_types;
// CHECK-NEXT: #[path = "get.rs"]
// CHECK-NEXT: mod __slate_unit_get;
// CHECK-NEXT: #[path = "make.rs"]
// CHECK-NEXT: mod __slate_unit_make;
// CHECK-NEXT: #[path = "pair.rs"]
// CHECK-NEXT: mod __slate_unit_pair;
// CHECK-NEXT: #[path = "right.rs"]
// CHECK-NEXT: mod __slate_unit_right;
// CHECK-EMPTY:
// CHECK-NEXT: use crate::__slate_types::left;
// CHECK-NEXT: use crate::__slate_types::state;
// CHECK-NEXT: use crate::__slate_unit_get::get;
// CHECK-NEXT: use crate::__slate_unit_get::left_value;
// CHECK-NEXT: use crate::__slate_unit_get::named;
// CHECK-NEXT: use crate::__slate_unit_make::make;
// CHECK-NEXT: use crate::__slate_unit_make::top;
// CHECK-NEXT: use crate::__slate_unit_pair::make_left;
// CHECK-NEXT: use crate::__slate_unit_pair::right_value;
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn make_split() -> *mut split;
// CHECK-NEXT:     fn split_value([[ARG_0:arg[0-9]+]]: *mut split) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct split {}
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let state: *mut state = make();
// CHECK-NEXT:     println!("{} {} {}", get(state), top(state), named(state, c"abc"));
// CHECK-NEXT:     let left: *mut left = make_left();
// CHECK-NEXT:     println!("{} {}", left_value(left), right_value(left));
// CHECK-NEXT:     println!("{}", unsafe { split_value(make_split()) });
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
