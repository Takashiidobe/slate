#include "api.h"

int item_get(const struct item *p) { return p->n + p->k; }

int item_set(struct item *p, int v) {
    p->n = v;
    return p->k;
}

int item_maybe(struct item *p) {
    if (!p)
        return -1;
    p->k++;
    return p->k;
}

int item_sum(const int *values, int count) {
    int sum = 0;
    for (int i = 0; i < count; ++i)
        sum += values[i];
    return sum;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}
// CHECK-NEXT: use crate::__slate_types::item;
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: pub extern "C-unwind" fn item_get(p: *const item) -> i32 {
// CHECK-NEXT:     unsafe { (*p).n + (*p).k }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: pub extern "C-unwind" fn item_set(p: *mut item, v: i32) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*p).n = v;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { (*p).k }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: pub extern "C-unwind" fn item_maybe(p: *mut item) -> i32 {
// CHECK-NEXT:     if p.is_null() {
// CHECK-NEXT:         return -1;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*p).k += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { (*p).k }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: pub extern "C-unwind" fn item_sum(values: *const i32, count: i32) -> i32 {
// CHECK-NEXT:     let mut sum: i32 = 0;
// CHECK-NEXT:     for i in 0..count {
// CHECK-NEXT:         sum += unsafe { *values.offset(i as isize) };
// CHECK-NEXT:     }
// CHECK-NEXT:     sum
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
