#include <stdio.h>

struct its { unsigned long long typer; };

#define IS_V4_1(its) (!!((its)->typer & (1ULL << 40)))

static int build(struct its *its) {
    int r = 0;
    if (!IS_V4_1(its))
        goto out;
    r = 1;
out:
    return r;
}

int main(void) {
    struct its v4 = {1ULL << 40};
    struct its v3 = {1ULL << 39};
    printf("%d %d\n", build(&v4), build(&v3));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! IS_V4_1 {
// CHECK-NEXT:     ($its:expr) => {
// CHECK-NEXT:         !(!((unsafe { (*$its).typer }) & 1u64 << 40i32 != 0))
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct its {
// CHECK-NEXT:     typer: u64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn build(its: *mut its) -> i32 {
// CHECK-NEXT:     let mut r: i32 = 0;
// CHECK-NEXT:     if IS_V4_1!(its) {
// CHECK-NEXT:         r = 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     r
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut v4: its = its { typer: 1u64 << 40i32 };
// CHECK-NEXT:     let mut v3: its = its { typer: 1u64 << 39i32 };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         build(core::ptr::addr_of_mut!(v4)),
// CHECK-NEXT:         build(core::ptr::addr_of_mut!(v3))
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
