#include <stdio.h>

static int bump(int *p) { return ++*p; }

// @check-fn-begin
static int summed(void) {
  int a[4] = {1, 2, 3, 4};
  int t = 0;
  for (int i = 0; i < 4; i++) t += a[i] * 3;
  return t;
}
// @check-fn-end

// @check-fn-begin
static int c89_index(void) {
  unsigned char a[3] = {7, 8, 9};
  int i, t = 0;
  for (i = 0; i < 3; i++) t = t * 10 + a[i];
  return t;
}
// @check-fn-end

// @check-fn-begin
static int filled_then_read(void) {
  int a[5];
  for (int i = 0; i < 5; i++) a[i] = i * i;
  int t = 0;
  for (int i = 0; i < 5; i++) t += a[i];
  return t;
}
// @check-fn-end

// @check-fn-begin
static int aliased(void) {
  int  a[3] = {1, 2, 3};
  int *p    = a;
  int  t    = 0;
  for (int i = 0; i < 3; i++) {
    p[2] = 10;
    t += a[i];
  }
  return t;
}
// @check-fn-end

// @check-fn-begin
static int element_address(void) {
  int  a[3] = {1, 2, 3};
  int *q    = &a[2];
  int  t    = 0;
  for (int i = 0; i < 3; i++) {
    *q = 7;
    t += a[i];
  }
  return t;
}
// @check-fn-end

// @check-fn-begin
static int passed_out(void) {
  int a[3] = {1, 2, 3};
  int t    = 0;
  for (int i = 0; i < 3; i++) t += a[i] + bump(a);
  return t;
}
// @check-fn-end

// @check-fn-begin
static int index_used_twice(void) {
  int a[3] = {4, 5, 6};
  int t    = 0;
  for (int i = 0; i < 3; i++) t += a[i] * i;
  return t;
}
// @check-fn-end

// @check-fn-begin
static int short_bound(void) {
  int a[4] = {1, 2, 3, 4};
  int t    = 0;
  for (int i = 0; i < 3; i++) t += a[i];
  return t;
}
// @check-fn-end

int main(void) {
  printf("%d %d %d\n", summed(), c89_index(), filled_then_read());
  printf("%d %d %d %d %d\n", aliased(), element_address(), passed_out(), index_used_twice(),
         short_bound());
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn summed() -> i32 {
// CHECK-NEXT:     let a: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     for i in a.0.iter().copied() {
// CHECK-NEXT:         t += i * 3;
// CHECK-NEXT:     }
// CHECK-NEXT:     t
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn c89_index() -> i32 {
// CHECK-NEXT:     let a: [u8; 3] = [7, 8, 9];
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     for i in a.iter().copied() {
// CHECK-NEXT:         t = t * 10 + (i as i32);
// CHECK-NEXT:     }
// CHECK-NEXT:     t
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn filled_then_read() -> i32 {
// CHECK-NEXT:     let mut a: __SlateAlign16<[i32; 5]> = __SlateAlign16([0i32; 5]);
// CHECK-NEXT:     for i in 0i32..5i32 {
// CHECK-NEXT:         a.0[i as usize] = i * i;
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     for i in a.0.iter().copied() {
// CHECK-NEXT:         t += i;
// CHECK-NEXT:     }
// CHECK-NEXT:     t
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn aliased() -> i32 {
// CHECK-NEXT:     let mut a: [i32; 3] = [1, 2, 3];
// CHECK-NEXT:     let p: *mut i32 = a.as_mut_ptr();
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     for i in 0i32..3i32 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *p.add(2) = 10;
// CHECK-NEXT:         }
// CHECK-NEXT:         t += a[i as usize];
// CHECK-NEXT:     }
// CHECK-NEXT:     t
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn element_address() -> i32 {
// CHECK-NEXT:     let mut a: [i32; 3] = [1, 2, 3];
// CHECK-NEXT:     let q: *mut i32 = unsafe { a.as_mut_ptr().add(2) };
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     for i in 0i32..3i32 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *q = 7;
// CHECK-NEXT:         }
// CHECK-NEXT:         t += a[i as usize];
// CHECK-NEXT:     }
// CHECK-NEXT:     t
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn passed_out() -> i32 {
// CHECK-NEXT:     let mut a: [i32; 3] = [1, 2, 3];
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     for i in 0i32..3i32 {
// CHECK-NEXT:         t += a[i as usize] + bump(&mut a[0usize]);
// CHECK-NEXT:     }
// CHECK-NEXT:     t
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn index_used_twice() -> i32 {
// CHECK-NEXT:     let a: [i32; 3] = [4, 5, 6];
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     for i in 0i32..3i32 {
// CHECK-NEXT:         t += a[i as usize] * i;
// CHECK-NEXT:     }
// CHECK-NEXT:     t
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn short_bound() -> i32 {
// CHECK-NEXT:     let a: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     for i in 0i32..3i32 {
// CHECK-NEXT:         t += a.0[i as usize];
// CHECK-NEXT:     }
// CHECK-NEXT:     t
// CHECK: {{^}}}
// SLATE-FILECHECK-END
