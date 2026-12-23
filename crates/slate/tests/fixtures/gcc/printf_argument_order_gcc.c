#include <stdio.h>

struct pair {
  int values[2];
  int last;
};

static int counter = 1;

static int next(void) {
  counter = counter * 2;
  return counter;
}

static int bump(int *p) {
  counter = counter + 100;
  *p      = counter;
  return *p;
}

static void through_parameter(int value, int *out) {
  printf("%d %d %d\n", value, bump(out), *out);
}

int main(void) {
  int  x       = 5;
  int  y       = 6;
  int  private = 3;
  int *p       = &x;
  printf("%d %d\n", next(), bump(&x));
  printf("%d %d %d %d\n", counter, 7, bump(&x), counter);
  printf("%d %x %td\n", x, next(), p - &x);
  printf("%d %d %d\n", x, bump(p), x);
  printf("%d %d %u\n", y, bump(&y), y);
  printf("%d %d\n", private, next());

  struct pair pair = {{1, 2}, 3};
  int        *q    = pair.values;
  printf("%d %d %d\n", pair.values[0], bump(q), pair.values[0]);
  printf("%d %d %d\n", pair.last, bump(&pair.last), pair.last);
  through_parameter(4, &x);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct pair {
// CHECK-NEXT:     values: [i32; 2],
// CHECK-NEXT:     last: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut counter: i32 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: fn next() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         counter = counter * 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { counter }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bump(p: *mut i32) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         counter = counter + 100;
// CHECK-NEXT:         *p = counter;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { *p }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn through_parameter(value: i32, out: *mut i32) {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = unsafe { *out };
// CHECK-NEXT:     println!("{} {} {}", value, bump(out), [[V_0]]);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut x: i32 = 5;
// CHECK-NEXT:     let mut y: i32 = 6;
// CHECK-NEXT:     let private: i32 = 3;
// CHECK-NEXT:     let p: *mut i32 = core::ptr::addr_of_mut!(x);
// CHECK-NEXT:     let [[V_0]]: i32 = bump(core::ptr::addr_of_mut!(x));
// CHECK-NEXT:     println!("{} {}", next(), [[V_0]]);
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: i32 = unsafe { counter };
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: i32 = bump(core::ptr::addr_of_mut!(x));
// CHECK-NEXT:     println!("{} {} {} {}", unsafe { counter }, 7i32, [[V_2]], [[V_1]]);
// CHECK-NEXT:     let [[V_3:__v[0-9]+]]: i32 = next();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {:x} {}",
// CHECK-NEXT:         { x },
// CHECK-NEXT:         [[V_3]],
// CHECK-NEXT:         unsafe { p.offset_from(core::ptr::addr_of_mut!(x) as *mut i32) as i64 }
// CHECK-NEXT:     );
// CHECK-NEXT:     let [[V_4:__v[0-9]+]]: i32 = x;
// CHECK-NEXT:     let [[V_5:__v[0-9]+]]: i32 = bump(p);
// CHECK-NEXT:     println!("{} {} {}", x, [[V_5]], [[V_4]]);
// CHECK-NEXT:     let [[V_6:__v[0-9]+]]: i32 = y;
// CHECK-NEXT:     let [[V_7:__v[0-9]+]]: i32 = bump(core::ptr::addr_of_mut!(y));
// CHECK-NEXT:     println!("{} {} {}", y, [[V_7]], [[V_6]] as u32);
// CHECK-NEXT:     println!("{} {}", private, next());
// CHECK-NEXT:     let mut pair: pair = pair { values: [1, 2], last: 3 };
// CHECK-NEXT:     let q: *mut i32 = pair.values.as_mut_ptr();
// CHECK-NEXT:     let [[V_8:__v[0-9]+]]: i32 = pair.values[0];
// CHECK-NEXT:     let [[V_9:__v[0-9]+]]: i32 = bump(q);
// CHECK-NEXT:     println!("{} {} {}", pair.values[0], [[V_9]], [[V_8]]);
// CHECK-NEXT:     let [[V_10:__v[0-9]+]]: i32 = pair.last;
// CHECK-NEXT:     let [[V_11:__v[0-9]+]]: i32 = bump(core::ptr::addr_of_mut!(pair.last));
// CHECK-NEXT:     println!("{} {} {}", pair.last, [[V_11]], [[V_10]]);
// CHECK-NEXT:     through_parameter(4, core::ptr::addr_of_mut!(x));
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
