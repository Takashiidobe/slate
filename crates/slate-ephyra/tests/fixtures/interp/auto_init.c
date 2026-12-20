// INTERP-ONLY
// INTERP-ARGS: -ftrivial-auto-var-init=zero
struct Pair {
  int a;
  int b;
};

int auto_zero_scalar(void) {
  int x;
  return x;
}

int auto_zero_struct(void) {
  struct Pair p;
  return p.a + p.b;
}

// CHECK: @auto_zero_scalar: return i32 0
// CHECK-NEXT: @auto_zero_struct: return i32 0
