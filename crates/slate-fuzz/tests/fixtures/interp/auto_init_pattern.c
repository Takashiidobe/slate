// INTERP-ONLY
// INTERP-ARGS: -ftrivial-auto-var-init=pattern
int auto_pattern_scalar(void) {
  unsigned int x;
  return (int)(x == 0xAAAAAAAAu);
}

// CHECK: @auto_pattern_scalar: return i32 1
