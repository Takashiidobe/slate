// INTERP-ARGS: -fwrapv
int add_wraps(void) {
  int x = 2147483647;
  return x + 1;
}

int negate_wraps(void) {
  int x = -2147483647 - 1;
  return -x;
}

int shift_left_overflow(void) {
  int a = 1;
  return a << 31;
}

// CHECK: @add_wraps: return i32 -2147483648
// CHECK-NEXT: @negate_wraps: return i32 -2147483648
// CHECK-NEXT: @shift_left_overflow: ub shift-overflow in shl<i32> at line 14
