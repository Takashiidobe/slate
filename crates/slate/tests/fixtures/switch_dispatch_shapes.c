#include <stdio.h>

enum Op { Add, Sub, Mul, Halt };

static int calls = 0;

static int next_value(int value) {
  calls++;
  return value;
}

static int stacked(int x) {
  switch (x) {
  case 1:
  case 2:
  case 3:
    return 10;
  default:
  case 9:
    return 90;
  case 4: {
    int doubled = x * 2;
    return doubled;
  }
  }
}

static int no_default(char c) {
  int out = 0;
  switch (c) {
  case 'a':
    out = 1;
    break;
  case 'z':
    out = 26;
    break;
  }
  return out;
}

static int nested(int outer, int inner) {
  int out = 0;
  switch (outer) {
  case 0:
    switch (inner) {
    case 0:
      out = 100;
      break;
    default:
      out = 101;
      break;
    }
    out += 1;
    break;
  default:
    out = -1;
    break;
  }
  return out;
}

static int run(const enum Op *ops) {
  int acc = 1;
  int i = 0;
  while (1) {
    enum Op op = ops[i];
    i++;
    switch (op) {
    case Add:
      acc += 3;
      break;
    case Sub:
      acc -= 1;
      continue;
    case Mul: {
      acc *= 2;
      break;
    }
    case Halt:
      return acc;
    }
    acc += 100;
  }
}

static int first_over(const int *values, int count, int limit) {
  int found = -1;
  for (int i = 0; i < count; i++) {
    if (values[i] > limit) {
      found = i;
      break;
    }
  }
  return found;
}

int main(void) {
  enum Op ops[] = {Add, Sub, Mul, Add, Halt};
  int values[] = {3, 8, 1, 12, 7};
  int picked = 0;
  switch (next_value(2)) {
  case 1:
    picked = 1;
    break;
  case 2:
    picked = 2;
    break;
  }
  printf("%d %d %d %d %d\n", stacked(2), stacked(9), stacked(4), stacked(42), stacked(0));
  printf("%d %d %d\n", no_default('a'), no_default('z'), no_default('q'));
  printf("%d %d %d\n", nested(0, 0), nested(0, 5), nested(1, 0));
  printf("%d %d %d\n", run(ops), first_over(values, 5, 10), first_over(values, 5, 50));
  printf("%d %d\n", picked, calls);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: const Add: u32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: const Sub: u32 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: const Mul: u32 = 2;
// CHECK-EMPTY:
// CHECK-NEXT: const Halt: u32 = 3;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: fn next_value(value: i32) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn stacked(x: i32) -> i32 {
// CHECK-NEXT:     match x {
// CHECK-NEXT:         1..=3 => {
// CHECK-NEXT:             return 10;
// CHECK-NEXT:         }
// CHECK-NEXT:         4 => {
// CHECK-NEXT:             let doubled: i32 = x * 2;
// CHECK-NEXT:             return doubled;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {
// CHECK-NEXT:             return 90;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { core::mem::zeroed() }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn no_default(c: i8) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     match c as i32 {
// CHECK-NEXT:         97 => {
// CHECK-NEXT:             out = 1;
// CHECK-NEXT:         }
// CHECK-NEXT:         122 => {
// CHECK-NEXT:             out = 26;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {}
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nested(outer: i32, inner: i32) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     match outer {
// CHECK-NEXT:         0 => {
// CHECK-NEXT:             match inner {
// CHECK-NEXT:                 0 => {
// CHECK-NEXT:                     out = 100;
// CHECK-NEXT:                 }
// CHECK-NEXT:                 _ => {
// CHECK-NEXT:                     out = 101;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             out += 1;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {
// CHECK-NEXT:             out = -1;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn run(ops: &[u32]) -> i32 {
// CHECK-NEXT:     let mut acc: i32 = 1;
// CHECK-NEXT:     let mut i: i32 = 0;
// CHECK-NEXT:     loop {
// CHECK-NEXT:         let op: u32 = ops[i as usize];
// CHECK-NEXT:         i += 1;
// CHECK-NEXT:         match op {
// CHECK-NEXT:             Add => {
// CHECK-NEXT:                 acc += 3;
// CHECK-NEXT:             }
// CHECK-NEXT:             Sub => {
// CHECK-NEXT:                 acc -= 1;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             Mul => {
// CHECK-NEXT:                 acc *= 2;
// CHECK-NEXT:             }
// CHECK-NEXT:             Halt => {
// CHECK-NEXT:                 return acc;
// CHECK-NEXT:             }
// CHECK-NEXT:             _ => {}
// CHECK-NEXT:         }
// CHECK-NEXT:         acc += 100;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { core::mem::zeroed() }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn first_over(values: &[i32], limit: i32) -> i32 {
// CHECK-NEXT:     let count: i32 = values.len() as i32;
// CHECK-NEXT:     let mut found: i32 = -1;
// CHECK-NEXT:     for i in 0..count {
// CHECK-NEXT:         if values[i as usize] > limit {
// CHECK-NEXT:             found = i;
// CHECK-NEXT:             break;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     found
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let ops: __SlateAlign16<[u32; 5]> = __SlateAlign16([Add, Sub, Mul, Add, Halt]);
// CHECK-NEXT:     let values: __SlateAlign16<[i32; 5]> = __SlateAlign16(
// CHECK-NEXT:         [3i32, 8i32, 1i32, 12i32, 7i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut picked: i32 = 0;
// CHECK-NEXT:     match next_value(2i32) {
// CHECK-NEXT:         1 => {
// CHECK-NEXT:             picked = 1;
// CHECK-NEXT:         }
// CHECK-NEXT:         2 => {
// CHECK-NEXT:             picked = 2;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {}
// CHECK-NEXT:     }
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {} {}",
// CHECK-NEXT:         stacked(2i32),
// CHECK-NEXT:         stacked(9i32),
// CHECK-NEXT:         stacked(4i32),
// CHECK-NEXT:         stacked(42i32),
// CHECK-NEXT:         stacked(0i32)
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         no_default(b'a' as i8),
// CHECK-NEXT:         no_default(b'z' as i8),
// CHECK-NEXT:         no_default(b'q' as i8)
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{} {} {}", nested(0i32, 0i32), nested(0i32, 5i32), nested(1i32, 0i32));
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         run(ops.0.as_slice()),
// CHECK-NEXT:         first_over(values.0.as_slice(), 10i32),
// CHECK-NEXT:         first_over(values.0.as_slice(), 50i32)
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{} {}", picked, unsafe { calls });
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
