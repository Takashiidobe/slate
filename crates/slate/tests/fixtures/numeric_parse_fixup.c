#include <stdio.h>
#include <stdlib.h>

// @check-fn-begin
int main(void) {
  char  whole[]          = "42";
  char  whole_long[]     = "-12345";
  char  whole_unsigned[] = "77";
  char  leading[]        = "  -17tail";
  char  empty[]          = "";
  char  large[]          = "999999999999999999999999999999";
  char  flt[]            = "  -3.5e2rest";
  char  end_source[]     = "12tail";
  char *end              = 0;

  printf("%d %ld %lu %ld %ld %lu %.1f\n", atoi(whole),
         strtol(whole_long, 0, 10), strtoul(whole_unsigned, 0, 10),
         atol(leading), strtol(large, 0, 10), strtoul(empty, 0, 10),
         strtod(flt, 0));

  long raw = strtol(end_source, &end, 10);
  printf("%ld %c\n", raw, *end);
  return 0;
}
// @check-fn-end

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut whole: [i8; 3] = slate_support::__slate_chars(b"42\0");
// CHECK-NEXT:     let mut whole_long: [i8; 7] = slate_support::__slate_chars(b"-12345\0");
// CHECK-NEXT:     let mut whole_unsigned: [i8; 3] = slate_support::__slate_chars(b"77\0");
// CHECK-NEXT:     let mut leading: [i8; 10] = slate_support::__slate_chars(b"  -17tail\0");
// CHECK-NEXT:     let mut empty: [i8; 1] = slate_support::__slate_chars(b"\0");
// CHECK-NEXT:     let mut large: __SlateAlign16<[i8; 31]> = __SlateAlign16(
// CHECK-NEXT:         slate_support::__slate_chars(b"999999999999999999999999999999\0"),
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut flt: [i8; 13] = slate_support::__slate_chars(b"  -3.5e2rest\0");
// CHECK-NEXT:     let mut end_source: [i8; 7] = slate_support::__slate_chars(b"12tail\0");
// CHECK-NEXT:     let mut end: *mut i8 = core::ptr::null_mut::<i8>();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %ld %lu %ld %ld %lu %.1f\n".as_ptr(),
// CHECK-NEXT:             slate_support::__slate_atoi(
// CHECK-NEXT:                 ((whole.as_mut_ptr() as *const i8) as *const core::ffi::c_char)
// CHECK-NEXT:                     as *const i8,
// CHECK-NEXT:             ),
// CHECK-NEXT:             strtol(
// CHECK-NEXT:                 whole_long.as_mut_ptr() as *const i8,
// CHECK-NEXT:                 core::ptr::null_mut::<*mut i8>(),
// CHECK-NEXT:                 10i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:             strtoul(
// CHECK-NEXT:                 whole_unsigned.as_mut_ptr() as *const i8,
// CHECK-NEXT:                 core::ptr::null_mut::<*mut i8>(),
// CHECK-NEXT:                 10i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:             slate_support::__slate_atol(
// CHECK-NEXT:                 ((leading.as_mut_ptr() as *const i8) as *const core::ffi::c_char)
// CHECK-NEXT:                     as *const i8,
// CHECK-NEXT:             ),
// CHECK-NEXT:             strtol(
// CHECK-NEXT:                 large.0.as_mut_ptr() as *const i8,
// CHECK-NEXT:                 core::ptr::null_mut::<*mut i8>(),
// CHECK-NEXT:                 10i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:             strtoul(
// CHECK-NEXT:                 empty.as_mut_ptr() as *const i8,
// CHECK-NEXT:                 core::ptr::null_mut::<*mut i8>(),
// CHECK-NEXT:                 10i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:             strtod(
// CHECK-NEXT:                 (flt.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:                 core::ptr::null_mut::<*mut i8>() as *mut *mut core::ffi::c_char,
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let raw: i64 = unsafe {
// CHECK-NEXT:         strtol(end_source.as_mut_ptr() as *const i8, core::ptr::addr_of_mut!(end), 10i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%ld %c\n".as_ptr(), raw, *end as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     0
// CHECK: {{^}}}
// SLATE-FILECHECK-END
