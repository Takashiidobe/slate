#include <stdio.h>
#include <string.h>

const char copyright[] = " inflate 1.3.1 Copyright 1995-2024 Mark Adler ";
static const unsigned char tag[4] = "\x01\xfe\"";
static signed char truncated[3] = "abc";
static char table[2][4] = {"ab", "cde"};

static int local(int i) {
  char padded[8] = "tab\t\\";
  padded[i] = 'X';
  return padded[0] + padded[i] + padded[4] + (int)strlen(padded);
}

int main(void) {
  printf("%s %d\n", copyright, (int)sizeof copyright);
  printf("%d %d %d %d\n", tag[0], tag[1], tag[2], tag[3]);
  printf("%c%c%c\n", truncated[0], truncated[1], truncated[2]);
  printf("%s %s\n", table[0], table[1]);
  printf("%d\n", local(1));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: #[repr(C, align(16))]
// X86_64-UNKNOWN-LINUX-GNU-NEXT: struct __SlateAlign16<T>(T);
// X86_64-UNKNOWN-LINUX-GNU-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// X86_64-UNKNOWN-LINUX-GNU-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: static copyright: __SlateAlign16<[i8; 47]> = __SlateAlign16(
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     slate_support::__slate_chars(b" inflate 1.3.1 Copyright 1995-2024 Mark Adler \0"),
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: static copyright: [u8; 47] = slate_support::__slate_chars(
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     b" inflate 1.3.1 Copyright 1995-2024 Mark Adler \0",
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static tag: [u8; 4] = slate_support::__slate_chars(b"\x01\xfe\"\0");
// CHECK-EMPTY:
// CHECK-NEXT: static mut truncated: [i8; 3] = slate_support::__slate_chars(b"abc");
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: static mut table: {{\[\[}}i8; 4]; 2] = [
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: static mut table: {{\[\[}}u8; 4]; 2] = [
// CHECK-NEXT:     slate_support::__slate_chars(b"ab\0\0"),
// CHECK-NEXT:     slate_support::__slate_chars(b"cde\0"),
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::strlen;
// CHECK-EMPTY:
// CHECK-NEXT: fn local(i: i32) -> i32 {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let mut padded: [i8; 8] = slate_support::__slate_chars(b"tab\t\\\0\0\0");
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     padded[i as usize] = b'X' as i8;
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let mut padded: [u8; 8] = slate_support::__slate_chars(b"tab\t\\\0\0\0");
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     padded[i as usize] = b'X';
// CHECK-NEXT:     (padded[0] as i32) + (padded[i as usize] as i32) + (padded[4] as i32)
// CHECK-NEXT:         + unsafe {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             (strlen((padded.as_mut_ptr() as *const i8) as *const core::ffi::c_char)
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             (strlen((padded.as_mut_ptr() as *const u8) as *const core::ffi::c_char)
// CHECK-NEXT:                 as u64) as i32
// CHECK-NEXT:         }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %d\n".as_ptr(),
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::ptr::addr_of!(copyright.0) as *const i8,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<[i8; 47]>() as i32,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             core::ptr::addr_of!(copyright) as *const u8,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             core::mem::size_of::<[u8; 47]>() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("{} {} {} {}", tag[0] as i32, tag[1] as i32, tag[2] as i32, tag[3] as i32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%c%c%c\n".as_ptr(),
// CHECK-NEXT:             truncated[0] as i32,
// CHECK-NEXT:             truncated[1] as i32,
// CHECK-NEXT:             truncated[2] as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %s\n".as_ptr(),
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::ptr::addr_of_mut!(table[0]) as *mut i8,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::ptr::addr_of_mut!(table[1]) as *mut i8,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             core::ptr::addr_of_mut!(table[0]) as *mut u8,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             core::ptr::addr_of_mut!(table[1]) as *mut u8,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("{}", local(1i32));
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
