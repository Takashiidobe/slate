#include <stddef.h>
#include <stdio.h>

#define EMPTY_CONFIG ""
#define GLOB_CONFIG "suite.*"
#define PARAM_FROM_CONFIG(config) (config[0] ? config : NULL)

static char *empty_param = PARAM_FROM_CONFIG(EMPTY_CONFIG);
static char *glob_param = PARAM_FROM_CONFIG(GLOB_CONFIG);
static int second = "abc"[1];
static int terminator = "abc"[3];
static signed char high = "\xff"[0];
static unsigned char high_unsigned = (unsigned char)"\xfe"[0];
static int indexed = 2["pqr"];
static const char *pick = ("q"[0] == 'q') ? "yes" : "no";

int main(void) {
  printf("%d %s\n", empty_param == NULL, glob_param ? glob_param : "(null)");
  printf("%d %d %d %d\n", second, terminator, high, high_unsigned);
  printf("%c %s\n", indexed, pick);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static mut empty_param: *mut i8 = if 0i8 != 0i8 {
// CHECK-NEXT:     c"".as_ptr() as *mut i8
// CHECK-NEXT: } else {
// CHECK-NEXT:     core::ptr::null_mut::<i8>()
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut glob_param: *mut i8 = if 115i8 != 0i8 {
// CHECK-NEXT:     c"suite.*".as_ptr() as *mut i8
// CHECK-NEXT: } else {
// CHECK-NEXT:     core::ptr::null_mut::<i8>()
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut second: i32 = 98;
// CHECK-EMPTY:
// CHECK-NEXT: static mut terminator: i32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: static mut high: i8 = -1;
// CHECK-EMPTY:
// CHECK-NEXT: static mut high_unsigned: u8 = -2i8 as u8;
// CHECK-EMPTY:
// CHECK-NEXT: static mut indexed: i32 = 114;
// CHECK-EMPTY:
// CHECK-NEXT: static mut pick: *const i8 = (if 113i32 == (b'q' as i32) {
// CHECK-NEXT:     c"yes".as_ptr() as *mut i8
// CHECK-NEXT: } else {
// CHECK-NEXT:     c"no".as_ptr() as *mut i8
// CHECK-NEXT: }) as *const i8;
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         unsafe { empty_param.is_null() as i32 },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::c_text(
// CHECK-NEXT:                 if !glob_param.is_null() {
// CHECK-NEXT:                     glob_param
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     c"(null)".as_ptr() as *mut i8
// CHECK-NEXT:                 },
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         unsafe { second },
// CHECK-NEXT:         unsafe { terminator },
// CHECK-NEXT:         unsafe { high as i32 },
// CHECK-NEXT:         unsafe { high_unsigned as i32 }
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         slate_support::c_byte(unsafe { indexed as u8 }),
// CHECK-NEXT:         unsafe { slate_support::c_text(pick) }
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
