#include <stdio.h>

static const int link_rate_hbr2 = 540000;

static int classify(unsigned rate) {
    const unsigned link_rate_hbr3 = 810000;
    const unsigned link_rate_hbr3_half = link_rate_hbr3 / 2;
    switch (rate) {
    case link_rate_hbr3:
        return 3;
    case link_rate_hbr2:
        return 2;
    case link_rate_hbr3_half:
        return 1;
    default:
        return 0;
    }
}

int main(void) {
    printf("%d %d %d %d\n", classify(810000), classify(540000), classify(405000), classify(7));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static link_rate_hbr2: i32 = 540000;
// CHECK-EMPTY:
// CHECK-NEXT: fn classify(rate: u32) -> i32 {
// CHECK-NEXT:     let link_rate_hbr3: u32 = 810000;
// CHECK-NEXT:     let link_rate_hbr3_half: u32 = link_rate_hbr3 / 2;
// CHECK-NEXT:     match rate {
// CHECK-NEXT:         810000 => {
// CHECK-NEXT:             return 3;
// CHECK-NEXT:         }
// CHECK-NEXT:         540000 => {
// CHECK-NEXT:             return 2;
// CHECK-NEXT:         }
// CHECK-NEXT:         405000 => {
// CHECK-NEXT:             return 1;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {
// CHECK-NEXT:             return 0;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { core::mem::zeroed() }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         classify(810000u32),
// CHECK-NEXT:         classify(540000u32),
// CHECK-NEXT:         classify(405000u32),
// CHECK-NEXT:         classify(7u32)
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
