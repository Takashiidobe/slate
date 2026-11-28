#include "api.h"

struct right {
    int value;
    struct left *left;
};

struct hidden {
    long b;
};
struct split {
    int n;
    struct hidden *hidden;
};

int split_value(struct split *split) { return split->n; }

int right_left(struct right *right) { return right->left != 0; }

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}
// CHECK-NEXT: use crate::__slate_types::left;
// CHECK-NEXT: use crate::__slate_types::right;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct hidden {
// CHECK-NEXT:     b: i64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct split {
// CHECK-NEXT:     n: i32,
// CHECK-NEXT:     hidden: *mut hidden,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn split_value(split: *mut split) -> i32 {
// CHECK-NEXT:     unsafe { (*split).n }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn right_left(right: &right) -> i32 {
// CHECK-NEXT:     !(*right).left.is_null() as i32
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
