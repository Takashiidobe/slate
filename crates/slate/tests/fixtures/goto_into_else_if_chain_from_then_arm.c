#include <stdio.h>
static int merge(const unsigned *a, int an, const unsigned *b, int bn, unsigned *out) {
    int ai = 0, bi = 0, n = 0;
    unsigned v;
    for (;;) {
        if (ai < an && bi < bn) {
            if (a[ai] < b[bi]) {
                goto a_add;
            } else if (a[ai] == b[bi]) {
                v = a[ai]; ai++; bi++;
            } else {
                goto b_add;
            }
        } else if (ai < an) {
        a_add:
            v = a[ai++];
        } else if (bi < bn) {
        b_add:
            v = b[bi++];
        } else {
            break;
        }
        out[n++] = v;
    }
    return n;
}
int main(void) {
    unsigned a[] = {1, 4, 6, 9}, b[] = {2, 4, 7}, out[8];
    int n = merge(a, 4, b, 3, out);
    for (int i = 0; i < n; i++) printf("%u ", out[i]);
    printf("\n");
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn fflush(_0: *mut slate_support::FILE) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: fn merge(a: &[u32], b: &[u32], out: &mut [u32]) -> i32 {
// CHECK-NEXT:     let an: i32 = a.len() as i32;
// CHECK-NEXT:     let bn: i32 = b.len() as i32;
// CHECK-NEXT:     let mut ai: i32 = 0;
// CHECK-NEXT:     let mut bi: i32 = 0;
// CHECK-NEXT:     let mut n: i32 = 0;
// CHECK-NEXT:     let mut v: u32 = 0;
// CHECK-NEXT:     '[[SLATE_BREAK_0:__slate_break_[0-9]+]]: loop {
// CHECK-NEXT:         '[[SLATE_BREAK_1:__slate_break_[0-9]+]]: {
// CHECK-NEXT:             '[[SLATE_BREAK_2:__slate_break_[0-9]+]]: {
// CHECK-NEXT:                 '[[SLATE_BREAK_3:__slate_break_[0-9]+]]: {
// CHECK-NEXT:                     '[[SLATE_BREAK_4:__slate_break_[0-9]+]]: {
// CHECK-NEXT:                         '[[SLATE_BREAK_5:__slate_break_[0-9]+]]: {
// CHECK-NEXT:                             if ai < an && bi < bn {
// CHECK-NEXT:                                 if a[ai as usize] < b[bi as usize] {
// CHECK-NEXT:                                     break '[[SLATE_BREAK_3]];
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     if a[ai as usize] == b[bi as usize] {
// CHECK-NEXT:                                         v = a[ai as usize];
// CHECK-NEXT:                                         ai += 1;
// CHECK-NEXT:                                         bi += 1;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         break '[[SLATE_BREAK_5]];
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                                 break '[[SLATE_BREAK_1]];
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 if ai < an {
// CHECK-NEXT:                                     break '[[SLATE_BREAK_4]];
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     if !(bi < bn) {
// CHECK-NEXT:                                         break '[[SLATE_BREAK_0]];
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                         let [[V_0:__v[0-9]+]]: i32 = bi;
// CHECK-NEXT:                         bi = [[V_0]] + 1;
// CHECK-NEXT:                         v = b[[[V_0]] as usize];
// CHECK-NEXT:                         break '[[SLATE_BREAK_2]];
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:                 let [[V_1:__v[0-9]+]]: i32 = ai;
// CHECK-NEXT:                 ai = [[V_1]] + 1;
// CHECK-NEXT:                 v = a[[[V_1]] as usize];
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:         let [[V_2:__v[0-9]+]]: i32 = n;
// CHECK-NEXT:         n = [[V_2]] + 1;
// CHECK-NEXT:         out[[[V_2]] as usize] = v;
// CHECK-NEXT:     }
// CHECK-NEXT:     n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let a: __SlateAlign16<[u32; 4]> = __SlateAlign16([1u32, 4u32, 6u32, 9u32]);
// CHECK-NEXT:     let b: [u32; 3] = [2, 4, 7];
// CHECK-NEXT:     let mut out: __SlateAlign16<[u32; 8]> = __SlateAlign16([0u32; 8]);
// CHECK-NEXT:     let n: i32 = merge(a.0.as_slice(), b.as_slice(), out.0.as_mut_slice());
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"%u ".as_ptr(), out.0[i as usize]) };
// CHECK-NEXT:         unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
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
