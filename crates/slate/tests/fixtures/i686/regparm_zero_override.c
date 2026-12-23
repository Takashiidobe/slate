/* { dg-options "-mregparm=3" } */
int stack(int x) __attribute__((regparm(0)));
int stack(int x) { return x; }

int main(void) { return stack(1) != 1; }

// SLATE-FILECHECK-BEGIN i686-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: /// { dg-options "-mregparm=3" }
// CHECK-NEXT: fn stack(
// CHECK-NEXT:     __slate_register_pad_0: u32,
// CHECK-NEXT:     __slate_register_pad_1: u32,
// CHECK-NEXT:     __slate_register_pad_2: u32,
// CHECK-NEXT:     x: i32,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     x
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     (stack(0, 0, 0, 1) != 1) as i32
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
