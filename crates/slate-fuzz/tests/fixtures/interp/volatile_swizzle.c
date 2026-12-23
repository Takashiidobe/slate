// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu

typedef int V4 __attribute__((ext_vector_type(4)));
typedef int V2 __attribute__((ext_vector_type(2)));

volatile V4 shared = {1, 2, 3, 4};

int read_reordered(void) {
  V2 pair = shared.wx;
  return pair.x * 10 + pair.y;
}

int read_nested(void) {
  V2 pair = shared.wzyx.xz;
  return pair.x * 10 + pair.y;
}

int write_reordered(void) {
  shared.zx = (V2){7, 9};
  return shared.x * 1000 + shared.y * 100 + shared.z * 10 + shared.w;
}

int write_nested(void) {
  shared.hi.yx = (V2){7, 9};
  return shared.x * 1000 + shared.y * 100 + shared.z * 10 + shared.w;
}

// CHECK: @read_reordered: return i32 41
// CHECK-NEXT: @read_nested: return i32 42
// CHECK-NEXT: @write_reordered: return i32 9274
// CHECK-NEXT: @write_nested: return i32 1297
