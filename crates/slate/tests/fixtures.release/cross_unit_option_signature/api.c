#include <string.h>
#include "api.h"

static _Alignas(64) int table[4] = {10, 20, 30, 40};

int put_length(int *out, const char *name) {
    if (out)
        *out = (int)strlen(name);
    return (int)strlen(name) + 1;
}

int put_sum(int *out, const int *values, int count) {
    int sum = 0;
    for (int i = 0; i < count; ++i)
        sum += values[i];
    if (out)
        *out = sum;
    return sum;
}

int tagged(struct T **item, const char *name) {
    table[0] += 1;
    return (*item)->value + table[0] + (int)strlen(name);
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}
// CHECK-NEXT: use crate::__slate_types::T;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(64))]
// CHECK-NEXT: struct __SlateAlign64<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign64<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut table: __SlateAlign64<[i32; 4]> = __SlateAlign64(
// CHECK-NEXT:     [10i32, 20i32, 30i32, 40i32],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::strlen;
// CHECK-EMPTY:
// CHECK-NEXT: pub fn put_length(out: Option<&mut i32>, name: &core::ffi::CStr) -> i32 {
// CHECK-NEXT:     let mut out = out;
// CHECK-NEXT:     if let Some(out) = out.as_deref_mut() {
// CHECK-NEXT:         *out = (name.count_bytes() as u64) as i32;
// CHECK-NEXT:     }
// CHECK-NEXT:     ((name.count_bytes() as u64) as i32) + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn put_sum(out: Option<&mut i32>, values: &[i32]) -> i32 {
// CHECK-NEXT:     let count: i32 = values.len() as i32;
// CHECK-NEXT:     let mut out = out;
// CHECK-NEXT:     let mut sum: i32 = 0;
// CHECK-NEXT:     for i in 0..count {
// CHECK-NEXT:         sum += values[i as usize];
// CHECK-NEXT:     }
// CHECK-NEXT:     if let Some(out) = out.as_deref_mut() {
// CHECK-NEXT:         *out = sum;
// CHECK-NEXT:     }
// CHECK-NEXT:     sum
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn tagged(item: &*mut T, name: &core::ffi::CStr) -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: *mut i32 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!(table.0) as *mut i32).add(0)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_0]] += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     (unsafe { (*(*item)).value + table.0[0] }) + ((name.count_bytes() as u64) as i32)
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
