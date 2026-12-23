// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu -mavx512f -mavx512vl

#include <x86gprintrin.h>

typedef float F4 __attribute__((vector_size(16)));
typedef double D2 __attribute__((vector_size(16)));
typedef float F8 __attribute__((vector_size(32)));
typedef double D8 __attribute__((vector_size(64)));
typedef float F16 __attribute__((vector_size(64)));
typedef int I4 __attribute__((vector_size(16)));
typedef int I8 __attribute__((vector_size(32)));
typedef long long L2 __attribute__((vector_size(16)));
typedef long long L8 __attribute__((vector_size(64)));
typedef short S16 __attribute__((vector_size(32)));

int round_modes(void) {
  F4 v = {2.5f, -2.5f, 3.5f, -0.25f};
  F4 even = __builtin_ia32_roundps(v, 0);
  F4 down = __builtin_ia32_roundps(v, 1);
  F4 up = __builtin_ia32_roundps(v, 2);
  F4 zero = __builtin_ia32_roundps(v, 3);
  return (int)even[0] * 1000 + (int)even[2] * 100 + (int)down[1] * 10 + (int)up[1] + (int)zero[2];
}
int round_scalar(void) {
  D2 r = __builtin_ia32_roundsd((D2){7, 8}, (D2){1.5, 9.5}, 1);
  return (int)r[0] * 10 + (int)r[1];
}
int round_wide(void) {
  F8 r = __builtin_ia32_roundps256((F8){0, 0, 0, 0, 0, 0, 0, 6.75f}, 3);
  return (int)r[7];
}

static double table[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
int gather_masked(void) {
  D8 source = {90, 91, 92, 93, 94, 95, 96, 97};
  I8 index = {8, 7, 6, 5, 4, 3, 2, -1};
  D8 r = __builtin_ia32_gathersiv8df(source, table + 1, index, 0x83, 8);
  return (int)r[0] * 100 + (int)r[1] * 10 + (int)r[7] + (int)r[2] * 1000;
}
int gather_zeroes_upper_lanes(void) {
  int data[4] = {10, 20, 30, 40};
  I4 r = (I4)__builtin_ia32_gather3div4si((I4){1, 2, 3, 4}, data, (L2){3, 1}, 3, 4);
  return r[0] * 100 + r[1] + r[2] + r[3];
}
int gather_out_of_bounds(void) {
  D8 r = __builtin_ia32_gathersiv8df((D8){0}, table, (I8){10}, 0xff, 8);
  return (int)r[0];
}
int gather_skips_masked_lanes(void) {
  D8 r = __builtin_ia32_gathersiv8df((D8){42}, table, (I8){10}, 0xfe, 8);
  return (int)r[0];
}

int scatter_last_lane_wins(void) {
  double out[4] = {0};
  __builtin_ia32_scatterdiv8df(out, 0xf7, (L8){0, 1, 1, 2, 3, 3, 3, 3}, (D8){1, 2, 3, 4, 5, 6, 7, 8}, 8);
  return (int)(out[0] * 1000 + out[1] * 100 + out[2] * 10 + out[3]);
}

int half_to_float(void) {
  S16 halves = {0x3c00, 0x4500, 0x7c00, 0x0001};
  F16 r = __builtin_ia32_vcvtph2ps512_mask(halves, (F16){9, 9, 9, 9, 9}, 0x000f, 4);
  return (int)r[0] * 100 + (int)r[1] * 10 + (r[2] > 1e30f) + (r[3] == 0x1p-24f) + (int)r[4];
}

int time_moves_forward(void) {
  unsigned long long before = __rdtsc();
  return __rdtsc() > before;
}

// CHECK: @round_modes: return i32 2371
// CHECK-NEXT: @round_scalar: return i32 18
// CHECK-NEXT: @round_wide: return i32 6
// CHECK-NEXT: @gather_masked: return i32 92980
// CHECK-NEXT: @gather_zeroes_upper_lanes: return i32 4020
// CHECK-NEXT: @gather_out_of_bounds: ub out-of-bounds in llvm.x86.avx512.gather.dpd.512<vector<f64, 8>> at line 47
// CHECK-NEXT: @gather_skips_masked_lanes: return i32 42
// CHECK-NEXT: @scatter_last_lane_wins: return i32 1308
// CHECK-NEXT: @half_to_float: return i32 161
// CHECK-NEXT: @time_moves_forward: return i32 1
