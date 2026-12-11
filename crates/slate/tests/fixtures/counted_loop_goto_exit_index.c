#include <stdio.h>

static int values[6] = {4, 8, 15, -16, 23, 42};
static int calls;

static int next(int *out) {
    if (calls >= 6)
        return -1;
    *out = values[calls++];
    return *out < 0 ? -1 : 0;
}

static void report(unsigned index) {
    printf("truncated at %u\n", index);
}

static int read_map(int count, int *node) {
    unsigned i;
    int rc, buf;
    rc = next(&buf);
    if (rc < 0)
        goto out;
    if (!count) {
        *node = 0;
        goto ok;
    }
    for (i = 0; i < count; i++) {
        rc = next(&buf);
        if (rc < 0) {
            report(i);
            goto bad;
        }
        *node += buf;
    }
ok:
    rc = 0;
out:
    return rc;
bad:
    rc = -22;
    goto out;
}

int main(void) {
    int node = 0;
    printf("%d %d\n", read_map(2, &node), node);
    printf("%d %d\n", read_map(5, &node), node);
    calls = 0;
    printf("%d %d\n", read_map(0, &node), node);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut values: __SlateAlign16<[i32; 6]> = __SlateAlign16(
// CHECK-NEXT:     [4i32, 8i32, 15i32, -16i32, 23i32, 42i32],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn next(out: &mut i32) -> i32 {
// CHECK-NEXT:     if (unsafe { calls }) >= 6 {
// CHECK-NEXT:         return -1;
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = unsafe { calls };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls = [[V_0]] + 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     *out = unsafe { values.0[[[V_0]] as usize] };
// CHECK-NEXT:     if *out < 0 { -1 } else { 0 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn report(index: u32) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"truncated at %u\n".as_ptr(), index) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn read_map(count: i32, node: &mut i32) -> i32 {
// CHECK-NEXT:     let mut buf: i32 = 0;
// CHECK-NEXT:     let mut rc: i32 = next(&mut buf);
// CHECK-NEXT:     '[[JOIN_0:__join_[0-9]+]]: {
// CHECK-NEXT:         if rc >= 0 {
// CHECK-NEXT:             '[[JOIN_1:__join_[0-9]+]]: {
// CHECK-NEXT:                 if count == 0 {
// CHECK-NEXT:                     *node = 0;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     let mut i: u32 = 0;
// CHECK-NEXT:                     loop {
// CHECK-NEXT:                         if i < (count as u32) {
// CHECK-NEXT:                             rc = next(&mut buf);
// CHECK-NEXT:                             if rc < 0 {
// CHECK-NEXT:                                 break;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 *node += buf;
// CHECK-NEXT:                                 i = i.wrapping_add(1);
// CHECK-NEXT:                             }
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             break '[[JOIN_1]];
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                     report(i);
// CHECK-NEXT:                     rc = -22;
// CHECK-NEXT:                     break '[[JOIN_0]];
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             rc = 0;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     rc
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut node: i32 = 0;
// CHECK-NEXT:     let __slate_printf_arg0 = read_map(2i32, &mut node);
// CHECK-NEXT:     println!("{} {}", __slate_printf_arg0, node);
// CHECK-NEXT:     let __slate_printf_arg0 = read_map(5i32, &mut node);
// CHECK-NEXT:     println!("{} {}", __slate_printf_arg0, node);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls = 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     let __slate_printf_arg0 = read_map(0i32, &mut node);
// CHECK-NEXT:     println!("{} {}", __slate_printf_arg0, node);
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
