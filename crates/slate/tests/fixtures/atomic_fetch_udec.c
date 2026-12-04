static int check(unsigned start, unsigned limit, unsigned expected) {
  unsigned value = start;
  unsigned old = __atomic_fetch_udec(&value, limit, __ATOMIC_RELAXED);
  return old != start || value != expected;
}

int main(void) {
  return check(0, 7, 7) || check(8, 7, 7) || check(7, 7, 6) ||
         check(1, 7, 0) || check(0xffffffffu, 0x80000000u, 0x80000000u);
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn check(start: u32, limit: u32, expected: u32) -> i32 {
// CHECK-NEXT:     let mut value: u32 = start;
// CHECK-NEXT:     let old: u32 = unsafe {
// CHECK-NEXT:         core::sync::atomic::AtomicU32::from_ptr(
// CHECK-NEXT:                 core::ptr::addr_of_mut!(value) as *mut u32,
// CHECK-NEXT:             )
// CHECK-NEXT:             .fetch_update(
// CHECK-NEXT:                 core::sync::atomic::Ordering::Relaxed,
// CHECK-NEXT:                 core::sync::atomic::Ordering::Relaxed,
// CHECK-NEXT:                 |[[T_0:__t[0-9]+]]| Some(
// CHECK-NEXT:                     if [[T_0]] == 0 || [[T_0]] > limit { limit } else { [[T_0]].wrapping_sub(1) },
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:             .unwrap_or_else(|[[T_0]]| [[T_0]])
// CHECK-NEXT:     };
// CHECK-NEXT:     (old != start || value != expected) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: bool = check(0u32, 7u32, 7u32) != 0 || check(8u32, 7u32, 7u32) != 0;
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: bool = [[V_0]] || check(7u32, 7u32, 6u32) != 0;
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: bool = [[V_1]] || check(1u32, 7u32, 0u32) != 0;
// CHECK-NEXT:     ([[V_2]] || check(0xffffffffu32, 0x80000000u32, 0x80000000u32) != 0) as i32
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
