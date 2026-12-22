#include <stdio.h>
#include <dirent.h>

unsigned long entry_size(struct dirent *entry) { return sizeof(*entry); }
char *entry_name(struct dirent *entry) { return entry->d_name; }

int main(void) {
  struct dirent entry = {0};
  entry.d_name[0] = 'D';
  entry.d_name[1] = 'R';
  printf("%lu %s\n", entry_size(&entry), entry_name(&entry));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-apple-darwin aarch64-apple-darwin
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: #[repr(C)]
// X86_64-APPLE-DARWIN-NEXT: #[derive(Clone, Copy)]
// X86_64-APPLE-DARWIN-NEXT: struct dirent {
// X86_64-APPLE-DARWIN-NEXT:     d_ino: u32,
// X86_64-APPLE-DARWIN-NEXT:     d_reclen: u16,
// X86_64-APPLE-DARWIN-NEXT:     d_type: u8,
// X86_64-APPLE-DARWIN-NEXT:     d_namlen: u8,
// X86_64-APPLE-DARWIN-NEXT:     d_name: [i8; 256],
// AARCH64-APPLE-DARWIN-NEXT: fn entry_size(entry: *mut slate_support::dirent) -> u64 {
// AARCH64-APPLE-DARWIN-NEXT:     core::mem::size_of::<slate_support::dirent>() as u64
// CHECK-NEXT: }
// CHECK-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: impl dirent {
// X86_64-APPLE-DARWIN-NEXT:     const ZERO: Self = Self {
// X86_64-APPLE-DARWIN-NEXT:         d_ino: 0u32,
// X86_64-APPLE-DARWIN-NEXT:         d_reclen: 0u16,
// X86_64-APPLE-DARWIN-NEXT:         d_type: 0u8,
// X86_64-APPLE-DARWIN-NEXT:         d_namlen: 0u8,
// X86_64-APPLE-DARWIN-NEXT:         d_name: [0i8; 256],
// X86_64-APPLE-DARWIN-NEXT:     };
// X86_64-APPLE-DARWIN-NEXT: }
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: fn entry_size(entry: *mut dirent) -> u64 {
// X86_64-APPLE-DARWIN-NEXT:     core::mem::size_of::<dirent>() as u64
// X86_64-APPLE-DARWIN-NEXT: }
// X86_64-APPLE-DARWIN-EMPTY:
// X86_64-APPLE-DARWIN-NEXT: fn entry_name(entry: *mut dirent) -> *mut i8 {
// AARCH64-APPLE-DARWIN-NEXT: fn entry_name(entry: *mut slate_support::dirent) -> *mut i8 {
// CHECK-NEXT:     unsafe { (*entry).d_name.as_mut_ptr() }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// X86_64-APPLE-DARWIN-NEXT:     let mut entry: dirent = dirent { d_ino: 0, ..dirent::ZERO };
// AARCH64-APPLE-DARWIN-NEXT:     let mut entry: slate_support::dirent = {
// AARCH64-APPLE-DARWIN-NEXT:         let mut [[T_0:__t[0-9]+]]: slate_support::dirent = unsafe { core::mem::zeroed() };
// AARCH64-APPLE-DARWIN-NEXT:         [[T_0]].d_ino = 0u64;
// AARCH64-APPLE-DARWIN-NEXT:         [[T_0]]
// AARCH64-APPLE-DARWIN-NEXT:     };
// CHECK-NEXT:     entry.d_name[0] = b'D' as i8;
// CHECK-NEXT:     entry.d_name[1] = b'R' as i8;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%lu %s\n".as_ptr(),
// CHECK-NEXT:             entry_size(core::ptr::addr_of_mut!(entry)),
// CHECK-NEXT:             entry_name(core::ptr::addr_of_mut!(entry)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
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
