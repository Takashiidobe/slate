#include <stdio.h>

typedef struct {
  long u;
  long tag;
} Value;

static char text[] = "a/b";

static char *find(const char *s, int c) {
  for (; *s; s++)
    if (*s == c)
      return (char *)s;
  return 0;
}

#define GET_TAG(v) ((int)(v).tag)
#define HAS_REF_COUNT(v) ((unsigned)GET_TAG(v) >= (unsigned)3)
#define CONST_FIND(s, c)                                                       \
  _Generic((s), const char *: (const char *)find(s, c), default: find(s, c))
#define FIND(s, c) CONST_FIND((const char *)s, (int)c)

static int has_ref_count(Value v) { return HAS_REF_COUNT(v); }

static int has_slash(unsigned char *s) { return FIND(s, '/') != 0; }

int main(void) {
  Value counted = {0, 5};
  Value plain = {0, -1};
  printf("%d %d\n", has_ref_count(counted), has_ref_count(plain));
  printf("%d %d\n", has_slash((unsigned char *)text),
         has_slash((unsigned char *)"ab"));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CONST_FIND {
// CHECK-NEXT:     ($s:expr, $c:expr) => {
// CHECK-NEXT:         find($s, ($c) as i32) as *const i8
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! FIND {
// CHECK-NEXT:     ($s:expr, $c:expr) => {
// CHECK-NEXT:         CONST_FIND!(($s) as *const i8, $c)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! GET_TAG {
// CHECK-NEXT:     ($v:expr) => {
// CHECK-NEXT:         $v.tag as i32
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! HAS_REF_COUNT {
// CHECK-NEXT:     ($v:expr) => {
// CHECK-NEXT:         (GET_TAG!($v) as u32) >= (3i32 as u32)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_macro_cast_body_under_outer_conversion_c_3 {
// CHECK-NEXT:     u: i64,
// CHECK-NEXT:     tag: i64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut text: [i8; 4] = slate_support::__slate_chars(b"a/b\0");
// CHECK-EMPTY:
// CHECK-NEXT: fn find(mut s: *const i8, c: i32) -> *mut i8 {
// CHECK-NEXT:     while (unsafe { *s }) != 0 {
// CHECK-NEXT:         if (unsafe { *s as i32 }) == c {
// CHECK-NEXT:             return s as *mut i8;
// CHECK-NEXT:         }
// CHECK-NEXT:         s = unsafe { s.add(1) };
// CHECK-NEXT:     }
// CHECK-NEXT:     core::ptr::null_mut::<i8>()
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn has_ref_count(v: __SlateRecord_macro_cast_body_under_outer_conversion_c_3) -> i32 {
// CHECK-NEXT:     HAS_REF_COUNT!(v) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn has_slash(s: *mut u8) -> i32 {
// CHECK-NEXT:     !FIND!(s, b'/' as i32).is_null() as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let counted: __SlateRecord_macro_cast_body_under_outer_conversion_c_3 = __SlateRecord_macro_cast_body_under_outer_conversion_c_3 {
// CHECK-NEXT:         u: 0,
// CHECK-NEXT:         tag: 5,
// CHECK-NEXT:     };
// CHECK-NEXT:     let plain: __SlateRecord_macro_cast_body_under_outer_conversion_c_3 = __SlateRecord_macro_cast_body_under_outer_conversion_c_3 {
// CHECK-NEXT:         u: 0,
// CHECK-NEXT:         tag: -1,
// CHECK-NEXT:     };
// CHECK-NEXT:     println!("{} {}", has_ref_count(counted), has_ref_count(plain));
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         has_slash(core::ptr::addr_of_mut!(text) as *mut u8),
// CHECK-NEXT:         has_slash(c"ab".as_ptr() as *mut u8)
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
