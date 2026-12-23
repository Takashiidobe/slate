#include <stdio.h>

static char buffer[256];

static void buffer_stream(FILE *stream) {
  setvbuf(stream, buffer, _IOFBF, sizeof buffer);
}

int main(void) {
  buffer_stream(stderr);
  fprintf(stderr, "first %d\n", 1);
  fprintf(stderr, "%s\n", "second");
  fprintf(stderr, "third %d\n", 3);
  printf("out %d\n", 4);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu i686-unknown-linux-gnu aarch64-unknown-linux-gnu armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn setvbuf(
// CHECK-NEXT:         [[ARG_0:arg[0-9]+]]: *mut slate_support::FILE,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         [[ARG_1:arg[0-9]+]]: *mut i8,
// I686-UNKNOWN-LINUX-GNU-NEXT:         [[ARG_1:arg[0-9]+]]: *mut i8,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         [[ARG_1:arg[0-9]+]]: *mut u8,
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         [[ARG_1:arg[0-9]+]]: *mut u8,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: i32,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         [[ARG_3:arg[0-9]+]]: u64,
// I686-UNKNOWN-LINUX-GNU-NEXT:         [[ARG_3:arg[0-9]+]]: u32,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         [[ARG_3:arg[0-9]+]]: u64,
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         [[ARG_3:arg[0-9]+]]: u32,
// CHECK-NEXT:     ) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: #[repr(C, align(16))]
// X86_64-UNKNOWN-LINUX-GNU-NEXT: struct __SlateAlign16<T>(T);
// X86_64-UNKNOWN-LINUX-GNU-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// X86_64-UNKNOWN-LINUX-GNU-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: static mut buffer: __SlateAlign16<[i8; 256]> = __SlateAlign16(
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     unsafe { core::mem::zeroed() },
// X86_64-UNKNOWN-LINUX-GNU-NEXT: );
// I686-UNKNOWN-LINUX-GNU-NEXT: static mut buffer: [i8; 256] = unsafe { core::mem::zeroed() };
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: static mut buffer: [u8; 256] = unsafe { core::mem::zeroed() };
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: static mut buffer: [u8; 256] = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn buffer_stream(stream: *mut slate_support::FILE) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         setvbuf(
// CHECK-NEXT:             stream,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::ptr::addr_of_mut!(buffer.0) as *mut i8,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::ptr::addr_of_mut!(buffer) as *mut i8,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             core::ptr::addr_of_mut!(buffer) as *mut u8,
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:             core::ptr::addr_of_mut!(buffer) as *mut u8,
// CHECK-NEXT:             0,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<[i8; 256]>() as u64,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<[i8; 256]>() as u32,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<[u8; 256]>() as u64,
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:             core::mem::size_of::<[u8; 256]>() as u32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     buffer_stream(slate_support::stderr());
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::fprintf(slate_support::stderr(), c"first %d\n".as_ptr(), 1i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::fprintf(
// CHECK-NEXT:             slate_support::stderr(),
// CHECK-NEXT:             c"%s\n".as_ptr(),
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             c"second".as_ptr() as *mut i8,
// I686-UNKNOWN-LINUX-GNU-NEXT:             c"second".as_ptr() as *mut i8,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             c"second".as_ptr() as *mut u8,
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:             c"second".as_ptr() as *mut u8,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::fprintf(slate_support::stderr(), c"third %d\n".as_ptr(), 3i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("out {}", 4i32);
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
