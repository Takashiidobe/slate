#include <string.h>
#include "api.h"

int meter_name(struct meter **meter, const char *name) {
    return (int)(*meter)->count + (int)strlen(name);
}

int meter_sum(struct meter **meter, const int *values, int count) {
    int sum = (int)(*meter)->count;
    for (int i = 0; i < count; ++i)
        sum += values[i];
    return sum;
}

int meter_span(struct meter **meter, const int *values) {
    return (int)(*meter)->count + values[1] - values[0];
}

int meter_forward(struct meter **meter, const int *values) {
    return (int)(*meter)->count + plain_span(values);
}

void meter_bump(struct meter *meter, int *total) {
    meter->count += 1;
    *total += (int)meter->count;
}

static int local_item(void) {
    struct item {
        char tag;
    } item = {7};
    return item.tag;
}

int item_name(struct item **item, const char *name) {
    return (*item)->value + local_item() + (int)strlen(name);
}

int labeled_name(const char *name) { return (int)strlen(name); }

int args_name(va_list args, const char *name) {
    return va_arg(args, int) + (int)strlen(name);
}

int lanes_name(lanes *value, const char *name) {
    return (*value)[1] + (int)strlen(name);
}

int plain_name(const char *name) { return (int)strlen(name); }

int plain_sum(const int *values, int count) {
    int sum = 0;
    for (int i = 0; i < count; ++i)
        sum += values[i];
    return sum;
}

int plain_span(const int *values) { return values[1] - values[0]; }

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct meter {
// CHECK-NEXT:     count: i64,
// CHECK-NEXT:     scale: core::simd::Simd<i32, 4>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct item__10 {
// CHECK-NEXT:     value: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct item__29 {
// CHECK-NEXT:     tag: i8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::strlen;
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn meter_name(meter: &*mut meter, name: *const i8) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((*(*meter)).count as i32)
// CHECK-NEXT:             + ((strlen(name as *const core::ffi::c_char) as u64) as i32)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn meter_sum(
// CHECK-NEXT:     meter: &*mut meter,
// CHECK-NEXT:     values: *const i32,
// CHECK-NEXT:     count: i32,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     let mut sum: i32 = unsafe { (*(*meter)).count as i32 };
// CHECK-NEXT:     for i in 0..count {
// CHECK-NEXT:         sum += unsafe { *values.offset(i as isize) };
// CHECK-NEXT:     }
// CHECK-NEXT:     sum
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn meter_span(meter: &*mut meter, values: *const i32) -> i32 {
// CHECK-NEXT:     unsafe { ((*(*meter)).count as i32) + *values.add(1) - *values.add(0) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn meter_forward(meter: &*mut meter, values: *const i32) -> i32 {
// CHECK-NEXT:     (unsafe { (*(*meter)).count as i32 }) + plain_span(values)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn meter_bump(meter: &mut meter, total: &mut i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*meter).count += 1;
// CHECK-NEXT:         *total += (*meter).count as i32;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn local_item() -> i32 {
// CHECK-NEXT:     let item: item__29 = item__29 { tag: 7 };
// CHECK-NEXT:     item.tag as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn item_name(item: &*mut item__10, name: *const i8) -> i32 {
// CHECK-NEXT:     (unsafe { (*(*item)).value }) + local_item()
// CHECK-NEXT:         + unsafe { (strlen(name as *const core::ffi::c_char) as u64) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(export_name = "renamed_name")]
// CHECK-NEXT: extern "C-unwind" fn labeled_name(name: *const i8) -> i32 {
// CHECK-NEXT:     unsafe { (strlen(name as *const core::ffi::c_char) as u64) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn args_name(
// CHECK-NEXT:     mut args: core::ffi::VaList<'static>,
// CHECK-NEXT:     name: *const i8,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         args.next_arg::<i32>()
// CHECK-NEXT:             + ((strlen(name as *const core::ffi::c_char) as u64) as i32)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn lanes_name(
// CHECK-NEXT:     value: &core::simd::Simd<i32, 4>,
// CHECK-NEXT:     name: *const i8,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         ((value as *const core::simd::Simd<i32, 4>) as *mut core::simd::Simd<i32, 4>)
// CHECK-NEXT:             .read_unaligned()[1]
// CHECK-NEXT:             + ((strlen(name as *const core::ffi::c_char) as u64) as i32)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn plain_name(name: &core::ffi::CStr) -> i32 {
// CHECK-NEXT:     (name.count_bytes() as u64) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn plain_sum(values: &[i32]) -> i32 {
// CHECK-NEXT:     let count: i32 = values.len() as i32;
// CHECK-NEXT:     let mut sum: i32 = 0;
// CHECK-NEXT:     for i in 0..count {
// CHECK-NEXT:         sum += values[i as usize];
// CHECK-NEXT:     }
// CHECK-NEXT:     sum
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn plain_span(values: *const i32) -> i32 {
// CHECK-NEXT:     unsafe { *values.add(1) - *values.add(0) }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
