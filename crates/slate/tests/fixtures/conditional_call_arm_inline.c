#include <stdio.h>

static int calls;

static int bump(int value) {
    calls++;
    return value * 2;
}

static int returned(int flag) { return flag ? bump(flag) : 0; }

static int argument(int flag) { return bump(flag ? bump(1) : 2) + 1; }

static int stored(int flag, int *out) {
    *out = flag ? bump(flag) : -1;
    return *out;
}

static int arm_statements(int flag, int value) { return flag ? (value = bump(value), value + 1) : 0; }

static int both_arms(int flag) { return flag ? bump(3) : bump(4); }

static int kept(int flag) { return (flag ? bump(5) : 6) + (bump(7), 1); }

#define MIN(a, b) ((a) < (b) ? (a) : (b))

static int guarded_macro(int flag, int *hit) { return flag && MIN((*hit)++, 5); }

int main(void) {
    int out = 0;
    printf("%d %d\n", returned(0), returned(4));
    printf("%d %d\n", argument(0), argument(1));
    printf("%d %d %d\n", stored(0, &out), stored(9, &out), out);
    printf("%d %d\n", arm_statements(0, 5), arm_statements(1, 5));
    printf("%d %d\n", both_arms(0), both_arms(1));
    printf("%d %d\n", kept(0), kept(1));
    int hit = 0;
    printf("%d", guarded_macro(0, &hit));
    printf(" %d", hit);
    printf(" %d", guarded_macro(1, &hit));
    printf(" %d\n", hit);
    printf("calls %d\n", calls);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn bump(value: i32) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     value * 2
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn returned(flag: i32) -> i32 {
// CHECK-NEXT:     if flag != 0 { bump(flag) } else { 0 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn argument(flag: i32) -> i32 {
// CHECK-NEXT:     bump(if flag != 0 { bump(1i32) } else { 2i32 }) + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn stored(flag: i32, out: &mut i32) -> i32 {
// CHECK-NEXT:     *out = if flag != 0 { bump(flag) } else { -1 };
// CHECK-NEXT:     *out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn arm_statements(flag: i32, mut value: i32) -> i32 {
// CHECK-NEXT:     if flag != 0 {
// CHECK-NEXT:         value = bump(value);
// CHECK-NEXT:         value + 1
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn both_arms(flag: i32) -> i32 {
// CHECK-NEXT:     if flag != 0 { bump(3i32) } else { bump(4i32) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn kept(flag: i32) -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = if flag != 0 {
// CHECK-NEXT:         bump(5i32)
// CHECK-NEXT:     } else {
// CHECK-NEXT:         6
// CHECK-NEXT:     };
// CHECK-NEXT:     bump(7i32);
// CHECK-NEXT:     [[V_0]] + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn guarded_macro(flag: i32, hit: &mut i32) -> i32 {
// CHECK-NEXT:     (flag != 0
// CHECK-NEXT:         && {
// CHECK-NEXT:             let [[V_0]]: i32 = *hit;
// CHECK-NEXT:             *hit = [[V_0]] + 1;
// CHECK-NEXT:             (if [[V_0]] < 5 {
// CHECK-NEXT:                 let [[V_1:__v[0-9]+]]: i32 = *hit;
// CHECK-NEXT:                 *hit = [[V_1]] + 1;
// CHECK-NEXT:                 [[V_1]]
// CHECK-NEXT:             } else {
// CHECK-NEXT:                 5i32
// CHECK-NEXT:             }) != 0
// CHECK-NEXT:         }) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     println!("{} {}", returned(0i32), returned(4i32));
// CHECK-NEXT:     println!("{} {}", argument(0i32), argument(1i32));
// CHECK-NEXT:     let __slate_printf_arg0 = stored(0i32, &mut out);
// CHECK-NEXT:     let __slate_printf_arg1 = stored(9i32, &mut out);
// CHECK-NEXT:     println!("{} {} {}", __slate_printf_arg0, __slate_printf_arg1, out);
// CHECK-NEXT:     println!("{} {}", arm_statements(0i32, 5i32), arm_statements(1i32, 5i32));
// CHECK-NEXT:     println!("{} {}", both_arms(0i32), both_arms(1i32));
// CHECK-NEXT:     println!("{} {}", kept(0i32), kept(1i32));
// CHECK-NEXT:     let mut hit: i32 = 0;
// CHECK-NEXT:     let __slate_printf_arg0 = guarded_macro(0i32, &mut hit);
// CHECK-NEXT:     print!("{}", __slate_printf_arg0);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     print!(" {}", hit);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let __slate_printf_arg0 = guarded_macro(1i32, &mut hit);
// CHECK-NEXT:     print!(" {}", __slate_printf_arg0);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     println!(" {}", hit);
// CHECK-NEXT:     println!("calls {}", unsafe { calls });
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
