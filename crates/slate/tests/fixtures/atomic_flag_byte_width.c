int main(void) {
  unsigned word = 0;
  unsigned char *bytes = (unsigned char *)&word;
  bytes[1] = 1;

  int old = __atomic_test_and_set(&word, __ATOMIC_RELAXED);
  int failed_set = old != 0 || bytes[0] == 0 || bytes[1] != 1;

  bytes[0] = 1;
  bytes[1] = 1;
  __atomic_clear(&word, __ATOMIC_RELAXED);
  int failed_clear = bytes[0] != 0 || bytes[1] != 1;
  return failed_set + 2 * failed_clear;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut word: u32 = 0;
// CHECK-NEXT:     let bytes: *mut u8 = core::ptr::addr_of_mut!(word) as *mut u8;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *bytes.add(1) = 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     let old: bool = (unsafe {
// CHECK-NEXT:         core::sync::atomic::AtomicU8::from_ptr(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(word) as *mut u8) as *mut u8,
// CHECK-NEXT:             )
// CHECK-NEXT:             .swap(1u8, core::sync::atomic::Ordering::Relaxed)
// CHECK-NEXT:     }) != 0;
// CHECK-NEXT:     let failed_set: i32 = (old || (unsafe { *bytes.add(0) as i32 }) == 0
// CHECK-NEXT:         || (unsafe { *bytes.add(1) as i32 }) != 1) as i32;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *bytes.add(0) = 1;
// CHECK-NEXT:         *bytes.add(1) = 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::sync::atomic::AtomicU8::from_ptr(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(word) as *mut u8) as *mut u8,
// CHECK-NEXT:             )
// CHECK-NEXT:             .store(0u8, core::sync::atomic::Ordering::Relaxed)
// CHECK-NEXT:     };
// CHECK-NEXT:     let failed_clear: i32 = ((unsafe { *bytes.add(0) as i32 }) != 0
// CHECK-NEXT:         || (unsafe { *bytes.add(1) as i32 }) != 1) as i32;
// CHECK-NEXT:     failed_set + 2 * failed_clear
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
