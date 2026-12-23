// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu -ftrivial-auto-var-init=pattern
int auto_pattern_scalar(void) {
  unsigned int x;
  return (int)(x == 0xAAAAAAAAu);
}

struct Mixed {
  char c;
  double d;
  int bits : 3;
  float f[2];
};
struct Mixed record(void) {
  struct Mixed m;
  return m;
}

union Storage {
  float f;
  int i[2];
};
union Storage integer_member(void) {
  union Storage u;
  return u;
}
union Floating {
  char c[4];
  double d;
};
union Floating floating_member(void) {
  union Floating u;
  return u;
}

long double extended(void) {
  long double x;
  return x;
}
_Complex float complex(void) {
  _Complex float x;
  return x;
}
static int runtime(int n) {
  float a[n];
  return *(unsigned *)&a[n - 1] == 0xffffffff;
}
int variable_array(void) { return runtime(3); }
static int uses_attribute(void) {
  int x __attribute__((uninitialized));
  return x;
}
int skipped_by_attribute(void) { return uses_attribute(); }

// CHECK: @auto_pattern_scalar: return i32 1
// CHECK-NEXT: @record: return bytes[aa aa aa aa aa aa aa aa ff ff ff ff ff ff ff ff aa aa aa aa ff ff ff ff ff ff ff ff aa aa aa aa]
// CHECK-NEXT: @integer_member: return bytes[aa aa aa aa aa aa aa aa]
// CHECK-NEXT: @floating_member: return bytes[ff ff ff ff ff ff ff ff]
// CHECK-NEXT: @extended: return f80 nan
// CHECK-NEXT: @complex: return bytes[ff ff ff ff ff ff ff ff]
// CHECK-NEXT: @variable_array: return i32 1
// CHECK-NEXT: @uses_attribute: ub uninitialized-read in read<i32> at line 51
// CHECK-NEXT: @skipped_by_attribute: ub uninitialized-read in read<i32> at line 51
