#include <stdio.h>

struct event {
  int type;
  union {
    struct {
      char *value;
    } alias;
    struct {
      char *handle;
      char *suffix;
    } tag;
  } data;
};

int main(void) {
  struct event e;
  e.type            = 1;
  char h[]          = "H";
  char s[]          = "S";
  e.data.tag.handle = h;
  e.data.tag.suffix = s;
  printf("%d %s%s\n", e.type, e.data.tag.handle, e.data.tag.suffix);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct event {
// CHECK-NEXT:     r#type: i32,
// CHECK-NEXT:     data: __SlateRecord_nested_anon_struct_fields_c_5,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl event {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         r#type: 0i32,
// CHECK-NEXT:         data: __SlateRecord_nested_anon_struct_fields_c_5::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_nested_anon_struct_fields_c_5 {
// CHECK-NEXT:     alias: __SlateRecord_nested_anon_struct_fields_c_6,
// CHECK-NEXT:     tag: __SlateRecord_nested_anon_struct_fields_c_9,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_nested_anon_struct_fields_c_5 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         tag: __SlateRecord_nested_anon_struct_fields_c_9::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_nested_anon_struct_fields_c_6 {
// CHECK-NEXT:     value: *mut i8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_nested_anon_struct_fields_c_9 {
// CHECK-NEXT:     handle: *mut i8,
// CHECK-NEXT:     suffix: *mut i8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_nested_anon_struct_fields_c_9 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         handle: core::ptr::null_mut(),
// CHECK-NEXT:         suffix: core::ptr::null_mut(),
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut e: event = event::ZERO;
// CHECK-NEXT:     e.r#type = 1;
// CHECK-NEXT:     let mut h: [i8; 2] = slate_support::__slate_chars(b"H\0");
// CHECK-NEXT:     let mut s: [i8; 2] = slate_support::__slate_chars(b"S\0");
// CHECK-NEXT:     e.data.tag.handle = h.as_mut_ptr();
// CHECK-NEXT:     e.data.tag.suffix = s.as_mut_ptr();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %s%s\n".as_ptr(),
// CHECK-NEXT:             e.r#type,
// CHECK-NEXT:             e.data.tag.handle,
// CHECK-NEXT:             e.data.tag.suffix,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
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
