#include <stdio.h>

static int called_after_label(int skip) {
  if (skip)
    goto done;
  int nested(void) { return 7; }
  goto done;
done:
  return nested();
}

static int capture_after_label(int n) {
  int base = n;
  if (n > 2)
    goto done;
  int add(int k) { return base + k; }
  base *= 2;
done:
  return add(1);
}

static int address_after_label(int n) {
  if (n)
    goto done;
  int twice(int k) { return k * 2; }
done:;
  int (*f)(int) = twice;
  return f(n + 1);
}

int main(void) {
  printf("%d %d\n", called_after_label(0), called_after_label(1));
  printf("%d %d\n", capture_after_label(1), capture_after_label(5));
  printf("%d %d\n", address_after_label(0), address_after_label(4));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn called_after_label(skip: i32) -> i32 {
// CHECK-NEXT:     if skip != 0 {}
// CHECK-NEXT:     called_after_label__nested()
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn called_after_label__nested() -> i32 {
// CHECK-NEXT:     7
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn capture_after_label(n: i32) -> i32 {
// CHECK-NEXT:     let mut base: i32 = n;
// CHECK-NEXT:     if !(n > 2) {
// CHECK-NEXT:         base *= 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     capture_after_label__add(core::ptr::addr_of_mut!(base), 1i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn capture_after_label__add(__slate_capture_0: *mut i32, k: i32) -> i32 {
// CHECK-NEXT:     (unsafe { *__slate_capture_0 }) + k
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn address_after_label(n: i32) -> i32 {
// CHECK-NEXT:     if n != 0 {}
// CHECK-NEXT:     let f: Option<unsafe extern "C-unwind" fn(i32) -> i32> = Some(
// CHECK-NEXT:         address_after_label__twice,
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe { f.unwrap()(n + 1) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: extern "C-unwind" fn address_after_label__twice(k: i32) -> i32 {
// CHECK-NEXT:     k * 2
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = called_after_label(1i32);
// CHECK-NEXT:     println!("{} {}", called_after_label(0i32), [[V_0]]);
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: i32 = capture_after_label(5i32);
// CHECK-NEXT:     println!("{} {}", capture_after_label(1i32), [[V_1]]);
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: i32 = address_after_label(4i32);
// CHECK-NEXT:     println!("{} {}", address_after_label(0i32), [[V_2]]);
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
