#include <stdio.h>

struct container {
  int prefix;
  union {
    int   integer;
    float real;
  };
  struct {
    int x;
    int y;
  };
};

int main(void) {
  struct container value = {0};
  value.prefix           = 3;
  value.integer          = 31;
  value.x                = 37;
  value.y                = 41;
  printf("%d %d %d %d %zu\n", value.prefix, value.integer, value.x, value.y,
         sizeof(value));
  value.real = 2.5f;
  printf("%d\n", (int)value.real);
  struct container positional = {1, {2}, {3, 4}};
  struct container designated = {.y = 7, .integer = 6, .prefix = 5};
  printf("%d %d %d %d\n", positional.prefix, positional.integer, positional.x,
         positional.y);
  printf("%d %d %d %d\n", designated.prefix, designated.integer, designated.x,
         designated.y);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct container {
// CHECK-NEXT:     prefix: i32,
// CHECK-NEXT:     [[SLATE_ANON_0:__slate_anon_[0-9]+]]: __SlateRecord_anonymous_members_c_5,
// CHECK-NEXT:     [[SLATE_ANON_1:__slate_anon_[0-9]+]]: __SlateRecord_anonymous_members_c_9,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl container {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         prefix: 0i32,
// CHECK-NEXT:         [[SLATE_ANON_0]]: __SlateRecord_anonymous_members_c_5::ZERO,
// CHECK-NEXT:         [[SLATE_ANON_1]]: __SlateRecord_anonymous_members_c_9::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_anonymous_members_c_5 {
// CHECK-NEXT:     integer: i32,
// CHECK-NEXT:     real: f32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_anonymous_members_c_5 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         integer: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_anonymous_members_c_9 {
// CHECK-NEXT:     x: i32,
// CHECK-NEXT:     y: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __SlateRecord_anonymous_members_c_9 {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         x: 0i32,
// CHECK-NEXT:         y: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut value: container = container {
// CHECK-NEXT:         prefix: 0,
// CHECK-NEXT:         ..container::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     value.prefix = 3;
// CHECK-NEXT:     value.[[SLATE_ANON_0]].integer = 31;
// CHECK-NEXT:     value.[[SLATE_ANON_1]].x = 37;
// CHECK-NEXT:     value.[[SLATE_ANON_1]].y = 41;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %d %d %zu\n".as_ptr(),
// CHECK-NEXT:             value.prefix,
// CHECK-NEXT:             value.[[SLATE_ANON_0]].integer,
// CHECK-NEXT:             value.[[SLATE_ANON_1]].x,
// CHECK-NEXT:             value.[[SLATE_ANON_1]].y,
// CHECK-NEXT:             core::mem::size_of::<container>() as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     value.[[SLATE_ANON_0]].real = 2.5f32;
// CHECK-NEXT:     println!("{}", unsafe { value.[[SLATE_ANON_0]].real as i32 });
// CHECK-NEXT:     let positional: container = container {
// CHECK-NEXT:         prefix: 1,
// CHECK-NEXT:         [[SLATE_ANON_0]]: __SlateRecord_anonymous_members_c_5 {
// CHECK-NEXT:             integer: 2,
// CHECK-NEXT:         },
// CHECK-NEXT:         [[SLATE_ANON_1]]: __SlateRecord_anonymous_members_c_9 {
// CHECK-NEXT:             x: 3,
// CHECK-NEXT:             y: 4,
// CHECK-NEXT:         },
// CHECK-NEXT:     };
// CHECK-NEXT:     let designated: container = container {
// CHECK-NEXT:         prefix: 5,
// CHECK-NEXT:         [[SLATE_ANON_0]]: __SlateRecord_anonymous_members_c_5 {
// CHECK-NEXT:             integer: 6,
// CHECK-NEXT:         },
// CHECK-NEXT:         [[SLATE_ANON_1]]: __SlateRecord_anonymous_members_c_9 {
// CHECK-NEXT:             y: 7,
// CHECK-NEXT:             ..__SlateRecord_anonymous_members_c_9::ZERO
// CHECK-NEXT:         },
// CHECK-NEXT:     };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         positional.prefix,
// CHECK-NEXT:         unsafe { positional.[[SLATE_ANON_0]].integer },
// CHECK-NEXT:         positional.[[SLATE_ANON_1]].x,
// CHECK-NEXT:         positional.[[SLATE_ANON_1]].y
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         designated.prefix,
// CHECK-NEXT:         unsafe { designated.[[SLATE_ANON_0]].integer },
// CHECK-NEXT:         designated.[[SLATE_ANON_1]].x,
// CHECK-NEXT:         designated.[[SLATE_ANON_1]].y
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
