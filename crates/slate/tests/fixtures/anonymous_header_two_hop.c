#include "anonymous_header_wrapper.h"

int main(void) {
  anonymous_header_state state = {0};
  state.value.wide             = 7;
  return state.count + (state.value.wide != 7);
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_anonymous_header_types_h_4 {
// CHECK-NEXT:     count: i32,
// CHECK-NEXT:     value: __SlateRecord_anonymous_header_types_h_6,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_anonymous_header_types_h_4 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         count: 0i32,
// CHECK-NEXT:         value: __SlateRecord_anonymous_header_types_h_6::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_anonymous_header_types_h_6 {
// CHECK-NEXT:     wide: i32,
// CHECK-NEXT:     bytes: [i8; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_anonymous_header_types_h_6 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         wide: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut state: __SlateRecord_anonymous_header_types_h_4 = __SlateRecord_anonymous_header_types_h_4 {
// CHECK-NEXT:         count: 0,
// CHECK-NEXT:         ..__SlateRecord_anonymous_header_types_h_4::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     state.value.wide = 7;
// CHECK-NEXT:     state.count + (((unsafe { state.value.wide }) != 7) as i32)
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
