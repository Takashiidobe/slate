// INTERP-ONLY
float f16_arith(void) {
  _Float16 a = (_Float16)1.5f;
  _Float16 b = (_Float16)0.25f;
  return (float)(a + b);
}

float f16_subnormal(void) {
  _Float16 a = (_Float16)0x1p-24f;
  return (float)a;
}

float bf16_arith(void) {
  __bf16 a = (__bf16)1.5f;
  __bf16 b = (__bf16)0.25f;
  return (float)(a + b);
}

int f128_arith(void) {
  __float128 a = (__float128)1.0;
  __float128 b = (__float128)0x1p-100;
  __float128 c = a + b;
  return c > a ? 1 : 0;
}

int f32_to_i32_nan_ub(void) {
  float z = 0.0f;
  float n = z / z;
  return (int)n;
}

int f32_to_i32_inf_ub(void) {
  float z = 0.0f;
  float inf = 1.0f / z;
  return (int)inf;
}

int f32_to_i32_range_ub(void) {
  float big = 0x1p40f;
  return (int)big;
}

int f32_to_u32_neg_ub(void) {
  float neg = -1.0f;
  return (unsigned int)neg;
}

// CHECK: @f16_arith: return f32 0x3fe00000
// CHECK-NEXT: @f16_subnormal: return f32 0x33800000
// CHECK-NEXT: @bf16_arith: return f32 0x3fe00000
// CHECK-NEXT: @f128_arith: return i32 1
// CHECK-NEXT: @f32_to_i32_nan_ub: ub float-to-int-overflow in float_to_int<i32> at line 29
// CHECK-NEXT: @f32_to_i32_inf_ub: ub float-to-int-overflow in float_to_int<i32> at line 35
// CHECK-NEXT: @f32_to_i32_range_ub: ub float-to-int-overflow in float_to_int<i32> at line 40
// CHECK-NEXT: @f32_to_u32_neg_ub: ub float-to-int-overflow in float_to_int<u32> at line 45
