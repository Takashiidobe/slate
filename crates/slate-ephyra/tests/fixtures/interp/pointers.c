// INTERP-ONLY
int null_compare(void) {
  int *p = 0;
  return (p == 0) * 2 + (p != 0);
}

int null_deref(void) {
  int *p = 0;
  return *p;
}

int ptr_offset_rw(void) {
  int a[4] = {10, 20, 30, 40};
  int *p = a;
  p = p + 3;
  p = p - 1;
  return *p;
}

int ptr_one_past_end_ok(void) {
  int a[3] = {1, 2, 3};
  int *end = a + 3;
  return end == &a[3];
}

int ptr_two_past_end_ub(void) {
  int a[3] = {1, 2, 3};
  int *bad = a + 4;
  return bad != 0;
}

int ptr_deref_end_ub(void) {
  int a[3] = {1, 2, 3};
  int *end = a + 3;
  return *end;
}

int ptr_diff_same_array(void) {
  int a[5] = {0};
  int *p = &a[1];
  int *q = &a[4];
  return (int)(q - p);
}

int ptr_diff_different_objects_ub(void) {
  int x = 1;
  int y = 2;
  return (int)(&x - &y);
}

int ptr_order(void) {
  int a[4] = {0};
  return (&a[1] < &a[3]) + (&a[2] <= &a[2]) * 2 + (&a[3] > &a[1]) * 4;
}

int ptr_int_roundtrip(void) {
  int x = 77;
  unsigned long addr = (unsigned long)&x;
  int *p = (int *)addr;
  *p = 88;
  return x;
}

int invalid_int_to_ptr_deref(void) {
  int *p = (int *)0xdeadbeefUL;
  return *p;
}

int ptr_update_postfix_prefix(void) {
  int a[3] = {5, 6, 7};
  int *p = a;
  int first = *p++;
  int third = *++p;
  return first * 10 + third;
}

static int helper_a(void) { return 1; }
static int helper_b(void) { return 2; }

int function_decay_compare(void) {
  int (*fp)(void) = helper_a;
  return (fp == helper_a) + (fp != helper_b) * 2;
}

// CHECK: @null_compare: return i32 2
// CHECK-NEXT: @null_deref: ub null-deref in deref<ptr<i32>> at line 9
// CHECK-NEXT: @ptr_offset_rw: return i32 30
// CHECK-NEXT: @ptr_one_past_end_ok: return i32 1
// CHECK-NEXT: @ptr_two_past_end_ub: ub pointer-overflow in ptr_offset<ptr<i32>> at line 28
// CHECK-NEXT: @ptr_deref_end_ub: ub out-of-bounds in deref<ptr<i32>> at line 35
// CHECK-NEXT: @ptr_diff_same_array: return i32 3
// CHECK-NEXT: @ptr_diff_different_objects_ub: ub pointer-difference in ptr_diff<i64> at line 48
// CHECK-NEXT: @ptr_order: return i32 7
// CHECK-NEXT: @ptr_int_roundtrip: return i32 88
// CHECK-NEXT: @invalid_int_to_ptr_deref: ub invalid-pointer in deref<ptr<i32>> at line 66
// CHECK-NEXT: @ptr_update_postfix_prefix: return i32 57
// CHECK-NEXT: @helper_a: return i32 1
// CHECK-NEXT: @helper_b: return i32 2
// CHECK-NEXT: @function_decay_compare: return i32 3
