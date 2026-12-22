int signed_add_overflow(void) {
  int x = 2147483647;
  return x + 1;
}

int signed_negate_overflow(void) {
  int x = -2147483647 - 1;
  return -x;
}

long long signed_mul_overflow(void) {
  long long x = 4294967296LL;
  return x * x;
}

int division_by_zero(void) {
  int zero = 0;
  return 7 % zero;
}

int division_overflow(void) {
  int a = -2147483647 - 1, b = -1;
  return a / b;
}

int shift_amount_too_large(void) {
  unsigned a = 1, n = 32;
  return a << n;
}

int shift_amount_negative(void) {
  int a = 1, n = -1;
  return a >> n;
}

int shift_negative_left(void) {
  int a = -1;
  return a << 1;
}

int shift_left_overflow(void) {
  int a = 3;
  return a << 30;
}

int uninitialized_read(void) {
  int x;
  return x + 1;
}

static int maybe(int a) {
  if (a)
    return 1;
}

int missing_return_used(void) {
  return maybe(0);
}

int missing_return_unused(void) {
  maybe(0);
  return 2;
}

int short_circuit_skips_ub(void) {
  int zero = 0;
  return zero && 1 / zero;
}

// CHECK: @signed_add_overflow: ub signed-overflow in add<i32> at line 3
// CHECK-NEXT: @signed_negate_overflow: ub signed-overflow in neg<i32> at line 8
// CHECK-NEXT: @signed_mul_overflow: ub signed-overflow in mul<i64> at line 13
// CHECK-NEXT: @division_by_zero: ub division-by-zero in rem<i32> at line 18
// CHECK-NEXT: @division_overflow: ub division-overflow in div<i32> at line 23
// CHECK-NEXT: @shift_amount_too_large: ub shift-amount in shl<u32> at line 28
// CHECK-NEXT: @shift_amount_negative: ub shift-amount in shr<i32> at line 33
// CHECK-NEXT: @shift_negative_left: ub negative-shift in shl<i32> at line 38
// CHECK-NEXT: @shift_left_overflow: ub shift-overflow in shl<i32> at line 43
// CHECK-NEXT: @uninitialized_read: ub uninitialized-read in read<i32> at line 48
// CHECK-NEXT: @missing_return_used: ub missing-return in call<i32> at line 57
// CHECK-NEXT: @missing_return_unused: return i32 2
// CHECK-NEXT: @short_circuit_skips_ub: return i32 0
