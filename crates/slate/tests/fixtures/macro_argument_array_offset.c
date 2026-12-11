#include <stdio.h>

struct node {
    int value;
};

struct head {
    struct node *first;
};

#define INIT_HEAD(ptr) ((ptr)->first = NULL)

static struct node sentinel = {7};
static struct head table[8];

int main(void) {
    int n;
    for (n = 0; n < 8; ++n)
        table[n].first = &sentinel;
    for (n = 0; n < 8; n += 2)
        INIT_HEAD(table + n);
    for (n = 0; n < 8; ++n)
        printf("%d", table[n].first ? table[n].first->value : 0);
    printf("\n");
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! INIT_HEAD {
// CHECK-NEXT:     ($ptr:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             (*$ptr).first = core::ptr::null_mut::<node>();
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct node {
// CHECK-NEXT:     value: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct head {
// CHECK-NEXT:     first: *mut node,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl head {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         first: core::ptr::null_mut(),
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut sentinel: node = node { value: 7i32 };
// CHECK-EMPTY:
// CHECK-NEXT: static mut table: __SlateAlign16<[head; 8]> = __SlateAlign16([head::ZERO; 8]);
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut n: i32 = 0;
// CHECK-NEXT:     while n < 8 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             table.0[n as usize].first = core::ptr::addr_of_mut!(sentinel);
// CHECK-NEXT:         }
// CHECK-NEXT:         n += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     n = 0;
// CHECK-NEXT:     while n < 8 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             INIT_HEAD!(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(table.0) as *mut head).offset(n as isize)
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         n += 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     n = 0;
// CHECK-NEXT:     while n < 8 {
// CHECK-NEXT:         print!(
// CHECK-NEXT:             "{}",
// CHECK-NEXT:             if !unsafe { table.0[n as usize].first.is_null() } {
// CHECK-NEXT:                 unsafe { (*table.0[n as usize].first).value }
// CHECK-NEXT:             } else {
// CHECK-NEXT:                 0i32
// CHECK-NEXT:             }
// CHECK-NEXT:         );
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         n += 1;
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
