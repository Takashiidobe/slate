static int calls;

static int ordering(void) {
  ++calls;
  return __ATOMIC_RELAXED;
}

static int fetch_add(int *value) {
  return __atomic_fetch_add(value, 2, ordering());
}

static int load(int *value) {
  return __atomic_load_n(value, ordering());
}

int main(void) {
  int value = 7;
  int before = fetch_add(&value);
  int failed_update = before != 7 || calls != 1;
  int after = load(&value);
  int failed_load = after != 9 || calls != 2;
  return failed_update + 2 * failed_load;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn ordering() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn fetch_add(value: *mut i32) -> i32 {
// CHECK-NEXT:     {
// CHECK-NEXT:         ordering();
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::sync::atomic::AtomicI32::from_ptr(value as *mut i32)
// CHECK-NEXT:                 .fetch_add(2i32, core::sync::atomic::Ordering::SeqCst)
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn load(value: *mut i32) -> i32 {
// CHECK-NEXT:     {
// CHECK-NEXT:         ordering();
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::sync::atomic::AtomicI32::from_ptr(value as *mut i32)
// CHECK-NEXT:                 .load(core::sync::atomic::Ordering::SeqCst)
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut value: i32 = 7;
// CHECK-NEXT:     let before: i32 = fetch_add(core::ptr::addr_of_mut!(value));
// CHECK-NEXT:     let failed_update: i32 = (before != 7 || (unsafe { calls }) != 1) as i32;
// CHECK-NEXT:     let after: i32 = load(core::ptr::addr_of_mut!(value));
// CHECK-NEXT:     let failed_load: i32 = (after != 9 || (unsafe { calls }) != 2) as i32;
// CHECK-NEXT:     failed_update + 2 * failed_load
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
