// SLATE-FILECHECK-DEFINES CHECK
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir -march=armv8-a -mfpu=crypto-neon-fp-armv8 -mfloat-abi=hard

#include <arm_neon.h>

uint8x8x2_t load2(const uint8_t *p) { return vld2_u8(p); }
uint8x8x3_t load3(const uint8_t *p) { return vld3_u8(p); }
uint8x16x4_t load4q(const uint8_t *p) { return vld4q_u8(p); }
poly8x16_t poly(poly64_t a, poly64_t b) {
  poly128_t r = vmull_p64(a, b);
  return vreinterpretq_p8_p128(r);
}

// SLATE-FILECHECK-BEGIN CHECK
// CHECK: fn %[[F2:[0-9]+]] @load2(%[[P2:[0-9]+]] p: ptr<const u8> [c="const uint8_t *"]) -> @type[[T2:[0-9]+]] [linkage=external] [abi=aapcs32_hard_float(scalar) -> native_c] [fallthrough=ub_if_used] [c="uint8x8x2_t(const uint8_t *)"] {
// CHECK: fn %[[F3:[0-9]+]] @load3(%[[P3:[0-9]+]] p: ptr<const u8> [c="const uint8_t *"]) -> @type[[T3:[0-9]+]] [linkage=external] [abi=aapcs32_hard_float(scalar) -> native_c] [fallthrough=ub_if_used] [c="uint8x8x3_t(const uint8_t *)"] {
// CHECK: fn %[[F4:[0-9]+]] @load4q(%[[P4:[0-9]+]] p: ptr<const u8> [c="const uint8_t *"]) -> @type[[T4:[0-9]+]] [linkage=external] [abi=aapcs32_hard_float(scalar) -> native_c] [fallthrough=ub_if_used] [c="uint8x16x4_t(const uint8_t *)"] {
// CHECK: fn %[[FP:[0-9]+]] @poly(%[[PA:[0-9]+]] a: u64 [c="poly64_t"], %[[PB:[0-9]+]] b: u64 [c="poly64_t"]) -> vector<i8, 16> [linkage=external] [abi=aapcs32_hard_float(scalar, scalar) -> direct] [fallthrough=ub_if_used] [c="poly8x16_t(poly64_t, poly64_t)"] {
// SLATE-FILECHECK-END CHECK
