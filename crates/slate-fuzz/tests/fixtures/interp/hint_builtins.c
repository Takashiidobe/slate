// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu

static int branch(int x) {
  if (__builtin_expect(x > 3, 1))
    return 1;
  __builtin_prefetch(&x, 0, 3);
  return __builtin_expect_with_probability(x, 2, 0.5) * 10;
}
int hints(void) { return branch(4) + branch(2); }

int assumption_holds(void) {
  int x = 4;
  __builtin_assume(x == 4);
  return x;
}
int assumption_fails(void) {
  int x = 4;
  __builtin_assume(x == 5);
  return x;
}
int aligned(void) {
  _Alignas(64) char buffer[65];
  char *p = __builtin_assume_aligned(buffer, 64);
  p = __builtin_assume_aligned(buffer + 1, 64, 1);
  return p == buffer + 1;
}
int misaligned(void) {
  _Alignas(64) char buffer[65];
  return __builtin_assume_aligned(buffer + 1, 64) != 0;
}
int aborts(void) { __builtin_abort(); }
int traps(void) { __builtin_trap(); }

// CHECK: @hints: return i32 21
// CHECK-NEXT: @assumption_holds: return i32 4
// CHECK-NEXT: @assumption_fails: ub false-assumption in __builtin_assume<void> at line 19
// CHECK-NEXT: @aligned: return i32 1
// CHECK-NEXT: @misaligned: ub false-assumption in __builtin_assume_aligned<ptr<void>> at line 30
// CHECK-NEXT: @aborts: abort
// CHECK-NEXT: @traps: trap in __builtin_trap<void> at line 33
