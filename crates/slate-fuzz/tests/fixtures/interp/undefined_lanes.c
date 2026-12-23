// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu

typedef int V4 __attribute__((vector_size(16)));
typedef unsigned char B4 __attribute__((vector_size(4)));

static V4 with_hole(void) {
  V4 v = {1, 2, 3, 4};
  return __builtin_shufflevector(v, v, 3, -1, 1, 0);
}

int defined_lane(void) { return with_hole()[0]; }
int undefined_lane(void) { return with_hole()[1]; }
V4 whole_vector(void) { return with_hole(); }

int stored_and_loaded(void) {
  int copy = with_hole()[1];
  int *p = &copy;
  return *p;
}

int compared(void) { return with_hole()[1] == 7; }
int always_true(void) { return with_hole()[1] >= -2147483647 - 1; }
int divides(void) { return with_hole()[1] == 0 ? 1 / 0 : 5; }
int sampled(void) { return (with_hole()[1] & 0) + 5; }

int exhaustive(void) {
  B4 v = {1, 2, 3, 4};
  v = __builtin_shufflevector(v, v, 0, -1, 2, 3);
  return (v[1] & 1) + 40;
}

int uninitialized_storage(void) {
  V4 v;
  return v[1];
}

// CHECK: @with_hole: return bytes[04 00 00 00 ** ** ** ** 02 00 00 00 01 00 00 00]
// CHECK-NEXT: @defined_lane: return i32 4
// CHECK-NEXT: @undefined_lane: return undefined
// CHECK-NEXT: @whole_vector: return bytes[04 00 00 00 ** ** ** ** 02 00 00 00 01 00 00 00]
// CHECK-NEXT: @stored_and_loaded: return undefined
// CHECK-NEXT: @compared: unspecified: return i32 1 | return i32 0
// CHECK-NEXT: @always_true: return i32 1
// CHECK-NEXT: @divides: unspecified: ub division-by-zero in div<i32> | return i32 5
// CHECK-NEXT: @sampled: unspecified: return i32 5 | ...
// CHECK-NEXT: @exhaustive: unspecified: return i32 40 | return i32 41
// CHECK-NEXT: @uninitialized_storage: ub uninitialized-read in read<i32> at line 35
