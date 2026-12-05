#include <stdio.h>
#include <string.h>

int main(void) {
  char          alpha[]     = "abc";
  char          beta[]      = "abd";
  unsigned char bytes_a[]   = "\xff\x01";
  unsigned char bytes_b[]   = "\xff\x02";
  char          hay[]       = "abacad";
  char          sub[]       = "aca";
  char          empty[]     = "";
  char          set[]       = "cx";
  char          prefix[]    = "ab";
  char          reject[]    = "cd";
  char          utf8[]      = "hé";
  int           second_byte = 0xa9;

  printf("%zu %d %d %d %d\n", strlen(alpha), strcmp(alpha, alpha) == 0,
         strcmp(alpha, beta) < 0, strncmp(alpha, beta, 2) == 0,
         memcmp(bytes_a, bytes_b, 1) == 0);
  char *first = strchr(hay, 'a');
  char *last  = strrchr(hay, 'a');
  printf("%c %c %d %d %d %d %zu %zu\n", *first, *last, last == first + 4,
         strstr(hay, sub) != 0, strstr(hay, empty) != 0, strpbrk(hay, set) == 0,
         strspn(hay, prefix), strcspn(hay, reject));
  printf("%d %d\n", strchr(hay, 0) != 0, strchr(hay, 'z') == 0);
  printf("%d\n", strchr(utf8, second_byte) != 0);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::strchr;
// CHECK-NEXT: use slate_support::strrchr;
// CHECK-NEXT: use slate_support::strcspn;
// CHECK-NEXT: use slate_support::strspn;
// CHECK-NEXT: use slate_support::strpbrk;
// CHECK-NEXT: use slate_support::strstr;
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut alpha: [i8; 4] = slate_support::__slate_chars(b"abc\0");
// CHECK-NEXT:     let mut beta: [i8; 4] = slate_support::__slate_chars(b"abd\0");
// CHECK-NEXT:     let mut bytes_a: [u8; 3] = slate_support::__slate_chars(b"\xff\x01\0");
// CHECK-NEXT:     let mut bytes_b: [u8; 3] = slate_support::__slate_chars(b"\xff\x02\0");
// CHECK-NEXT:     let mut hay: [i8; 7] = slate_support::__slate_chars(b"abacad\0");
// CHECK-NEXT:     let mut sub: [i8; 4] = slate_support::__slate_chars(b"aca\0");
// CHECK-NEXT:     let mut empty: [i8; 1] = slate_support::__slate_chars(b"\0");
// CHECK-NEXT:     let mut set: [i8; 3] = slate_support::__slate_chars(b"cx\0");
// CHECK-NEXT:     let mut prefix: [i8; 3] = slate_support::__slate_chars(b"ab\0");
// CHECK-NEXT:     let mut reject: [i8; 3] = slate_support::__slate_chars(b"cd\0");
// CHECK-NEXT:     let mut utf8: [i8; 4] = slate_support::__slate_chars(b"h\xc3\xa9\0");
// CHECK-NEXT:     let second_byte: i32 = 0xa9;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%zu %d %d %d %d\n".as_ptr(),
// CHECK-NEXT:             slate_support::__slate_c_str(&alpha).count_bytes() as u64,
// CHECK-NEXT:             (slate_support::__slate_c_str(&alpha)
// CHECK-NEXT:                 == slate_support::__slate_c_str(&alpha)) as i32,
// CHECK-NEXT:             (slate_support::__slate_c_str(&alpha) < slate_support::__slate_c_str(&beta))
// CHECK-NEXT:                 as i32,
// CHECK-NEXT:             slate_support::__slate_c_str(&alpha)
// CHECK-NEXT:                 .to_bytes()
// CHECK-NEXT:                 .iter()
// CHECK-NEXT:                 .take(2usize)
// CHECK-NEXT:                 .eq(slate_support::__slate_c_str(&beta).to_bytes().iter().take(2usize))
// CHECK-NEXT:                 as i32,
// CHECK-NEXT:             ((bytes_a[0usize..1usize].cmp(&bytes_b[0usize..1usize]) as i32) == 0) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let first: *mut i8 = unsafe {
// CHECK-NEXT:         strchr(
// CHECK-NEXT:             (hay.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:             (b'a' as i32) as i32,
// CHECK-NEXT:         ) as *mut i8
// CHECK-NEXT:     };
// CHECK-NEXT:     let last: *mut i8 = unsafe {
// CHECK-NEXT:         strrchr(
// CHECK-NEXT:             (hay.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:             (b'a' as i32) as i32,
// CHECK-NEXT:         ) as *mut i8
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%c %c %d %d %d %d %zu %zu\n".as_ptr(),
// CHECK-NEXT:             *first as i32,
// CHECK-NEXT:             *last as i32,
// CHECK-NEXT:             (last == first.add(4)) as i32,
// CHECK-NEXT:             !(strstr(
// CHECK-NEXT:                     (hay.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:                     (sub.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:                 ) as *mut i8)
// CHECK-NEXT:                 .is_null() as i32,
// CHECK-NEXT:             !(strstr(
// CHECK-NEXT:                     (hay.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:                     (empty.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:                 ) as *mut i8)
// CHECK-NEXT:                 .is_null() as i32,
// CHECK-NEXT:             (strpbrk(
// CHECK-NEXT:                     (hay.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:                     (set.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:                 ) as *mut i8)
// CHECK-NEXT:                 .is_null() as i32,
// CHECK-NEXT:             strspn(
// CHECK-NEXT:                 (hay.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:                 (prefix.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:             ) as u64,
// CHECK-NEXT:             strcspn(
// CHECK-NEXT:                 (hay.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:                 (reject.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:             ) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let __slate_printf_arg0 = !unsafe {
// CHECK-NEXT:         (strchr((hay.as_mut_ptr() as *const i8) as *const core::ffi::c_char, 0i32 as i32)
// CHECK-NEXT:                 as *mut i8)
// CHECK-NEXT:             .is_null()
// CHECK-NEXT:     } as i32;
// CHECK-NEXT:     let __slate_printf_arg1 = unsafe {
// CHECK-NEXT:         (strchr(
// CHECK-NEXT:                 (hay.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:                 (b'z' as i32) as i32,
// CHECK-NEXT:             ) as *mut i8)
// CHECK-NEXT:             .is_null() as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     println!("{} {}", __slate_printf_arg0, __slate_printf_arg1);
// CHECK-NEXT:     let __slate_printf_arg0 = !unsafe {
// CHECK-NEXT:         (strchr(
// CHECK-NEXT:                 (utf8.as_mut_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:                 second_byte as i32,
// CHECK-NEXT:             ) as *mut i8)
// CHECK-NEXT:             .is_null()
// CHECK-NEXT:     } as i32;
// CHECK-NEXT:     println!("{}", __slate_printf_arg0);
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
