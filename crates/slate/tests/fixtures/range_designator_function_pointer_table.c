#include <stdio.h>
typedef int (*h)(void *);
int a(void *p) { return 1; }
int b(void *p) { return 2; }
int c(char *p) { return 3; }
static const h t[8] = { [0 ... 7] = b, [1] = a, [2] = (h)c };
int main(void) { printf("%d %d %d %d\n", t[0](0), t[1](0), t[2](0), t[7](0)); return 0; }

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.a")]
// CHECK-NEXT: extern "C-unwind" fn a(p: *mut ()) -> i32 {
// CHECK-NEXT:     1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.b")]
// CHECK-NEXT: extern "C-unwind" fn b(p: *mut ()) -> i32 {
// CHECK-NEXT:     2
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.c")]
// CHECK-NEXT: extern "C-unwind" fn c(p: *mut i8) -> i32 {
// CHECK-NEXT:     3
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static t: __SlateAlign16<[Option<unsafe extern "C-unwind" fn(*mut ()) -> i32>; 8]> = __SlateAlign16(
// CHECK-NEXT:     {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: [Option<unsafe extern "C-unwind" fn(*mut ()) -> i32>; 8] = unsafe {
// CHECK-NEXT:             core::mem::zeroed()
// CHECK-NEXT:         };
// CHECK-NEXT:         [[T_0]][0] = Some(b);
// CHECK-NEXT:         [[T_0]][1] = Some(a);
// CHECK-NEXT:         [[T_0]][2] = unsafe {
// CHECK-NEXT:             core::mem::transmute::<Option<unsafe extern "C-unwind" fn(*mut i8) -> i32>, Option<unsafe extern "C-unwind" fn(*mut ()) -> i32>>(
// CHECK-NEXT:                 Some(c),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         let [[T_1:__t[0-9]+]]: Option<unsafe extern "C-unwind" fn(*mut ()) -> i32> = Some(b);
// CHECK-NEXT:         let mut [[T_2:__t[0-9]+]]: usize = 3;
// CHECK-NEXT:         while [[T_2]] <= 7 {
// CHECK-NEXT:             [[T_0]][[[T_2]]] = [[T_1]];
// CHECK-NEXT:             [[T_2]] += 1;
// CHECK-NEXT:         }
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         unsafe { t.0[0].unwrap()(core::ptr::null_mut::<()>()) },
// CHECK-NEXT:         unsafe { t.0[1].unwrap()(core::ptr::null_mut::<()>()) },
// CHECK-NEXT:         unsafe { t.0[2].unwrap()(core::ptr::null_mut::<()>()) },
// CHECK-NEXT:         unsafe { t.0[7].unwrap()(core::ptr::null_mut::<()>()) }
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
