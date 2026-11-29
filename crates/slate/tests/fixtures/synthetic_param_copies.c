#include <stdio.h>

struct counter {
  int hits;
  struct {
    int total;
  } inner;
};

static void volatile_update(volatile int *flag) { *flag += 1; }

static void field_update(struct counter *c, int by) {
  c->hits += by;
  c->inner.total += by;
}

static int conditional_update(volatile int *flag, int enabled) {
  int total = 0;
  for (int i = 0; i < 3; i++) {
    if (enabled)
      total += (*flag += i);
  }
  return total;
}

static void reassigned(volatile int *flag, volatile int *next) {
  *flag += 1;
  flag = next;
  *flag += 2;
}

static int old_value(int n) {
  int before = n++;
  return before * 10 + n--;
}

static void retarget(volatile int ***slot, volatile int *to) { **slot = to; }

static void address_taken(volatile int *flag, volatile int *other) {
  volatile int **slot = &flag;
  *flag += 4;
  retarget(&slot, other);
  *flag += 8;
}

int main(void) {
  volatile int first = 1, second = 2;
  volatile_update(&first);
  reassigned(&first, &second);
  address_taken(&first, &second);
  printf("%d %d\n", first, second);
  printf("%d\n", conditional_update(&first, 1));
  struct counter c = {1, {2}};
  field_update(&c, 5);
  printf("%d %d\n", c.hits, c.inner.total);
  printf("%d\n", old_value(7));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct counter {
// CHECK-NEXT:     hits: i32,
// CHECK-NEXT:     inner: __SlateRecord_synthetic_param_copies_c_5,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_synthetic_param_copies_c_5 {
// CHECK-NEXT:     total: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn volatile_update(flag: *mut i32) {
// CHECK-NEXT:     unsafe { core::ptr::write_volatile(flag, core::ptr::read_volatile(flag) + 1) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn field_update(c: &mut counter, by: i32) {
// CHECK-NEXT:     (*c).hits += by;
// CHECK-NEXT:     (*c).inner.total += by;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn conditional_update(flag: *mut i32, enabled: i32) -> i32 {
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for i in 0i32..3i32 {
// CHECK-NEXT:         if enabled != 0 {
// CHECK-NEXT:             let [[V_0:__v[0-9]+]]: i32 = (unsafe { core::ptr::read_volatile(flag) }) + i;
// CHECK-NEXT:             unsafe { core::ptr::write_volatile(flag, [[V_0]]) };
// CHECK-NEXT:             total += [[V_0]];
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn reassigned(mut flag: *mut i32, next: *mut i32) {
// CHECK-NEXT:     let [[V_0]]: *mut i32 = flag;
// CHECK-NEXT:     unsafe { core::ptr::write_volatile([[V_0]], core::ptr::read_volatile([[V_0]]) + 1) };
// CHECK-NEXT:     flag = next;
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: *mut i32 = flag;
// CHECK-NEXT:     unsafe { core::ptr::write_volatile([[V_1]], core::ptr::read_volatile([[V_1]]) + 2) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn old_value(mut n: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: i32 = n;
// CHECK-NEXT:     n = [[V_0]] + 1;
// CHECK-NEXT:     let before: i32 = [[V_0]];
// CHECK-NEXT:     let [[V_1]]: i32 = n;
// CHECK-NEXT:     n = [[V_1]] - 1;
// CHECK-NEXT:     before * 10 + [[V_1]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn retarget(slot: &*mut *mut i32, to: *mut i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *(*slot) = to;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn address_taken(mut flag: *mut i32, other: *mut i32) {
// CHECK-NEXT:     let slot: *mut *mut i32 = core::ptr::addr_of_mut!(flag);
// CHECK-NEXT:     let [[V_0]]: *mut i32 = flag;
// CHECK-NEXT:     unsafe { core::ptr::write_volatile([[V_0]], core::ptr::read_volatile([[V_0]]) + 4) };
// CHECK-NEXT:     retarget(&slot, other);
// CHECK-NEXT:     let [[V_1]]: *mut i32 = flag;
// CHECK-NEXT:     unsafe { core::ptr::write_volatile([[V_1]], core::ptr::read_volatile([[V_1]]) + 8) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut first: i32 = 1;
// CHECK-NEXT:     let mut second: i32 = 2;
// CHECK-NEXT:     volatile_update(core::ptr::addr_of_mut!(first));
// CHECK-NEXT:     reassigned(core::ptr::addr_of_mut!(first), core::ptr::addr_of_mut!(second));
// CHECK-NEXT:     address_taken(core::ptr::addr_of_mut!(first), core::ptr::addr_of_mut!(second));
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(first)) },
// CHECK-NEXT:         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(second)) }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{}", conditional_update(core::ptr::addr_of_mut!(first), 1i32));
// CHECK-NEXT:     let mut c: counter = counter {
// CHECK-NEXT:         hits: 1,
// CHECK-NEXT:         inner: __SlateRecord_synthetic_param_copies_c_5 {
// CHECK-NEXT:             total: 2,
// CHECK-NEXT:         },
// CHECK-NEXT:     };
// CHECK-NEXT:     field_update(&mut c, 5i32);
// CHECK-NEXT:     println!("{} {}", c.hits, c.inner.total);
// CHECK-NEXT:     println!("{}", old_value(7i32));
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
