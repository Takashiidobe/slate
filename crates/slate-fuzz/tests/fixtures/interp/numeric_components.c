// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu

typedef int V4 __attribute__((ext_vector_type(4)));
typedef int V3 __attribute__((ext_vector_type(3)));
typedef unsigned char U16 __attribute__((vector_size(16)));

static V4 make_vector(int a) { return (V4){a, 20, 30, 40}; }

int complex_parts(void) {
  _Complex double z = __builtin_complex(12.0, 34.0);
  double *imag = &__imag__ z;
  *imag = 30.0;
  return (int)(__real__ z + __imag__ z);
}

int complex_cast(void) {
  _Complex double z = 42;
  _Complex float f = (_Complex float)z;
  return (int)f + (int)__imag__ f;
}

int integer_complex(void) {
  _Complex int z = 30i;
  __real__ z = 12;
  return __real__ z + __imag__ z;
}

int vector_lanes(void) {
  V4 v = make_vector(10);
  int i = v[0] - 9;
  v[i] += 2;
  return v[i] + make_vector(20)[0];
}

int swap_lanes(void) {
  V4 v = make_vector(1);
  v.xy = v.yx;
  return v.x + v.y * 22;
}

int nested_swizzle(void) {
  V4 v = make_vector(2);
  v.zx.yx = v.xw;
  return v.w + v.x;
}

int vector_shuffle(void) {
  V4 a = make_vector(1), b = make_vector(2);
  V4 r = __builtin_shufflevector(a, b, 3, -1, 2, 4);
  return r[0] + r[3];
}

V4 shuffled_result(void) {
  V4 a = make_vector(1);
  return __builtin_shufflevector(a, a, 0, -1, 1, 2);
}

int undefined_shuffle_lane(void) {
  V4 a = make_vector(1);
  return __builtin_shufflevector(a, a, 0, -1, 1, 2)[1];
}

int vector_arithmetic(void) {
  V4 a = {1, 2, 3, 4};
  V4 b = a + 39;
  U16 bytes = (U16)b;
  return bytes[8];
}

static int read_v3(int i) {
  V3 a = {1, 2, 3};
  return a[i];
}

int padded_lane_oob(void) { return read_v3(3); }
int negative_lane_oob(void) { return read_v3(-1); }

// CHECK: @complex_parts: return i32 42
// CHECK-NEXT: @complex_cast: return i32 42
// CHECK-NEXT: @integer_complex: return i32 42
// CHECK-NEXT: @vector_lanes: return i32 42
// CHECK-NEXT: @swap_lanes: return i32 42
// CHECK-NEXT: @nested_swizzle: return i32 42
// CHECK-NEXT: @vector_shuffle: return i32 42
// CHECK-NEXT: @shuffled_result: return bytes[01 00 00 00 ?? ?? ?? ?? 14 00 00 00 1e 00 00 00]
// CHECK-NEXT: @undefined_shuffle_lane: unsupported: read of an undefined vector lane
// CHECK-NEXT: @vector_arithmetic: return i32 42
// CHECK-NEXT: @padded_lane_oob: ub out-of-bounds in lane<i32> at line 73
// CHECK-NEXT: @negative_lane_oob: ub out-of-bounds in lane<i32> at line 73
