static float f32_add_helper(float a, float b) {
  return a + b;
}

float f32_arith(void) {
  float a = 1.5f;
  float b = -2.25f;
  return (a + b) * 4.0f - (b / 0.5f);
}

double f64_arith(void) {
  double a = 1.0;
  double b = 3.0;
  return a / b;
}

float f32_neg_zero(void) {
  float z = 0.0f;
  return -z;
}

float f32_signed_zero_add(void) {
  float pz = 0.0f;
  float nz = -0.0f;
  return nz + pz;
}

float f32_tie_to_even(void) {
  float one = 1.0f;
  float eps = 0x1p-24f;
  float three_eps = 0x1.8p-23f;
  float a = one + eps;
  float b = one + three_eps;
  return (b - one) + (a - one);
}

double f64_inf_nan(void) {
  double z = 0.0;
  return 1.0 / z;
}

double f64_neg_inf(void) {
  double z = 0.0;
  return -1.0 / z;
}

float f32_nan(void) {
  float z = 0.0f;
  return z / z;
}

int f32_compare_nan(void) {
  float z = 0.0f;
  float n = z / z;
  float pz = 0.0f;
  float nz = -0.0f;
  int r = 0;
  r += (n == n) ? 1 : 0;
  r += (n != n) ? 2 : 0;
  r += (n < 1.0f) ? 4 : 0;
  r += (n <= 1.0f) ? 8 : 0;
  r += (n > 1.0f) ? 16 : 0;
  r += (n >= 1.0f) ? 32 : 0;
  r += (pz == nz) ? 64 : 0;
  r += (pz != nz) ? 128 : 0;
  return r;
}

int f64_classify(void) {
  double z = 0.0;
  double inf = 1.0 / z;
  double nan = z / z;
  double sub = 0x1p-1074;
  int r = 0;
  r += __builtin_isnan(nan) ? 1 : 0;
  r += __builtin_isinf(inf) ? 2 : 0;
  r += __builtin_isfinite(1.0) ? 4 : 0;
  r += __builtin_isnormal(1.0) ? 8 : 0;
  r += __builtin_isnormal(sub) ? 16 : 0;
  r += __builtin_signbit(-0.0) ? 32 : 0;
  r += __builtin_signbit(0.0) ? 64 : 0;
  r += (__builtin_fpclassify(0, 1, 2, 3, 4, sub) == 3) ? 128 : 0;
  r += (__builtin_fpclassify(0, 1, 2, 3, 4, -0.0) == 4) ? 256 : 0;
  return r;
}

double float_widen_narrow(void) {
  float a = 0x1.000002p+0f;
  double d = (double)a + 0x1p-50;
  float b = (float)d;
  return (double)b;
}

int float_to_int_trunc(void) {
  double a = 3.9;
  double b = -3.9;
  double c = -0.5;
  return (int)a * 100 + (int)b * 10 + (int)c;
}

float int_to_float_round(void) {
  int i = 16777217;
  unsigned long long u = 18446744073709551615ULL;
  float a = (float)i;
  float b = (float)u;
  return a + b;
}

float f32_call_and_update(void) {
  float x = f32_add_helper(1.25f, 2.5f);
  x += 0.25f;
  x *= 2.0f;
  return x;
}

long double f80_arith(void) {
  long double a = 1.0L;
  long double b = 3.0L;
  return a / b;
}

// CHECK: @f32_arith: return f32 0x3fc00000
// CHECK-NEXT: @f64_arith: return f64 0x3fd5555555555555
// CHECK-NEXT: @f32_neg_zero: return f32 0x80000000
// CHECK-NEXT: @f32_signed_zero_add: return f32 0x00000000
// CHECK-NEXT: @f32_tie_to_even: return f32 0x34800000
// CHECK-NEXT: @f64_inf_nan: return f64 0x7ff0000000000000
// CHECK-NEXT: @f64_neg_inf: return f64 0xfff0000000000000
// CHECK-NEXT: @f32_nan: return f32 nan
// CHECK-NEXT: @f32_compare_nan: return i32 66
// CHECK-NEXT: @f64_classify: return i32 431
// CHECK-NEXT: @float_widen_narrow: return f64 0x3ff0000020000000
// CHECK-NEXT: @float_to_int_trunc: return i32 270
// CHECK-NEXT: @int_to_float_round: return f32 0x5f800000
// CHECK-NEXT: @f32_call_and_update: return f32 0x41000000
// CHECK-NEXT: @f80_arith: return f80 0x3ffdaaaaaaaaaaaaaaab
