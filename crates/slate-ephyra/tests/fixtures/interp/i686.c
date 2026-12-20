// INTERP-ARGS: -target i686-unknown-linux-gnu
long long long_is_32_bits(void) {
  long x = 2147483647L;
  unsigned long u = (unsigned long)x + 1;
  return (long long)u;
}

long long_overflow(void) {
  long x = 2147483647L;
  return x + 1;
}

// CHECK: @long_is_32_bits: return i64 2147483648
// CHECK-NEXT: @long_overflow: ub signed-overflow in add<i32> at line 10
