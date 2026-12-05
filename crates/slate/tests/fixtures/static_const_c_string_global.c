#include <stdio.h>
#include <string.h>

static const char greeting[] = "hello";
static const char banner[] = "slate banner";
static const char utf8_only[] = "caf\xc3\xa9";
static const char hex[] = "0123456789abcdef";
static const char mixed[] = "mixed";
static const char compared[] = "compared";
static const char padded[8] = "pad";
static const char interior[] = "in\0side";
static const unsigned char unsigned_text[] = "bytes";
static char writable[] = "writable";
const char exported[] = "exported";
static const char sliced[] = "sliced";

static int show(const char *text) {
  return printf("[%s]\n", text);
}

static int second(const char *text) {
  return text[1];
}

static const char *pick(int which) {
  return which ? banner : greeting;
}

int main(void) {
  static const char local_static[] = "local static";
  puts(greeting);
  show(banner);
  show(local_static);
  printf("%zu %d %d\n", strlen(greeting), strcmp(greeting, "hello"), strncmp(banner, "slate", 5));
  printf("%zu\n", strlen(utf8_only));
  printf("%c %c\n", hex[11], mixed[0]);
  puts(mixed);
  printf("%d\n", compared == pick(0));
  puts(compared);
  puts(padded);
  puts(interior);
  puts((const char *)unsigned_text);
  writable[0] = 'W';
  puts(writable);
  puts(exported);
  puts(pick(1));
  printf("%c\n", second(sliced));
  puts(sliced);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static greeting: &core::ffi::CStr = c"hello";
// CHECK-EMPTY:
// CHECK-NEXT: static banner: &core::ffi::CStr = c"slate banner";
// CHECK-EMPTY:
// CHECK-NEXT: static utf8_only: &str = "caf\u{e9}";
// CHECK-EMPTY:
// CHECK-NEXT: static hex: __SlateAlign16<[i8; 17]> = __SlateAlign16(
// CHECK-NEXT:     slate_support::__slate_chars(b"0123456789abcdef\0"),
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mixed: [i8; 6] = slate_support::__slate_chars(b"mixed\0");
// CHECK-EMPTY:
// CHECK-NEXT: static compared: [i8; 9] = slate_support::__slate_chars(b"compared\0");
// CHECK-EMPTY:
// CHECK-NEXT: static padded: [i8; 8] = slate_support::__slate_chars(b"pad\0\0\0\0\0");
// CHECK-EMPTY:
// CHECK-NEXT: static interior: [i8; 8] = slate_support::__slate_chars(b"in\0side\0");
// CHECK-EMPTY:
// CHECK-NEXT: static unsigned_text: [u8; 6] = *b"bytes\0";
// CHECK-EMPTY:
// CHECK-NEXT: static mut writable: [i8; 9] = slate_support::__slate_chars(b"writable\0");
// CHECK-EMPTY:
// CHECK-NEXT: static exported: [i8; 9] = slate_support::__slate_chars(b"exported\0");
// CHECK-EMPTY:
// CHECK-NEXT: static sliced: [i8; 7] = slate_support::__slate_chars(b"sliced\0");
// CHECK-EMPTY:
// CHECK-NEXT: fn show(text: *const i8) -> i32 {
// CHECK-NEXT:     unsafe { slate_support::printf(c"[%s]\n".as_ptr(), text) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn second(text: &[i8]) -> i32 {
// CHECK-NEXT:     text[1] as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick(which: i32) -> *const i8 {
// CHECK-NEXT:     if which != 0 { banner.as_ptr() } else { greeting.as_ptr() }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     unsafe { slate_support::puts(greeting.as_ptr()) };
// CHECK-NEXT:     show(banner.as_ptr());
// CHECK-NEXT:     show(local_static.as_ptr());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%zu %d %d\n".as_ptr(),
// CHECK-NEXT:             greeting.count_bytes() as u64,
// CHECK-NEXT:             greeting.cmp(c"hello") as i32,
// CHECK-NEXT:             banner.to_bytes().iter().take(5usize).cmp(b"slate".iter().take(5usize))
// CHECK-NEXT:                 as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { slate_support::printf(c"%zu\n".as_ptr(), utf8_only.len() as u64) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%c %c\n".as_ptr(), hex.0[11] as i32, mixed[0] as i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { slate_support::puts(core::ptr::addr_of!(mixed) as *const i8) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d\n".as_ptr(),
// CHECK-NEXT:             ((core::ptr::addr_of!(compared) as *const i8) == pick(0i32)) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { slate_support::puts(core::ptr::addr_of!(compared) as *const i8) };
// CHECK-NEXT:     unsafe { slate_support::puts(core::ptr::addr_of!(padded) as *const i8) };
// CHECK-NEXT:     unsafe { slate_support::puts(core::ptr::addr_of!(interior) as *const i8) };
// CHECK-NEXT:     unsafe { slate_support::puts(core::ptr::addr_of!(unsigned_text) as *const i8) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         writable[0] = b'W' as i8;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { slate_support::puts(core::ptr::addr_of_mut!(writable) as *const i8) };
// CHECK-NEXT:     unsafe { slate_support::puts(core::ptr::addr_of!(exported) as *const i8) };
// CHECK-NEXT:     unsafe { slate_support::puts(pick(1i32)) };
// CHECK-NEXT:     unsafe { slate_support::printf(c"%c\n".as_ptr(), second(sliced.as_slice())) };
// CHECK-NEXT:     unsafe { slate_support::puts(core::ptr::addr_of!(sliced) as *const i8) };
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static local_static: &core::ffi::CStr = c"local static";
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
