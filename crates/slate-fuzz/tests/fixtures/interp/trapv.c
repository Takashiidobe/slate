// INTERP-ARGS: -ftrapv
int add_traps(void) {
  int x = 2147483647;
  return x + 1;
}

int sub_in_range(void) {
  int x = -2147483647;
  return x - 1;
}

unsigned unsigned_still_wraps(void) {
  unsigned u = 0;
  return u - 1;
}

int division_overflow_still_ub(void) {
  int a = -2147483647 - 1, b = -1;
  return a / b;
}

// CHECK: @add_traps: trap in add<i32> at line 4
// CHECK-NEXT: @sub_in_range: return i32 -2147483648
// CHECK-NEXT: @unsigned_still_wraps: return u32 4294967295
// CHECK-NEXT: @division_overflow_still_ub: ub division-overflow in div<i32> at line 19
