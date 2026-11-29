#include <stdio.h>
#include "api.h"

static int pass_args(int count, ...) {
    va_list args;
    va_start(args, count);
    int result = args_name(args, "args");
    va_end(args);
    return result;
}

int main(void) {
    struct meter meter = {1, {2}};
    struct meter *meter_ref = &meter;
    struct meter other = {4, {1}};
    struct item item = {3};
    struct item *item_ref = &item;
    lanes value = {1, 2, 3, 4};
    int values[3] = {1, 5, 9};
    int total = 0;
    printf("%d\n", meter_name(&meter_ref, "meter"));
    printf("%d\n", meter_sum(&meter_ref, values, 3));
    printf("%d\n", meter_span(&meter_ref, values));
    printf("%d\n", meter_forward(&meter_ref, values));
    meter_bump(&other, &total);
    printf("%d %ld\n", total, other.count);
    printf("%d\n", item_name(&item_ref, "item"));
    printf("%d\n", labeled_name("label"));
    printf("%d\n", pass_args(1, 40));
    printf("%d\n", lanes_name(&value, "lanes"));
    printf("%d\n", plain_name("plain"));
    printf("%d\n", plain_sum(values, 3));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[path = "api.rs"]
// CHECK-NEXT: mod __slate_unit_api;
// CHECK-EMPTY:
// CHECK-NEXT: use crate::__slate_unit_api::plain_name;
// CHECK-NEXT: use crate::__slate_unit_api::plain_sum;
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn meter_name([[ARG_0:arg[0-9]+]]: &*mut meter, [[ARG_1:arg[0-9]+]]: *const i8) -> i32;
// CHECK-NEXT:     fn meter_sum([[ARG_0]]: &*mut meter, [[ARG_1]]: *const i32, [[ARG_2:arg[0-9]+]]: i32) -> i32;
// CHECK-NEXT:     fn meter_span([[ARG_0]]: &*mut meter, [[ARG_1]]: *const i32) -> i32;
// CHECK-NEXT:     fn meter_forward([[ARG_0]]: &*mut meter, [[ARG_1]]: *const i32) -> i32;
// CHECK-NEXT:     fn meter_bump([[ARG_0]]: &mut meter, [[ARG_1]]: &mut i32);
// CHECK-NEXT:     fn item_name([[ARG_0]]: &*mut item, [[ARG_1]]: *const i8) -> i32;
// CHECK-NEXT:     #[link_name = "renamed_name"]
// CHECK-NEXT:     fn labeled_name([[ARG_0]]: *const i8) -> i32;
// CHECK-NEXT:     fn args_name([[ARG_0]]: core::ffi::VaList<'static>, [[ARG_1]]: *const i8) -> i32;
// CHECK-NEXT:     fn lanes_name([[ARG_0]]: &core::simd::Simd<i32, 4>, [[ARG_1]]: *const i8) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn fflush(_0: *mut slate_support::FILE) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct meter {
// CHECK-NEXT:     count: i64,
// CHECK-NEXT:     scale: core::simd::Simd<i32, 4>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct item {
// CHECK-NEXT:     value: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C-unwind" fn pass_args(count: i32, mut __va_args: ...) -> i32 {
// CHECK-NEXT:     let mut args: core::ffi::VaList<'static> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     args = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::ffi::VaList<'_>, core::ffi::VaList<'static>>(
// CHECK-NEXT:             __va_args.clone(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let result: i32 = unsafe { args_name(args.clone(), c"args".as_ptr()) };
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut meter: meter = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: meter = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].count = 1i64;
// CHECK-NEXT:         [[T_0]].scale = core::simd::Simd::from_array(
// CHECK-NEXT:             {
// CHECK-NEXT:                 let mut [[T_1:__t[0-9]+]]: [i32; 4] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:                 [[T_1]][0] = 2i32;
// CHECK-NEXT:                 [[T_1]]
// CHECK-NEXT:             },
// CHECK-NEXT:         );
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let meter_ref: *mut meter = core::ptr::addr_of_mut!(meter);
// CHECK-NEXT:     let mut other: meter = {
// CHECK-NEXT:         let mut [[T_2:__t[0-9]+]]: meter = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_2]].count = 4i64;
// CHECK-NEXT:         [[T_2]].scale = core::simd::Simd::from_array(
// CHECK-NEXT:             {
// CHECK-NEXT:                 let mut [[T_3:__t[0-9]+]]: [i32; 4] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:                 [[T_3]][0] = 1i32;
// CHECK-NEXT:                 [[T_3]]
// CHECK-NEXT:             },
// CHECK-NEXT:         );
// CHECK-NEXT:         [[T_2]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut item: item = item { value: 3 };
// CHECK-NEXT:     let item_ref: *mut item = core::ptr::addr_of_mut!(item);
// CHECK-NEXT:     let value: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1i32, 2i32, 3i32, 4i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut values: [i32; 3] = [1, 5, 9];
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     println!("{}", unsafe { meter_name(&meter_ref, c"meter".as_ptr()) });
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{}",
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_4:__t[0-9]+]] = values.as_mut_ptr() as *const i32;
// CHECK-NEXT:             unsafe { meter_sum(&meter_ref, [[T_4]], 3i32) }
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{}",
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_5:__t[0-9]+]] = values.as_mut_ptr() as *const i32;
// CHECK-NEXT:             unsafe { meter_span(&meter_ref, [[T_5]]) }
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{}",
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_6:__t[0-9]+]] = values.as_mut_ptr() as *const i32;
// CHECK-NEXT:             unsafe { meter_forward(&meter_ref, [[T_6]]) }
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe { meter_bump(&mut other, &mut total) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %ld\n".as_ptr(), total, other.count) };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     println!("{}", unsafe { item_name(&item_ref, c"item".as_ptr()) });
// CHECK-NEXT:     println!("{}", unsafe { labeled_name(c"label".as_ptr()) });
// CHECK-NEXT:     println!("{}", unsafe { pass_args(1i32, 40i32) });
// CHECK-NEXT:     println!("{}", unsafe { lanes_name(&value, c"lanes".as_ptr()) });
// CHECK-NEXT:     println!("{}", plain_name(c"plain"));
// CHECK-NEXT:     println!("{}", plain_sum(values.as_slice()));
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
