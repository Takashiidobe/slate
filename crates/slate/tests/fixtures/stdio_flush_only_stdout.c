#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <sys/stat.h>

static long on_disk(FILE *f) {
  struct stat info;
  return fstat(fileno(f), &info) == 0 ? (long)info.st_size : -1;
}

static size_t put(FILE *f, const char *text, size_t length) {
  size_t written;
  written = fwrite(text, 1, length, f);
  return written;
}

static void full_device(void) {
  FILE *f = fopen("/dev/full", "w");
  if (!f)
    return;
  size_t written = put(f, "abcd", 4);
  int flushed = fflush(f);
  printf("full %d %d\n", (int)written, flushed);
  fprintf(f, "%s", "abcd");
  flushed = fflush(f);
  printf("full %d\n", flushed);
  fclose(f);
}

static void full_buffer(void) {
  FILE *f = tmpfile();
  if (!f)
    return;
  setvbuf(f, NULL, _IOFBF, 4096);
  fwrite("a", 1, 1, f);
  fprintf(f, "%d", 1);
  fputs("b", f);
  fputc('c', f);
  putc('d', f);
  put(f, "ef", 2);
  printf("before %ld\n", on_disk(f));
  fflush(f);
  printf("after %ld\n", on_disk(f));
  fclose(f);
}

static void ordered(void) {
  printf("one\n");
  fputs("two\n", stdout);
  printf("three %d\n", 3);
  put(stdout, "four\n", 5);
  printf("five\n");
}

int main(void) {
  full_device();
  full_buffer();
  ordered();
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn tmpfile() -> *mut slate_support::FILE;
// CHECK-NEXT:     fn fflush([[ARG_0:arg[0-9]+]]: *mut slate_support::FILE) -> i32;
// CHECK-NEXT:     fn setvbuf(
// CHECK-NEXT:         [[ARG_0]]: *mut slate_support::FILE,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: *mut i8,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: i32,
// CHECK-NEXT:         [[ARG_3:arg[0-9]+]]: u64,
// CHECK-NEXT:     ) -> i32;
// CHECK-NEXT:     fn fwrite(
// CHECK-NEXT:         [[ARG_0]]: *const (),
// CHECK-NEXT:         [[ARG_1]]: u64,
// CHECK-NEXT:         [[ARG_2]]: u64,
// CHECK-NEXT:         [[ARG_3]]: *mut slate_support::FILE,
// CHECK-NEXT:     ) -> u64;
// CHECK-NEXT:     fn fileno([[ARG_0]]: *mut slate_support::FILE) -> i32;
// CHECK-NEXT:     fn fstat([[ARG_0]]: i32, [[ARG_1]]: *mut stat) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct stat {
// CHECK-NEXT:     st_dev: u64,
// CHECK-NEXT:     st_ino: u64,
// CHECK-NEXT:     st_nlink: u64,
// CHECK-NEXT:     st_mode: u32,
// CHECK-NEXT:     st_uid: u32,
// CHECK-NEXT:     st_gid: u32,
// CHECK-NEXT:     __pad0: i32,
// CHECK-NEXT:     st_rdev: u64,
// CHECK-NEXT:     st_size: i64,
// CHECK-NEXT:     st_blksize: i64,
// CHECK-NEXT:     st_blocks: i64,
// CHECK-NEXT:     st_atim: slate_support::timespec,
// CHECK-NEXT:     st_mtim: slate_support::timespec,
// CHECK-NEXT:     st_ctim: slate_support::timespec,
// CHECK-NEXT:     __glibc_reserved: [i64; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn on_disk(f: *mut slate_support::FILE) -> i64 {
// CHECK-NEXT:     let mut info: stat = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     if (unsafe { fstat(fileno(f), core::ptr::addr_of_mut!(info)) }) == 0 {
// CHECK-NEXT:         info.st_size as i64
// CHECK-NEXT:     } else {
// CHECK-NEXT:         -1
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn put(f: *mut slate_support::FILE, text: *const i8, length: u64) -> u64 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let written: u64 = unsafe { fwrite(text as *const (), 1u64, length, f) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     written
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn full_device() {
// CHECK-NEXT:     let f: *mut slate_support::FILE = unsafe {
// CHECK-NEXT:         slate_support::fopen(c"/dev/full".as_ptr(), c"w".as_ptr())
// CHECK-NEXT:     };
// CHECK-NEXT:     if f.is_null() {
// CHECK-NEXT:         return;
// CHECK-NEXT:     }
// CHECK-NEXT:     let written: u64 = put(f, c"abcd".as_ptr(), 4u64);
// CHECK-NEXT:     let mut flushed: i32 = unsafe { fflush(f) };
// CHECK-NEXT:     println!("full {} {}", written as i32, flushed);
// CHECK-NEXT:     unsafe { slate_support::fprintf(f, c"%s".as_ptr(), c"abcd".as_ptr() as *mut i8) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     flushed = unsafe { fflush(f) };
// CHECK-NEXT:     println!("full {}", flushed);
// CHECK-NEXT:     unsafe { slate_support::fclose(f) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn full_buffer() {
// CHECK-NEXT:     let f: *mut slate_support::FILE = unsafe { tmpfile() };
// CHECK-NEXT:     if f.is_null() {
// CHECK-NEXT:         return;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { setvbuf(f, core::ptr::null_mut::<i8>(), 0i32, 4096u64) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { fwrite(b"a\0".as_ptr() as *const (), 1u64, 1u64, f) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::fprintf(f, c"%d".as_ptr(), 1i32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::fputs(c"b".as_ptr(), f) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::fputc(b'c' as i32, f) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::putc(b'd' as i32, f) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     put(f, c"ef".as_ptr(), 2u64);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"before %ld\n".as_ptr(), on_disk(f)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe { fflush(f) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"after %ld\n".as_ptr(), on_disk(f)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe { slate_support::fclose(f) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn ordered() {
// CHECK-NEXT:     println!("one");
// CHECK-NEXT:     unsafe { slate_support::fputs(c"two\n".as_ptr(), slate_support::stdout()) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("three {}", 3i32);
// CHECK-NEXT:     put(slate_support::stdout(), c"four\n".as_ptr(), 5u64);
// CHECK-NEXT:     println!("five");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     full_device();
// CHECK-NEXT:     full_buffer();
// CHECK-NEXT:     ordered();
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
