#include <stdio.h>

static int calls;

static void nothing(void) {}

static int bump(void) {
  calls++;
  return calls;
}

// @check-fn-begin
static unsigned long discarded_function(unsigned long n) {
  return n;
  (void)nothing;
}
// @check-fn-end

// @check-fn-begin
static long discarded_call(long n) {
  return n;
  bump();
}
// @check-fn-end

// @check-fn-begin
static int discarded_same_type(int n) {
  return n;
  bump();
}
// @check-fn-end

// @check-fn-begin
static long both_branches(int n) {
  if (n)
    return 1;
  else
    return 2;
  bump();
}
// @check-fn-end

int main(void) {
  printf("%lu %ld\n", discarded_function(3), discarded_call(4));
  printf("%d\n", discarded_same_type(5));
  printf("%ld %ld\n", both_branches(0), both_branches(1));
  printf("%d\n", calls);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn discarded_function(n: u64) -> u64 {
// CHECK-NEXT:     return n;
// CHECK-NEXT:     Some(nothing);
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn discarded_call(n: i64) -> i64 {
// CHECK-NEXT:     return n;
// CHECK-NEXT:     bump();
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn discarded_same_type(n: i32) -> i32 {
// CHECK-NEXT:     return n;
// CHECK-NEXT:     bump();
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn both_branches(n: i32) -> i64 {
// CHECK-NEXT:     if n != 0 {
// CHECK-NEXT:         return 1;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     bump();
// CHECK: {{^}}}
// SLATE-FILECHECK-END
