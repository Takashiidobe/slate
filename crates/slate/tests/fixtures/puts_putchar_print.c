#include <stdio.h>

#define NEWLINE '\n'
#define PUT(c) putchar(c)
#define SAY(text) puts(text)
#define RULE() puts("----")

static const char message[] = "named array";

int main(void) {
  int c = 'q';
  puts("text");
  puts("");
  puts("{braces} 100% \"quoted\" \\");
  puts("two\nlines\n");
  puts("h\u00e9llo");
  (void)puts("void");
  putchar('a');
  putchar('{');
  putchar('%');
  putchar(NEWLINE);
  putchar('\0');
  putchar('\t');
  (void)putchar('v');
  putchar(256 + 'A');
  putchar('\n');
  RULE();
  if (c) puts("then");
  else putchar('e');

  puts("not utf-8 \xff");
  puts("cut\0here");
  puts(message);
  puts(c ? "yes" : "no");
  putchar(c);
  putchar(200);
  putchar(-1);
  putchar(NEWLINE);
  PUT('x');
  PUT('\n');
  SAY("one");
  SAY("two");
  int result = puts("used");
  int last   = putchar('z');
  putchar('\n');
  return result < 0 || last != 'z';
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu i686-unknown-linux-gnu aarch64-unknown-linux-gnu armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! PUT {
// CHECK-NEXT:     ($c:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::putchar($c) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RULE {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         println!("----");
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SAY {
// CHECK-NEXT:     ($text:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::puts(($text) as *const i8) };
// I686-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::puts(($text) as *const i8) };
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::puts(($text) as *const u8) };
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         unsafe { slate_support::puts(($text) as *const u8) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static message: &core::ffi::CStr = c"named array";
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let c: i32 = b'q' as i32;
// CHECK-NEXT:     println!("text");
// CHECK-NEXT:     println!();
// CHECK-NEXT:     println!("{{[{][{]}}braces}} 100% \"quoted\" \\");
// CHECK-NEXT:     println!("two\nlines\n");
// CHECK-NEXT:     println!("h\u{e9}llo");
// CHECK-NEXT:     println!("void");
// CHECK-NEXT:     print!("a");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     print!("{{[{][{]}}");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     print!("%");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     println!();
// CHECK-NEXT:     print!("\u{0}");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     print!("\t");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     print!("v");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     print!("A");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     println!();
// CHECK-NEXT:     RULE!();
// CHECK-NEXT:     if c != 0 {
// CHECK-NEXT:         println!("then");
// CHECK-NEXT:     } else {
// CHECK-NEXT:         print!("e");
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::puts(c"not utf-8 \xff".as_ptr()) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     unsafe { slate_support::puts(b"cut\0here\0".as_ptr() as *const i8) };
// I686-UNKNOWN-LINUX-GNU-NEXT:     unsafe { slate_support::puts(b"cut\0here\0".as_ptr() as *const i8) };
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     unsafe { slate_support::puts(b"cut\0here\0".as_ptr() as *const u8) };
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     unsafe { slate_support::puts(b"cut\0here\0".as_ptr() as *const u8) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::puts(message.as_ptr()) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::puts(
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             (if c != 0 { c"yes".as_ptr() as *mut i8 } else { c"no".as_ptr() as *mut i8 })
// I686-UNKNOWN-LINUX-GNU-NEXT:             (if c != 0 { c"yes".as_ptr() as *mut i8 } else { c"no".as_ptr() as *mut i8 })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 as *const i8,
// I686-UNKNOWN-LINUX-GNU-NEXT:                 as *const i8,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             (if c != 0 { c"yes".as_ptr() as *mut u8 } else { c"no".as_ptr() as *mut u8 })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 as *const u8,
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:             (if c != 0 { c"yes".as_ptr() as *mut u8 } else { c"no".as_ptr() as *mut u8 })
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:                 as *const u8,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::putchar(c) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::putchar(200i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::putchar(-1i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!();
// CHECK-NEXT:     PUT!(b'x' as i32);
// CHECK-NEXT:     PUT!(b'\n' as i32);
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     SAY!(c"one".as_ptr() as *mut i8);
// I686-UNKNOWN-LINUX-GNU-NEXT:     SAY!(c"one".as_ptr() as *mut i8);
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     SAY!(c"two".as_ptr() as *mut i8);
// I686-UNKNOWN-LINUX-GNU-NEXT:     SAY!(c"two".as_ptr() as *mut i8);
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     SAY!(c"one".as_ptr() as *mut u8);
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     SAY!(c"two".as_ptr() as *mut u8);
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     SAY!(c"one".as_ptr() as *mut u8);
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     SAY!(c"two".as_ptr() as *mut u8);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let result: i32 = unsafe { slate_support::puts(c"used".as_ptr()) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let last: i32 = unsafe { slate_support::putchar(b'z' as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!();
// CHECK-NEXT:     (result < 0 || last != (b'z' as i32)) as i32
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
