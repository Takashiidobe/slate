#include <stdio.h>

static int limit = 3;

static int single_use(int c) {
  int picked;
  if (c) {
    picked = 1;
  } else {
    int scaled = c + 1;
    printf("%d\n", scaled);
    picked = 2;
  }
  return picked;
}

static int both_arms(int c) {
  int picked;
  if (c) {
    int offset = 1;
    offset += c;
    picked = offset * offset;
  } else {
    int scaled = 2;
    scaled += c;
    picked = scaled * scaled;
  }
  return picked;
}

static int shadows_outer(int c) {
  int x = 7;
  int picked;
  if (c) {
    picked = x;
  } else {
    int x = c + 1;
    x += 3;
    printf("%d\n", x);
    picked = x * 2;
  }
  return picked * 100 + x;
}

static int shadows_parameter(int c, int n) {
  int picked;
  if (c) {
    int n = c + 10;
    n += n;
    picked = n;
  } else {
    picked = n;
  }
  return picked * 100 + n;
}

static int shadows_static(int c) {
  int picked;
  if (c) {
    int limit = c + 1;
    limit += 4;
    picked = limit * limit;
  } else {
    picked = limit;
  }
  return picked * 100 + limit;
}

static int keyword(int c) {
  int picked;
  if (c) {
    picked = 1;
  } else {
    int type = c + 1;
    type += 3;
    picked = type * type;
  }
  return picked;
}

static int nested(int a, int b) {
  int picked;
  if (a) {
    int x = a + 1;
    int inner;
    if (b) {
      inner = x;
    } else {
      int x = b + 20;
      x += 1;
      inner = x * 2;
    }
    printf("%d\n", inner);
    picked = inner + x;
  } else {
    picked = b;
  }
  return picked;
}

static int loop_condition(int n) {
  int x = 100;
  int total = 0;
  while (({
    int x = n--;
    x > 0;
  })) {
    total += x;
  }
  return total + x;
}

int main(void) {
  for (int c = 0; c < 2; c++) {
    printf("%d %d\n", single_use(c), both_arms(c));
    printf("%d %d\n", shadows_outer(c), shadows_parameter(c, 5));
    printf("%d %d\n", shadows_static(c), keyword(c));
    printf("%d %d\n", nested(1, c), nested(0, c));
  }
  printf("%d\n", loop_condition(3));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static mut limit: i32 = 3;
// CHECK-EMPTY:
// CHECK-NEXT: fn single_use(c: i32) -> i32 {
// CHECK-NEXT:     let picked: i32 = if c != 0 {
// CHECK-NEXT:         1
// CHECK-NEXT:     } else {
// CHECK-NEXT:         let scaled: i32 = c + 1;
// CHECK-NEXT:         unsafe { slate_support::printf(c"%d\n".as_ptr(), scaled) };
// CHECK-NEXT:         2
// CHECK-NEXT:     };
// CHECK-NEXT:     picked
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn both_arms(c: i32) -> i32 {
// CHECK-NEXT:     let picked: i32 = if c != 0 {
// CHECK-NEXT:         let mut offset: i32 = 1;
// CHECK-NEXT:         offset += c;
// CHECK-NEXT:         offset * offset
// CHECK-NEXT:     } else {
// CHECK-NEXT:         let mut scaled: i32 = 2;
// CHECK-NEXT:         scaled += c;
// CHECK-NEXT:         scaled * scaled
// CHECK-NEXT:     };
// CHECK-NEXT:     picked
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn shadows_outer(c: i32) -> i32 {
// CHECK-NEXT:     let x: i32 = 7;
// CHECK-NEXT:     let picked: i32 = if c != 0 {
// CHECK-NEXT:         x
// CHECK-NEXT:     } else {
// CHECK-NEXT:         let mut x: i32 = c + 1;
// CHECK-NEXT:         x += 3;
// CHECK-NEXT:         unsafe { slate_support::printf(c"%d\n".as_ptr(), x) };
// CHECK-NEXT:         x * 2
// CHECK-NEXT:     };
// CHECK-NEXT:     picked * 100 + x
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn shadows_parameter(c: i32, n: i32) -> i32 {
// CHECK-NEXT:     let picked: i32 = if c != 0 {
// CHECK-NEXT:         let mut n: i32 = c + 10;
// CHECK-NEXT:         n += n;
// CHECK-NEXT:         n
// CHECK-NEXT:     } else {
// CHECK-NEXT:         n
// CHECK-NEXT:     };
// CHECK-NEXT:     picked * 100 + n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn shadows_static(c: i32) -> i32 {
// CHECK-NEXT:     let picked: i32 = if c != 0 {
// CHECK-NEXT:         let mut limit__0: i32 = c + 1;
// CHECK-NEXT:         limit__0 += 4;
// CHECK-NEXT:         limit__0 * limit__0
// CHECK-NEXT:     } else {
// CHECK-NEXT:         unsafe { limit }
// CHECK-NEXT:     };
// CHECK-NEXT:     picked * 100 + unsafe { limit }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn keyword(c: i32) -> i32 {
// CHECK-NEXT:     let picked: i32 = if c != 0 {
// CHECK-NEXT:         1
// CHECK-NEXT:     } else {
// CHECK-NEXT:         let mut r#type: i32 = c + 1;
// CHECK-NEXT:         r#type += 3;
// CHECK-NEXT:         r#type * r#type
// CHECK-NEXT:     };
// CHECK-NEXT:     picked
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nested(a: i32, b: i32) -> i32 {
// CHECK-NEXT:     let picked: i32 = if a != 0 {
// CHECK-NEXT:         let x: i32 = a + 1;
// CHECK-NEXT:         let inner: i32 = if b != 0 {
// CHECK-NEXT:             x
// CHECK-NEXT:         } else {
// CHECK-NEXT:             let mut x: i32 = b + 20;
// CHECK-NEXT:             x += 1;
// CHECK-NEXT:             x * 2
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe { slate_support::printf(c"%d\n".as_ptr(), inner) };
// CHECK-NEXT:         inner + x
// CHECK-NEXT:     } else {
// CHECK-NEXT:         b
// CHECK-NEXT:     };
// CHECK-NEXT:     picked
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn loop_condition(mut n: i32) -> i32 {
// CHECK-NEXT:     let x: i32 = 100;
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     loop {
// CHECK-NEXT:         let mut [[V_0:__v[0-9]+]]: bool;
// CHECK-NEXT:         let [[V_1:__v[0-9]+]]: i32 = n;
// CHECK-NEXT:         n = [[V_1]] - 1;
// CHECK-NEXT:         let [[V_2:__v[0-9]+]]: i32 = [[V_1]];
// CHECK-NEXT:         [[V_0]] = [[V_2]] > 0;
// CHECK-NEXT:         if ![[V_0]] {
// CHECK-NEXT:             break;
// CHECK-NEXT:         }
// CHECK-NEXT:         total += x;
// CHECK-NEXT:     }
// CHECK-NEXT:     total + x
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     for c in 0i32..2i32 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"%d %d\n".as_ptr(), single_use(c), both_arms(c))
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%d %d\n".as_ptr(),
// CHECK-NEXT:                 shadows_outer(c),
// CHECK-NEXT:                 shadows_parameter(c, 5i32),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"%d %d\n".as_ptr(), shadows_static(c), keyword(c))
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"%d %d\n".as_ptr(), nested(1i32, c), nested(0i32, c))
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), loop_condition(3i32)) };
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
