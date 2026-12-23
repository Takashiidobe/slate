#include <stdio.h>

#define WARN(stream, code) fprintf(stream, "warn %d\n", code)

static int calls;

static int count(void) {
  calls++;
  fprintf(stderr, "count %d\n", calls);
  return calls;
}

static void usage(FILE *out) {
  fprintf(out, "usage\n");
}

static void set(int *value) {
  *value = 9;
}

static int replace(int *value) {
  set(value);
  return 1;
}

int main(void) {
  int      x = 5;
  unsigned u = 4294967295u;
  printf("out %d\n", x);
  fprintf(stderr, "err %d %u 100%%\n", u, x);
  fprintf(stderr, "{partial} ");
  fprintf(stdout, "stdout %04x\n", x);
  fputs("rest\n", stderr);
  fputs("no newline %d", stdout);
  fputs("\n", stdout);
  fprintf(stderr, "%d %d\n", count(), count() + 1);
  fprintf(stderr, "%d %d\n", x, replace(&x));
  fprintf(stderr, "%s stays C\n", "text");
  fputc('c', stderr);
  WARN(stderr, 3);
  WARN(stdout, 4);
  usage(stderr);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu i686-unknown-linux-gnu aarch64-unknown-linux-gnu armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WARN {
// CHECK-NEXT:     ($code:expr) => {
// CHECK-NEXT:         eprintln!("warn {}", $code);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! WARN__2 {
// CHECK-NEXT:     ($code:expr) => {
// CHECK-NEXT:         println!("warn {}", $code);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn count() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     eprintln!("count {}", unsafe { calls });
// CHECK-NEXT:     unsafe { calls }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn usage(out: *mut slate_support::FILE) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::fprintf(out, c"usage\n".as_ptr()) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn set(value: &mut i32) {
// CHECK-NEXT:     *value = 9;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn replace(value: &mut i32) -> i32 {
// CHECK-NEXT:     set(value);
// CHECK-NEXT:     1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut x: i32 = 5;
// CHECK-NEXT:     let u: u32 = 4294967295;
// CHECK-NEXT:     println!("out {}", x);
// CHECK-NEXT:     eprintln!("err {} {} 100%", u as i32, x as u32);
// CHECK-NEXT:     eprint!("{{[{][{]}}partial}} ");
// CHECK-NEXT:     println!("stdout {:04x}", x);
// CHECK-NEXT:     eprintln!("rest");
// CHECK-NEXT:     print!("no newline %d");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     println!();
// CHECK-NEXT:     eprintln!("{} {}", count(), count() + 1);
// CHECK-NEXT:     eprintln!("{} {}", { x }, replace(&mut x));
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::fprintf(
// CHECK-NEXT:             slate_support::stderr(),
// CHECK-NEXT:             c"%s stays C\n".as_ptr(),
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             c"text".as_ptr() as *mut i8,
// I686-UNKNOWN-LINUX-GNU-NEXT:             c"text".as_ptr() as *mut i8,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             c"text".as_ptr() as *mut u8,
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:             c"text".as_ptr() as *mut u8,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::fputc(b'c' as i32, slate_support::stderr()) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     WARN!(3i32);
// CHECK-NEXT:     WARN__2!(4i32);
// CHECK-NEXT:     usage(slate_support::stderr());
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
