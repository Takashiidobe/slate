#include <stdio.h>
#include <sys/stat.h>

int main(void) {
  struct stat info   = {0};
  int         result = stat("/dev/null", &info);
  printf("%d %lld\n", result, (long long)info.st_size);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn stat([[ARG_0:arg[0-9]+]]: *const i8, [[ARG_1:arg[0-9]+]]: *mut stat) -> i32;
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
// CHECK-NEXT:     st_atime: i64,
// CHECK-NEXT:     st_atimensec: u64,
// CHECK-NEXT:     st_mtime: i64,
// CHECK-NEXT:     st_mtimensec: u64,
// CHECK-NEXT:     st_ctime: i64,
// CHECK-NEXT:     st_ctimensec: u64,
// CHECK-NEXT:     __glibc_reserved: [i64; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl stat {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         st_dev: 0u64,
// CHECK-NEXT:         st_ino: 0u64,
// CHECK-NEXT:         st_nlink: 0u64,
// CHECK-NEXT:         st_mode: 0u32,
// CHECK-NEXT:         st_uid: 0u32,
// CHECK-NEXT:         st_gid: 0u32,
// CHECK-NEXT:         __pad0: 0i32,
// CHECK-NEXT:         st_rdev: 0u64,
// CHECK-NEXT:         st_size: 0i64,
// CHECK-NEXT:         st_blksize: 0i64,
// CHECK-NEXT:         st_blocks: 0i64,
// CHECK-NEXT:         st_atime: 0i64,
// CHECK-NEXT:         st_atimensec: 0u64,
// CHECK-NEXT:         st_mtime: 0i64,
// CHECK-NEXT:         st_mtimensec: 0u64,
// CHECK-NEXT:         st_ctime: 0i64,
// CHECK-NEXT:         st_ctimensec: 0u64,
// CHECK-NEXT:         __glibc_reserved: [0i64; 3],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut info: stat = stat { st_dev: 0, ..stat::ZERO };
// CHECK-NEXT:     let result: i32 = unsafe {
// CHECK-NEXT:         stat(c"/dev/null".as_ptr(), core::ptr::addr_of_mut!(info))
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %lld\n".as_ptr(), result, info.st_size as i64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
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
