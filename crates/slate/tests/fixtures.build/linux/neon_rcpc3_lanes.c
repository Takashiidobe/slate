// SLATE-BUILD-TARGETS: aarch64-unknown-linux-gnu
#include <arm_neon.h>

__attribute__((target("neon,rcpc3"))) static uint64x2_t load_u64q(const uint64_t *p, uint64x2_t v) {
  return vldap1q_lane_u64(p, v, 1);
}

__attribute__((target("neon,rcpc3"))) static int64x1_t load_s64(const int64_t *p, int64x1_t v) {
  return vldap1_lane_s64(p, v, 0);
}

__attribute__((target("neon,rcpc3"))) static float64x2_t load_f64q(const float64_t *p, float64x2_t v) {
  return vldap1q_lane_f64(p, v, 0);
}

__attribute__((target("neon,rcpc3"))) static void store_u64q(uint64_t *p, uint64x2_t v) { vstl1q_lane_u64(p, v, 1); }

__attribute__((target("neon,rcpc3"))) static void store_p64(poly64_t *p, poly64x1_t v) { vstl1_lane_p64(p, v, 0); }

__attribute__((target("neon,rcpc3"))) void rcpc3_lanes(uint64_t *u, int64_t *s, float64_t *f, poly64_t *p) {
  store_u64q(u, load_u64q(u, vld1q_u64(u)));
  vst1_s64(s, load_s64(s, vld1_s64(s)));
  vst1q_f64(f, load_f64q(f, vld1q_f64(f)));
  store_p64(p, vld1_p64(p));
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}
// CHECK-NEXT: #[target_feature(enable = "neon,rcpc3")]
// CHECK-NEXT: unsafe fn load_u64q(
// CHECK-NEXT:     p: *const u64,
// CHECK-NEXT:     v: core::arch::aarch64::uint64x2_t,
// CHECK-NEXT: ) -> core::arch::aarch64::uint64x2_t {
// CHECK-NEXT:     return unsafe { core::arch::aarch64::vldap1q_lane_u64::<{ 1i32 }>(p, v) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,rcpc3")]
// CHECK-NEXT: unsafe fn load_s64(
// CHECK-NEXT:     p: *const i64,
// CHECK-NEXT:     v: core::arch::aarch64::int64x1_t,
// CHECK-NEXT: ) -> core::arch::aarch64::int64x1_t {
// CHECK-NEXT:     return unsafe { core::arch::aarch64::vldap1_lane_s64::<{ 0i32 }>(p, v) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,rcpc3")]
// CHECK-NEXT: unsafe fn load_f64q(
// CHECK-NEXT:     p: *const f64,
// CHECK-NEXT:     v: core::arch::aarch64::float64x2_t,
// CHECK-NEXT: ) -> core::arch::aarch64::float64x2_t {
// CHECK-NEXT:     return unsafe { core::arch::aarch64::vldap1q_lane_f64::<{ 0i32 }>(p, v) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,rcpc3")]
// CHECK-NEXT: unsafe fn store_u64q(p: *mut u64, v: core::arch::aarch64::uint64x2_t) {
// CHECK-NEXT:     unsafe { core::arch::aarch64::vstl1q_lane_u64::<{ 1i32 }>(p, v) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,rcpc3")]
// CHECK-NEXT: unsafe fn store_p64(p: *mut u64, v: core::arch::aarch64::poly64x1_t) {
// CHECK-NEXT:     unsafe { core::arch::aarch64::vstl1_lane_p64::<{ 0i32 }>(p, v) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "neon,rcpc3")]
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn rcpc3_lanes(
// CHECK-NEXT:     u: *mut u64,
// CHECK-NEXT:     s: *mut i64,
// CHECK-NEXT:     f: *mut f64,
// CHECK-NEXT:     p: *mut u64,
// CHECK-NEXT: ) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         store_u64q(
// CHECK-NEXT:             u,
// CHECK-NEXT:             load_u64q(u as *const u64, core::arch::aarch64::vld1q_u64(u as *const u64)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_s64(
// CHECK-NEXT:             s,
// CHECK-NEXT:             load_s64(s as *const i64, core::arch::aarch64::vld1_s64(s as *const i64)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_f64(
// CHECK-NEXT:             f,
// CHECK-NEXT:             load_f64q(f as *const f64, core::arch::aarch64::vld1q_f64(f as *const f64)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { store_p64(p, core::arch::aarch64::vld1_p64(p as *const u64)) };
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
