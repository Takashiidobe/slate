#include <stdio.h>
#include <string.h>

#define VERSION "1.2"
#define LOG(text) printf("log %s\n", text)
#define YESNO(x) ((x) ? "yes" : "no")

static const char program[] = "slate";
static const char shared[]  = "shared";

static int calls;

static const char *kept;

static int flip(void) {
  calls++;
  return calls & 1;
}

static const char *name_of(int kind) {
  return kind ? "one" : "zero";
}

static void constants(void) {
  printf("%s %c %c%d\n", "tag", 'A', '{', 7);
  printf("%s", "tail\n");
  printf("version %s%c", VERSION, '\n');
  printf("%s|%s\n", "{braces} %d", "h\u00e9llo");
  printf("%s|%c|\n", "cut\0here", '\0');
  printf("%s", "");
  printf("");
  printf("[%5s|%-5s|%5s]\n", "hi", "hi", "longer");
  printf("[%.1s|%6.1s|%-6.3s|%.9s|%.0s|%.s]\n", "hi", "hi", "hello", "hi", "hi", "hi");
  printf("[%3c|%-3c]\n", 'x', 'y');
  printf("[%8s]\n", "");
  fprintf(stderr, "error: %s\n", "bad");
}

static void choices(int x) {
  printf("%s\n", x ? "yes" : "no");
  printf("%s %c\n", x > 3 ? "big" : x ? "small" : "none", x ? 'Y' : 'N');
  printf("[%5s|%-5s|%.2s]\n", x ? "yes" : "no", x ? "yes" : "no", x ? "yes" : "no");
  printf("%s %s %d\n", flip() ? "odd" : "even", flip() ? "odd" : "even", calls);
  printf("%d %s\n", x, YESNO(x));
}

static void named(void) {
  const char *only_printed = "local";
  const char *passed       = "passed";
  const char *measured     = "measured";
  printf("%s %s %s\n", only_printed, passed, program);
  printf("[%7s|%-7.2s]\n", only_printed, only_printed);
  puts(passed);
  printf("%s %d\n", measured, (int)strlen(measured));
  printf("%s\n", shared);
  puts(shared);
  printf("%s\n", calls ? only_printed : program);
  const char *escapes = "escapes";
  kept                = escapes;
  printf("%s %5s\n", escapes, escapes);
  puts(escapes);
}

static void jumps(int x) {
  if (x > 1) goto end;
  const char *skipped = "skipped";
  printf("%s\n", skipped);
  switch (x) {
    const char *in_switch;
  case 1:
    in_switch = "in switch";
    printf("%s\n", in_switch);
    break;
  default:;
    const char *in_default = "in default";
    printf("%s %d\n", in_default, (int)strlen(in_default));
  }
  for (int i = 0; i < 2; i++) {
    const char *in_loop = "in loop";
    if (i) goto again;
    printf("%s\n", in_loop);
  again:
    puts(in_loop);
  }
end:
  puts("end");
}

static void stays_c(int argc, char *text) {
  char        buffer[] = "buffer";
  const char *changed  = "first";
  char        letter   = 'l';
  printf("%s\n", changed);
  changed = "second";
  printf("%s\n", changed);
  printf("%s %s\n", buffer, text);
  printf("%s\n", name_of(argc));
  printf("%c%c\n", letter, 'c');
  printf("%c\n", 200);
  printf("%s\n", "latin \xe9");
  printf("[%8s]\n", "h\u00e9");
  printf("%.2s\n", "h\u00e9");
  LOG("macro");
  LOG("argument");
}

int main(int argc, char **argv) {
  constants();
  choices(argc);
  choices(argc - 1);
  named();
  jumps(argc);
  jumps(argc - 1);
  jumps(argc + 1);
  puts(kept);
  stays_c(argc, "text");
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu i686-unknown-linux-gnu aarch64-unknown-linux-gnu armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! LOG {
// CHECK-NEXT:     ($text:expr) => {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"log %s\n".as_ptr(), $text) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static program: &str = "slate";
// CHECK-EMPTY:
// CHECK-NEXT: static shared: &str = "shared";
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: static mut kept: *const i8 = unsafe { core::mem::zeroed() };
// I686-UNKNOWN-LINUX-GNU-NEXT: static mut kept: *const i8 = unsafe { core::mem::zeroed() };
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: static mut kept: *const u8 = unsafe { core::mem::zeroed() };
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: static mut kept: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::strlen;
// CHECK-EMPTY:
// CHECK-NEXT: fn flip() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     (unsafe { calls }) & 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: fn name_of(kind: i32) -> *const i8 {
// I686-UNKNOWN-LINUX-GNU-NEXT: fn name_of(kind: i32) -> *const i8 {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     (if kind != 0 { c"one".as_ptr() as *mut i8 } else { c"zero".as_ptr() as *mut i8 })
// I686-UNKNOWN-LINUX-GNU-NEXT:     (if kind != 0 { c"one".as_ptr() as *mut i8 } else { c"zero".as_ptr() as *mut i8 })
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         as *const i8
// I686-UNKNOWN-LINUX-GNU-NEXT:         as *const i8
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: fn name_of(kind: i32) -> *const u8 {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     (if kind != 0 { c"one".as_ptr() as *mut u8 } else { c"zero".as_ptr() as *mut u8 })
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         as *const u8
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: fn name_of(kind: i32) -> *const u8 {
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     (if kind != 0 { c"one".as_ptr() as *mut u8 } else { c"zero".as_ptr() as *mut u8 })
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         as *const u8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn constants() {
// CHECK-NEXT:     println!("tag A {{[{][{]}}{}", 7i32);
// CHECK-NEXT:     println!("tail");
// CHECK-NEXT:     println!("version 1.2");
// CHECK-NEXT:     println!("{{[{][{]}}braces}} %d|h\u{e9}llo");
// CHECK-NEXT:     println!("cut|\u{0}|");
// CHECK-NEXT:     print!("");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     print!("");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     println!("[{:>5}|{:<5}|longer]", "hi", "hi");
// CHECK-NEXT:     println!("[h|{:>6}|{:<6}|hi||]", "h", "hel");
// CHECK-NEXT:     println!("[{:>3}|{:<3}]", "x", "y");
// CHECK-NEXT:     println!("[{:>8}]", "");
// CHECK-NEXT:     eprintln!("error: bad");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn choices(x: i32) {
// CHECK-NEXT:     println!("{}", if x != 0 { "yes" } else { "no" });
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         if x > 3 { "big" } else if x != 0 { "small" } else { "none" },
// CHECK-NEXT:         if x != 0 { "Y" } else { "N" }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "[{:>5}|{:<5}|{:.2}]",
// CHECK-NEXT:         if x != 0 { "yes" } else { "no" },
// CHECK-NEXT:         if x != 0 { "yes" } else { "no" },
// CHECK-NEXT:         if x != 0 { "yes" } else { "no" }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         if flip() != 0 { "odd" } else { "even" },
// CHECK-NEXT:         if flip() != 0 { "odd" } else { "even" },
// CHECK-NEXT:         unsafe { calls }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{} {}", x, if x != 0 { "yes" } else { "no" });
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn named() {
// CHECK-NEXT:     let only_printed: &str = "local";
// CHECK-NEXT:     let passed: &str = "passed";
// CHECK-NEXT:     let measured: &str = "measured";
// CHECK-NEXT:     println!("{} {} {}", only_printed, passed, program);
// CHECK-NEXT:     println!("[{:>7}|{:<7.2}]", only_printed, only_printed);
// CHECK-NEXT:     println!("{}", passed);
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     println!("{} {}", measured, (measured.len() as u64) as i32);
// I686-UNKNOWN-LINUX-GNU-NEXT:     println!("{} {}", measured, (measured.len() as u32) as i32);
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     println!("{} {}", measured, (measured.len() as u64) as i32);
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     println!("{} {}", measured, (measured.len() as u32) as i32);
// CHECK-NEXT:     println!("{}", shared);
// CHECK-NEXT:     println!("{}", shared);
// CHECK-NEXT:     println!("{}", if (unsafe { calls }) != 0 { only_printed } else { program });
// CHECK-NEXT:     let escapes: &core::ffi::CStr = c"escapes";
// CHECK-NEXT:     unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         kept = escapes.as_ptr() as *const i8;
// I686-UNKNOWN-LINUX-GNU-NEXT:         kept = escapes.as_ptr() as *const i8;
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         kept = escapes.as_ptr() as *const u8;
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         kept = escapes.as_ptr() as *const u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("{} {:>5}", escapes.to_str().unwrap(), escapes.to_str().unwrap());
// CHECK-NEXT:     println!("{}", escapes.to_str().unwrap());
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn jumps(x: i32) {
// CHECK-NEXT:     if !(x > 1) {
// CHECK-NEXT:         let skipped: &str = "skipped";
// CHECK-NEXT:         println!("{}", skipped);
// CHECK-NEXT:         if x == 1 {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             let in_switch: *const i8 = c"in switch".as_ptr();
// I686-UNKNOWN-LINUX-GNU-NEXT:             let in_switch: *const i8 = c"in switch".as_ptr();
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             let in_switch: *const u8 = c"in switch".as_ptr();
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:             let in_switch: *const u8 = c"in switch".as_ptr();
// CHECK-NEXT:             let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:             unsafe { slate_support::printf(c"%s\n".as_ptr(), in_switch) };
// CHECK-NEXT:             slate_support::__slate_flush_stdout();
// CHECK-NEXT:         } else {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             let in_default: *const i8 = c"in default".as_ptr();
// I686-UNKNOWN-LINUX-GNU-NEXT:             let in_default: *const i8 = c"in default".as_ptr();
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             let in_default: *const u8 = c"in default".as_ptr();
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:             let in_default: *const u8 = c"in default".as_ptr();
// CHECK-NEXT:             println!(
// CHECK-NEXT:                 "{} {}",
// CHECK-NEXT:                 "in default",
// X86_64-UNKNOWN-LINUX-GNU-NEXT:                 unsafe { (strlen(in_default as *const core::ffi::c_char) as u64) as i32 }
// I686-UNKNOWN-LINUX-GNU-NEXT:                 unsafe { (strlen(in_default as *const core::ffi::c_char) as u32) as i32 }
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:                 unsafe { (strlen(in_default as *const core::ffi::c_char) as u64) as i32 }
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:                 unsafe { (strlen(in_default as *const core::ffi::c_char) as u32) as i32 }
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         for i in 0i32..2i32 {
// CHECK-NEXT:             let in_loop: &str = "in loop";
// CHECK-NEXT:             if i == 0 {
// CHECK-NEXT:                 println!("{}", in_loop);
// CHECK-NEXT:             }
// CHECK-NEXT:             println!("{}", in_loop);
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("end");
// CHECK-NEXT: }
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: fn stays_c(argc: i32, text: *mut i8) {
// I686-UNKNOWN-LINUX-GNU-NEXT: fn stays_c(argc: i32, text: *mut i8) {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let mut buffer: [i8; 7] = slate_support::__slate_chars(b"buffer\0");
// I686-UNKNOWN-LINUX-GNU-NEXT:     let mut buffer: [i8; 7] = slate_support::__slate_chars(b"buffer\0");
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let mut changed: *const i8 = c"first".as_ptr();
// I686-UNKNOWN-LINUX-GNU-NEXT:     let mut changed: *const i8 = c"first".as_ptr();
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let letter: i8 = b'l' as i8;
// I686-UNKNOWN-LINUX-GNU-NEXT:     let letter: i8 = b'l' as i8;
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: fn stays_c(argc: i32, text: *mut u8) {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let mut buffer: [u8; 7] = *b"buffer\0";
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let mut changed: *const u8 = c"first".as_ptr();
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let letter: u8 = b'l';
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: fn stays_c(argc: i32, text: *mut u8) {
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     let mut buffer: [u8; 7] = *b"buffer\0";
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     let mut changed: *const u8 = c"first".as_ptr();
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     let letter: u8 = b'l';
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s\n".as_ptr(), changed) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     changed = c"second".as_ptr();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s\n".as_ptr(), changed) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s %s\n".as_ptr(), buffer.as_mut_ptr(), text) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s\n".as_ptr(), name_of(argc)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%c%c\n".as_ptr(), letter as i32, b'c' as i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%c\n".as_ptr(), 200i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         slate_support::printf(c"%s\n".as_ptr(), c"latin \xe9".as_ptr() as *mut i8)
// I686-UNKNOWN-LINUX-GNU-NEXT:         slate_support::printf(c"%s\n".as_ptr(), c"latin \xe9".as_ptr() as *mut i8)
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         slate_support::printf(c"%s\n".as_ptr(), c"latin \xe9".as_ptr() as *mut u8)
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         slate_support::printf(c"%s\n".as_ptr(), c"latin \xe9".as_ptr() as *mut u8)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         slate_support::printf(c"[%8s]\n".as_ptr(), c"h\xc3\xa9".as_ptr() as *mut i8)
// I686-UNKNOWN-LINUX-GNU-NEXT:         slate_support::printf(c"[%8s]\n".as_ptr(), c"h\xc3\xa9".as_ptr() as *mut i8)
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         slate_support::printf(c"[%8s]\n".as_ptr(), c"h\xc3\xa9".as_ptr() as *mut u8)
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         slate_support::printf(c"[%8s]\n".as_ptr(), c"h\xc3\xa9".as_ptr() as *mut u8)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         slate_support::printf(c"%.2s\n".as_ptr(), c"h\xc3\xa9".as_ptr() as *mut i8)
// I686-UNKNOWN-LINUX-GNU-NEXT:         slate_support::printf(c"%.2s\n".as_ptr(), c"h\xc3\xa9".as_ptr() as *mut i8)
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         slate_support::printf(c"%.2s\n".as_ptr(), c"h\xc3\xa9".as_ptr() as *mut u8)
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         slate_support::printf(c"%.2s\n".as_ptr(), c"h\xc3\xa9".as_ptr() as *mut u8)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     LOG!(c"macro".as_ptr() as *mut i8);
// I686-UNKNOWN-LINUX-GNU-NEXT:     LOG!(c"macro".as_ptr() as *mut i8);
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     LOG!(c"argument".as_ptr() as *mut i8);
// I686-UNKNOWN-LINUX-GNU-NEXT:     LOG!(c"argument".as_ptr() as *mut i8);
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     LOG!(c"macro".as_ptr() as *mut u8);
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     LOG!(c"argument".as_ptr() as *mut u8);
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     LOG!(c"macro".as_ptr() as *mut u8);
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     LOG!(c"argument".as_ptr() as *mut u8);
// CHECK-NEXT: }
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// I686-UNKNOWN-LINUX-GNU-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     constants();
// CHECK-NEXT:     choices(argc);
// CHECK-NEXT:     choices(argc - 1);
// CHECK-NEXT:     named();
// CHECK-NEXT:     jumps(argc);
// CHECK-NEXT:     jumps(argc - 1);
// CHECK-NEXT:     jumps(argc + 1);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::puts(kept) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     stays_c(argc, c"text".as_ptr() as *mut i8);
// I686-UNKNOWN-LINUX-GNU-NEXT:     stays_c(argc, c"text".as_ptr() as *mut i8);
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     stays_c(argc, c"text".as_ptr() as *mut u8);
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     stays_c(argc, c"text".as_ptr() as *mut u8);
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main(argc as _, argv as _) }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
