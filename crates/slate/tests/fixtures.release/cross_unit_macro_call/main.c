#include <stdio.h>
#include "api.h"

int main(void) {
    struct item a = {1, 2};
    int values[3] = {1, 2, 3};
    printf("%d\n", user(&a));
    printf("%d\n", SET(&a, 7));
    printf("%d\n", MAYBE(&a));
    printf("%d %d\n", GET(&a), item_get(&a));
    printf("%d\n", SUM(values, 3));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_types;
// CHECK-NEXT: #[path = "api.rs"]
// CHECK-NEXT: mod __slate_unit_api;
// CHECK-NEXT: #[path = "user.rs"]
// CHECK-NEXT: mod __slate_unit_user;
// CHECK-EMPTY:
// CHECK-NEXT: use crate::__slate_types::item;
// CHECK-NEXT: use crate::__slate_unit_api::item_get;
// CHECK-NEXT: use crate::__slate_unit_api::item_maybe;
// CHECK-NEXT: use crate::__slate_unit_api::item_set;
// CHECK-NEXT: use crate::__slate_unit_api::item_sum;
// CHECK-NEXT: use crate::__slate_unit_user::user;
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! GET {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         unsafe { item_get(&(*$p)) }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! MAYBE {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         unsafe { item_maybe((($p) as *mut item).as_mut()) }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SET {
// CHECK-NEXT:     ($p:expr, $v:expr) => {
// CHECK-NEXT:         {
// CHECK-NEXT:             let __t = $v;
// CHECK-NEXT:             unsafe { item_set(&mut (*$p), __t) }
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SUM {
// CHECK-NEXT:     ($values:expr, $count:expr) => {
// CHECK-NEXT:         unsafe { item_sum(($values) as *const i32, $count) }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut a: item = item { n: 1, k: 2 };
// CHECK-NEXT:     let mut values: [i32; 3] = [1, 2, 3];
// CHECK-NEXT:     let __slate_printf_arg0 = user(&mut a);
// CHECK-NEXT:     println!("{}", __slate_printf_arg0);
// CHECK-NEXT:     println!("{}", SET!(core::ptr::addr_of_mut!(a), 7i32));
// CHECK-NEXT:     println!("{}", MAYBE!(core::ptr::addr_of_mut!(a)));
// CHECK-NEXT:     println!("{} {}", GET!(core::ptr::addr_of_mut!(a)), item_get(&a));
// CHECK-NEXT:     println!("{}", SUM!(values.as_mut_ptr(), 3i32));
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
