float add_commutes(float a, float b) {
  return a + b;
}

float add_zero_bug(float x) {
  return x + 0.0f;
}

float eq_self_bug(float x) {
  return x == x ? 1.0f : 0.0f;
}

float nan_payload(void) {
  float z = 0.0f;
  return z / z;
}

float signed_zero_mismatch(void) {
  return 0.0f;
}

float mul_zero_bug(float x) {
  return x * 0.0f;
}

// CHECK: @add_commutes: refines (2289 inputs)
// CHECK-NEXT: @add_zero_bug: violation at (f32 0x80000000): source return f32 0x00000000, target return f32 0x80000000
// CHECK-NEXT: @eq_self_bug: violation at (f32 nan): source return f32 0x00000000, target return f32 0x3f800000
// CHECK-NEXT: @nan_payload: refines (1 inputs)
// CHECK-NEXT: @signed_zero_mismatch: violation at (): source return f32 0x00000000, target return f32 0x80000000
// CHECK-NEXT: @mul_zero_bug: violation at (f32 0x7f800000): source return f32 nan, target return f32 0x00000000
