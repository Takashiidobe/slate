// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu

typedef int V4 __attribute__((vector_size(16)));
typedef unsigned char B16 __attribute__((vector_size(16)));
typedef float F4 __attribute__((vector_size(16)));
typedef double D2 __attribute__((vector_size(16)));

static V4 a(void) { return (V4){5, -7, 3, 9}; }
static V4 b(void) { return (V4){-1, 2, 8, 9}; }
static F4 f(void) { return (F4){1.5f, -2.25f, 9.0f, 0.5f}; }
static int digits(V4 v) { return (int)(((v[0] * 31u + v[1]) * 31 + v[2]) * 31 + v[3]); }

int reduce_add(void) { return __builtin_reduce_add(a()); }
int reduce_mul(void) { return __builtin_reduce_mul(a()); }
int reduce_and(void) { return __builtin_reduce_and(a()); }
int reduce_or(void) { return __builtin_reduce_or(a()); }
int reduce_xor(void) { return __builtin_reduce_xor(a()); }
int reduce_max(void) { return __builtin_reduce_max(a()) * 100 + __builtin_reduce_min(a()); }
int reduce_unsigned(void) {
  B16 v = {200, 3, 130, 1, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7};
  return __builtin_reduce_max(v) * 1000 + __builtin_reduce_min(v);
}
int reduce_float(void) {
  return (int)(__builtin_reduce_max(f()) * 100 + __builtin_reduce_min(f()) * 4);
}
int reduce_wraps(void) {
  B16 v = {200, 100, 50};
  return __builtin_reduce_add(v);
}

int elementwise_max(void) { return digits(__builtin_elementwise_max(a(), b())); }
int elementwise_min(void) { return digits(__builtin_elementwise_min(a(), b())); }
int elementwise_popcount(void) { return digits(__builtin_elementwise_popcount(a())); }
int elementwise_fshl(void) {
  return digits(__builtin_elementwise_fshl(a(), b(), (V4){1, 33, 0, 4}));
}
int elementwise_fshr(void) {
  return digits(__builtin_elementwise_fshr(a(), b(), (V4){1, 33, 0, 4}));
}
int elementwise_sqrt(void) {
  D2 v = __builtin_elementwise_sqrt((D2){2.0, 6.25});
  return v[1] == 2.5 && v[0] == 0x1.6a09e667f3bcdp+0;
}
int elementwise_fma(void) {
  D2 v = __builtin_elementwise_fma((D2){0x1p-30 + 1, 3}, (D2){0x1p-30 + 1, 4}, (D2){-1, 5});
  return v[0] == 0x1p-29 + 0x1p-60 && v[1] == 17;
}
int not_a_number(void) {
  F4 n = {__builtin_nanf(""), 1, 2, 3};
  F4 m = {4, 4, -4, 4};
  F4 propagates = __builtin_elementwise_maximum(n, m);
  F4 ignores = __builtin_elementwise_maximumnum(n, m);
  return (propagates[0] != propagates[0]) * 10 + (ignores[0] == 4) + (int)ignores[2] * 100;
}

// CHECK: @a: return bytes[05 00 00 00 f9 ff ff ff 03 00 00 00 09 00 00 00]
// CHECK-NEXT: @b: return bytes[ff ff ff ff 02 00 00 00 08 00 00 00 09 00 00 00]
// CHECK-NEXT: @f: return bytes[00 00 c0 3f 00 00 10 c0 00 00 10 41 00 00 00 3f]
// CHECK-NEXT: @reduce_add: return i32 10
// CHECK-NEXT: @reduce_mul: return i32 -945
// CHECK-NEXT: @reduce_and: return i32 1
// CHECK-NEXT: @reduce_or: return i32 -1
// CHECK-NEXT: @reduce_xor: return i32 -10
// CHECK-NEXT: @reduce_max: return i32 893
// CHECK-NEXT: @reduce_unsigned: return i32 200001
// CHECK-NEXT: @reduce_float: return i32 891
// CHECK-NEXT: @reduce_wraps: return i32 94
// CHECK-NEXT: @elementwise_max: return i32 151134
// CHECK-NEXT: @elementwise_min: return i32 -36416
// CHECK-NEXT: @elementwise_popcount: return i32 88476
// CHECK-NEXT: @elementwise_fshl: return i32 314484
// CHECK-NEXT: @elementwise_fshr: return i32 268406874
// CHECK-NEXT: @elementwise_sqrt: return i32 1
// CHECK-NEXT: @elementwise_fma: return i32 1
// CHECK-NEXT: @not_a_number: return i32 211
