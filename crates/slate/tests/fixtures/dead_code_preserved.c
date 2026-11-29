#include <stdio.h>

#define EVAL(x) do { (void)(x); } while (0)
#define PICK(c, x) do { if (c) ; else x; } while (0)

static int calls;

static int bump(void) {
  calls++;
  return calls;
}

// @check-fn-begin
static int after_return(int a) {
  return a;
  bump();
  return 3;
}
// @check-fn-end

// @check-fn-begin
static int both_return(int a) {
  if (a) {
    return 1;
  } else {
    return 2;
  }
}
// @check-fn-end

// @check-fn-begin
static int empty_then(int a) {
  if (a)
    ;
  else
    bump();
  if (a) {
  } else {
    bump();
  }
  if (a)
    ;
  return a;
}
// @check-fn-end

// @check-fn-begin
static int discarded(int a, int b) {
  a;
  (void)b;
  a + b;
  a && b;
  a &&(b = 4);
  a || (b = 5);
  ;
  return a + b;
}
// @check-fn-end

// @check-fn-begin
static int macros(int a) {
  EVAL(a);
  EVAL(bump());
  EVAL(a++);
  PICK(a, bump());
  PICK(a == 0, bump());
  return a;
}
// @check-fn-end

// @check-fn-begin
static int lifted_then(int a, int b) {
  int r = 0;
  if (a > 3)
    goto inside;
  if (b > a) {
  inside:
    r = 1;
  } else {
    r = 2;
  }
  return r;
}
// @check-fn-end

// @check-fn-begin
static int computed(int n) {
  static void *table[] = {&&add, &&done};
  int value = 1;
  goto *table[n > 0];
add:
  value += 10;
  goto *table[1];
done:
  return value;
}
// @check-fn-end

int main(void) {
  printf("%d %d %d\n", after_return(4), both_return(0), both_return(1));
  printf("%d %d %d\n", empty_then(0), empty_then(1), calls);
  printf("%d %d\n", discarded(0, 1), discarded(1, 0));
  printf("%d %d %d\n", macros(0), macros(-1), calls);
  printf("%d %d %d\n", lifted_then(4, 0), lifted_then(1, 2), lifted_then(2, 1));
  printf("%d %d\n", computed(0), computed(1));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn after_return(a: i32) -> i32 {
// CHECK-NEXT:     return a;
// CHECK-NEXT:     bump();
// CHECK-NEXT:     3
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn both_return(a: i32) -> i32 {
// CHECK-NEXT:     if a != 0 {
// CHECK-NEXT:         return 1;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return 2;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn empty_then(a: i32) -> i32 {
// CHECK-NEXT:     if a != 0 {} else {
// CHECK-NEXT:         bump();
// CHECK-NEXT:     }
// CHECK-NEXT:     if a != 0 {} else {
// CHECK-NEXT:         bump();
// CHECK-NEXT:     }
// CHECK-NEXT:     if a != 0 {}
// CHECK-NEXT:     a
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn discarded(a: i32, mut b: i32) -> i32 {
// CHECK-NEXT:     a;
// CHECK-NEXT:     b;
// CHECK-NEXT:     a + b;
// CHECK-NEXT:     a != 0 && b != 0;
// CHECK-NEXT:     if a != 0 {
// CHECK-NEXT:         b = 4;
// CHECK-NEXT:     }
// CHECK-NEXT:     if a == 0 {
// CHECK-NEXT:         b = 5;
// CHECK-NEXT:     }
// CHECK-NEXT:     a + b
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn macros(mut a: i32) -> i32 {
// CHECK-NEXT:     EVAL!(a);
// CHECK-NEXT:     EVAL!(bump());
// CHECK-NEXT:     a += 1;
// CHECK-NEXT:     PICK!(a != 0, bump());
// CHECK-NEXT:     PICK!(a == 0, bump());
// CHECK-NEXT:     a
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn lifted_then(a: i32, b: i32) -> i32 {
// CHECK-NEXT:     let mut r: i32 = 0;
// CHECK-NEXT:     '[[SLATE_BREAK_0:__slate_break_[0-9]+]]: {
// CHECK-NEXT:         if a <= 3 {
// CHECK-NEXT:             if b <= a {
// CHECK-NEXT:                 r = 2;
// CHECK-NEXT:                 break '[[SLATE_BREAK_0]];
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:         r = 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     r
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn computed(n: i32) -> i32 {
// CHECK-NEXT:     let mut value: i32 = 1;
// CHECK-NEXT:     match unsafe { table.0[((n > 0) as i32) as usize] as usize } {
// CHECK-NEXT:         22 => {
// CHECK-NEXT:             loop {
// CHECK-NEXT:                 value += 10;
// CHECK-NEXT:                 match unsafe { table.0[1] as usize } {
// CHECK-NEXT:                     22 => {}
// CHECK-NEXT:                     23 => {
// CHECK-NEXT:                         break;
// CHECK-NEXT:                     }
// CHECK-NEXT:                     _ => {
// CHECK-NEXT:                         unreachable!();
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:         23 => {}
// CHECK-NEXT:         _ => {
// CHECK-NEXT:             unreachable!();
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK: {{^}}}
// SLATE-FILECHECK-END
