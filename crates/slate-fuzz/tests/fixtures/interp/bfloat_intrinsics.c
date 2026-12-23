// INTERP-ONLY
// INTERP-ARGS: -target aarch64-unknown-linux-gnu -march=armv8.6-a+bf16
#include <arm_neon.h>

static float32x4_t sum(void) { return (float32x4_t){1, 2, 3, 0x1p24f}; }
static bfloat16x8_t left(void) {
  return vreinterpretq_bf16_u16((uint16x8_t){0x3f80, 0x4000, 0x4040, 0x4080, 0x40a0, 0x40c0, 0x3f80, 0x3380});
}
static bfloat16x8_t right(void) {
  return vreinterpretq_bf16_u16((uint16x8_t){0x4000, 0x4040, 0xbf80, 0x3f80, 0x3f00, 0x4000, 0x3f80, 0x3f80});
}
static int digits(float32x4_t v) {
  return (int)(v[0] * 1000 + v[1] * 100 + v[2] * 10) + (v[3] == 0x1.000002p24f) + 2 * (v[3] == 0x1.000002p24f + 2);
}

int dot(void) { return digits(vbfdotq_f32(sum(), left(), right())); }
int multiply_low(void) { return digits(vbfmlalbq_f32(sum(), left(), right())); }
int multiply_high(void) { return digits(vbfmlaltq_f32(sum(), left(), right())); }
int matrix(void) { return digits(vbfmmlaq_f32(sum(), left(), right())); }

// CHECK: @sum: return bytes[00 00 80 3f 00 00 00 40 00 00 40 40 00 00 80 4b]
// CHECK-NEXT: @left: return bytes[80 3f 00 40 40 40 80 40 a0 40 c0 40 80 3f 80 33]
// CHECK-NEXT: @right: return bytes[00 40 40 40 80 bf 80 3f 00 3f 00 40 80 3f 80 3f]
// CHECK-NEXT: @dot: return i32 9476
// CHECK-NEXT: @multiply_low: return i32 2955
// CHECK-NEXT: @multiply_high: return i32 7750
// CHECK-NEXT: @matrix: return i32 11650
