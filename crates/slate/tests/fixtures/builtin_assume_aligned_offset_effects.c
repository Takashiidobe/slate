_Alignas(16) static char buffer[16];
static int calls;

static long alignment_offset(void) {
  ++calls;
  return 1;
}

int main(void) {
  char *interior = buffer + 1;
  char *result = __builtin_assume_aligned(interior, 16, alignment_offset());
  return (result != interior) + 2 * (calls != 1);
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_assume_aligned([[ARG_0:arg[0-9]+]]: *const (), [[ARG_1:arg[0-9]+]]: u64, ...) -> *mut ();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut buffer: __SlateAlign16<[i8; 16]> = __SlateAlign16(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn alignment_offset() -> i64 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let interior: *mut i8 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!(buffer.0) as *mut i8).add(1)
// CHECK-NEXT:     };
// CHECK-NEXT:     let result: *mut i8 = ({
// CHECK-NEXT:         let [[T_0:__t[0-9]+]] = interior as *mut ();
// CHECK-NEXT:         let _ = alignment_offset();
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     }) as *mut i8;
// CHECK-NEXT:     ((result != interior) as i32) + 2 * (((unsafe { calls }) != 1) as i32)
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
