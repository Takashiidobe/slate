int main(void) {
  int storage[4] = {0};
  int *pointer = storage;
  unsigned char *bytes = (unsigned char *)&storage;

  int *old = __atomic_fetch_add(&pointer, 1, __ATOMIC_RELAXED);
  int failed_add = old != storage || (unsigned char *)pointer != bytes + 1;

  pointer = storage + 2;
  int *updated = __atomic_sub_fetch(&pointer, 1, __ATOMIC_RELAXED);
  int failed_sub = (unsigned char *)updated != bytes + 2 * sizeof(int) - 1 ||
                   updated != pointer;
  return failed_add + 2 * failed_sub;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut storage: __SlateAlign16<[i32; 4]> = __SlateAlign16([0i32; 4]);
// CHECK-NEXT:     let mut pointer: *mut i32 = storage.0.as_mut_ptr();
// CHECK-NEXT:     let bytes: *mut u8 = core::ptr::addr_of_mut!(storage.0) as *mut u8;
// CHECK-NEXT:     let old: *mut i32 = unsafe {
// CHECK-NEXT:         core::sync::atomic::AtomicPtr::from_ptr(
// CHECK-NEXT:                 core::ptr::addr_of_mut!(pointer) as *mut *mut i32,
// CHECK-NEXT:             )
// CHECK-NEXT:             .fetch_update(
// CHECK-NEXT:                 core::sync::atomic::Ordering::Relaxed,
// CHECK-NEXT:                 core::sync::atomic::Ordering::Relaxed,
// CHECK-NEXT:                 |[[T_0:__t[0-9]+]]| Some(
// CHECK-NEXT:                     ((([[T_0]] as *mut i32) as *const u8).wrapping_offset(1 as isize)
// CHECK-NEXT:                         as *mut i32) as *mut i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:             .unwrap_or_else(|[[T_0]]| [[T_0]]) as *mut i32
// CHECK-NEXT:     };
// CHECK-NEXT:     let failed_add: i32 = (old != storage.0.as_mut_ptr()
// CHECK-NEXT:         || (pointer as *mut u8) != unsafe { bytes.add(1) }) as i32;
// CHECK-NEXT:     pointer = unsafe { storage.0.as_mut_ptr().add(2) };
// CHECK-NEXT:     let updated: *mut i32 = {
// CHECK-NEXT:         let [[T_1:__t[0-9]+]] = unsafe {
// CHECK-NEXT:             core::sync::atomic::AtomicPtr::from_ptr(
// CHECK-NEXT:                     core::ptr::addr_of_mut!(pointer) as *mut *mut i32,
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .fetch_update(
// CHECK-NEXT:                     core::sync::atomic::Ordering::Relaxed,
// CHECK-NEXT:                     core::sync::atomic::Ordering::Relaxed,
// CHECK-NEXT:                     |[[T_2:__t[0-9]+]]| Some(
// CHECK-NEXT:                         ((([[T_2]] as *mut i32) as *const u8).wrapping_offset(-(1 as isize))
// CHECK-NEXT:                             as *mut i32) as *mut i32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .unwrap_or_else(|[[T_2]]| [[T_2]])
// CHECK-NEXT:         };
// CHECK-NEXT:         (([[T_1]] as *mut i32) as *const u8).wrapping_offset(-(1 as isize)) as *mut i32
// CHECK-NEXT:     };
// CHECK-NEXT:     let failed_sub: i32 = ((updated as *mut u8)
// CHECK-NEXT:         != unsafe {
// CHECK-NEXT:             bytes
// CHECK-NEXT:                 .add(2u64.wrapping_mul(core::mem::size_of::<i32>() as u64) as usize)
// CHECK-NEXT:                 .sub(1)
// CHECK-NEXT:         } || updated != pointer) as i32;
// CHECK-NEXT:     failed_add + 2 * failed_sub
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
