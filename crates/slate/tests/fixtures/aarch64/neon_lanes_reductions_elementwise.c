#include <arm_neon.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static float f32_in[2][4] = {
    {1.5f, -0.0f, 3.25f, -7.0f},
    {0.0f, -2.5f, 1e30f, -1e-40f},
};
static double f64_in[2][2] = {{-0.0, 2.0}, {0.0, -3.5}};
static int8_t s8_in[2][16] = {
    {-128, 127, -1, 0, 5, -6, 7, -8, 100, -100, 64, -64, 1, 2, 3, -127},
    {127, -128, 1, -1, -5, 6, -7, 8, 100, 100, -65, 63, -2, -3, 4, 126},
};
static uint8_t u8_in[16] = {255, 0, 1, 254, 128, 127, 3, 9, 200, 17, 33, 99, 250, 251, 252, 253};
static int16_t s16_in[2][8] = {{-32768, 32767, -1, 0, 1000, -1000, 7, -7},
                               {32767, -32768, 2, -2, -30000, 30000, 0, 1}};
static uint16_t u16_in[2][8] = {{65535, 0, 1, 65534, 32768, 32767, 3, 9},
                                {1, 65535, 65535, 2, 40000, 30000, 0, 9}};
static int32_t s32_in[2][4] = {{INT32_MIN, INT32_MAX, -1, 7}, {-5, INT32_MAX, INT32_MIN, 7}};
static uint32_t u32_in[2][4] = {{UINT32_MAX, 0, 1, 3000000000u}, {1, UINT32_MAX, 2, 1294967296u}};
static uint64_t u64_in[2][2] = {{UINT64_MAX, 5}, {7, 10}};

static void show_f32(const char *name, float32x4_t v) {
    uint32_t bits[4];
    memcpy(bits, &v, sizeof bits);
    printf("%s %08x %08x %08x %08x\n", name, bits[0], bits[1], bits[2], bits[3]);
}

static void show_f64(const char *name, float64x2_t v) {
    uint64_t bits[2];
    memcpy(bits, &v, sizeof bits);
    printf("%s %016llx %016llx\n", name, (unsigned long long)bits[0], (unsigned long long)bits[1]);
}

static void show_bytes(const char *name, const void *data, size_t size) {
    const unsigned char *bytes = data;
    printf("%s ", name);
    for (size_t i = 0; i < size; i++)
        printf("%02x", bytes[i]);
    printf("\n");
}

static void show_scalar_f32(const char *name, float value) {
    uint32_t bits;
    memcpy(&bits, &value, sizeof bits);
    printf("%s %08x\n", name, bits);
}

static void show_scalar_f64(const char *name, double value) {
    uint64_t bits;
    memcpy(&bits, &value, sizeof bits);
    printf("%s %016llx\n", name, (unsigned long long)bits);
}

#define SHOW(name, v) show_bytes(name, &(v), sizeof(v))

int main(void) {
    float32x4_t fa, fb, fc;
    float64x2_t da, db;
    int8x16_t sa, sb;
    uint8x16_t ua;
    int16x8_t ha, hb;
    uint16x8_t wa, wb;
    int32x4_t ia, ib;
    uint32x4_t ja, jb;
    uint64x2_t qa, qb;
    memcpy(&fa, f32_in[0], sizeof fa);
    memcpy(&fb, f32_in[1], sizeof fb);
    memcpy(&da, f64_in[0], sizeof da);
    memcpy(&db, f64_in[1], sizeof db);
    memcpy(&sa, s8_in[0], sizeof sa);
    memcpy(&sb, s8_in[1], sizeof sb);
    memcpy(&ua, u8_in, sizeof ua);
    memcpy(&ha, s16_in[0], sizeof ha);
    memcpy(&hb, s16_in[1], sizeof hb);
    memcpy(&wa, u16_in[0], sizeof wa);
    memcpy(&wb, u16_in[1], sizeof wb);
    memcpy(&ia, s32_in[0], sizeof ia);
    memcpy(&ib, s32_in[1], sizeof ib);
    memcpy(&ja, u32_in[0], sizeof ja);
    memcpy(&jb, u32_in[1], sizeof jb);
    memcpy(&qa, u64_in[0], sizeof qa);
    memcpy(&qb, u64_in[1], sizeof qb);

    float nan_lanes[4] = {NAN, 1.0f, -NAN, 2.0f};
    memcpy(&fc, nan_lanes, sizeof fc);
    double nan_doubles[2] = {NAN, -1.0};
    float64x2_t dn;
    memcpy(&dn, nan_doubles, sizeof dn);

    show_scalar_f32("lane_f32", vgetq_lane_f32(fa, 2));
    show_scalar_f64("lane_f64", vgetq_lane_f64(da, 0));
    printf("lane_s8 %d %d\n", vgetq_lane_s8(sa, 0), vgetq_lane_s8(sa, 15));
    printf("lane_u16 %u\n", vgetq_lane_u16(wa, 0));
    printf("lane_s32 %d\n", vgetq_lane_s32(ia, 0));
    printf("lane_u64 %llu %lld\n", (unsigned long long)vgetq_lane_u64(qa, 0),
           (long long)vgetq_lane_s64(vreinterpretq_s64_u64(qa), 0));
    printf("lane_u32 %u\n", vgetq_lane_u32(ja, 3));

    show_scalar_f32("addv_f32", vaddvq_f32(fa));
    show_scalar_f32("addv_f32_big", vaddvq_f32(fb));
    show_scalar_f64("addv_f64", vaddvq_f64(db));
    printf("addv_u16 %u\n", vaddvq_u16(wa));
    printf("addv_u32 %u\n", vaddvq_u32(ja));
    printf("addv_u64 %llu\n", (unsigned long long)vaddvq_u64(qa));
    printf("addlv_u8 %u\n", vaddlvq_u8(ua));
    printf("addlv_u16 %u\n", vaddlvq_u16(wa));

    show_scalar_f32("maxv_f32", vmaxvq_f32(fa));
    show_scalar_f32("maxv_f32_nan", vmaxvq_f32(fc));
    show_scalar_f32("minv_f32", vminvq_f32(fb));
    show_scalar_f64("maxv_f64", vmaxvq_f64(da));
    show_scalar_f64("minv_f64_nan", vminvq_f64(dn));
    show_scalar_f32("maxnmv_f32_nan", vmaxnmvq_f32(fc));
    show_scalar_f32("minnmv_f32_nan", vminnmvq_f32(fc));
    show_scalar_f64("maxnmv_f64_nan", vmaxnmvq_f64(dn));
    show_scalar_f64("minnmv_f64", vminnmvq_f64(db));
    printf("maxv_s8 %d minv_s8 %d\n", vmaxvq_s8(sa), vminvq_s8(sb));
    printf("maxv_s16 %d minv_s16 %d\n", vmaxvq_s16(ha), vminvq_s16(hb));
    printf("maxv_s32 %d minv_s32 %d\n", vmaxvq_s32(ia), vminvq_s32(ib));
    printf("maxv_u8 %u minv_u8 %u\n", vmaxvq_u8(ua), vminvq_u8(ua));
    printf("maxv_u16 %u minv_u16 %u\n", vmaxvq_u16(wa), vminvq_u16(wb));
    printf("maxv_u32 %u minv_u32 %u\n", vmaxvq_u32(ja), vminvq_u32(jb));

    uint32x4_t select = {0xffffffffu, 0, 0xffff0000u, 0x0000ffffu};
    show_f32("bsl_f32", vbslq_f32(select, fa, fb));
    uint8x16_t bsl_u8 = vbslq_u8(ua, vreinterpretq_u8_s8(sa), vreinterpretq_u8_s8(sb));
    SHOW("bsl_u8", bsl_u8);

    int8x16_t abs_s8 = vabsq_s8(sa);
    SHOW("abs_s8", abs_s8);
    int32x4_t abs_s32 = vabsq_s32(ia);
    SHOW("abs_s32", abs_s32);
    show_f64("abs_f64", vabsq_f64(da));
    show_f32("abs_f32_nan", vabsq_f32(fc));

    uint16x8_t max_u16 = vmaxq_u16(wa, wb);
    SHOW("max_u16", max_u16);
    int32x4_t max_s32 = vmaxq_s32(ia, ib);
    SHOW("max_s32", max_s32);
    int8x16_t min_s8 = vminq_s8(sa, sb);
    SHOW("min_s8", min_s8);
    uint32x4_t min_u32 = vminq_u32(ja, jb);
    SHOW("min_u32", min_u32);
    show_f32("max_f32_nan", vmaxq_f32(fa, fc));
    show_f32("max_f32_zero", vmaxq_f32(fa, fb));
    show_f64("min_f64", vminq_f64(da, db));
    show_f32("maxnm_f32_nan", vmaxnmq_f32(fa, fc));
    show_f32("minnm_f32_nan", vminnmq_f32(fc, fb));
    show_f64("maxnm_f64", vmaxnmq_f64(dn, db));
    show_f64("minnm_f64", vminnmq_f64(da, db));

    int8x16_t qadd_s8 = vqaddq_s8(sa, sb);
    SHOW("qadd_s8", qadd_s8);
    uint32x4_t qadd_u32 = vqaddq_u32(ja, jb);
    SHOW("qadd_u32", qadd_u32);
    int16x8_t qsub_s16 = vqsubq_s16(ha, hb);
    SHOW("qsub_s16", qsub_s16);
    uint64x2_t qsub_u64 = vqsubq_u64(qb, qa);
    SHOW("qsub_u64", qsub_u64);
    uint8x16_t qadd_u8 = vqaddq_u8(ua, ua);
    SHOW("qadd_u8", qadd_u8);

    show_f32("fma_f32", vfmaq_f32(fa, fb, fa));
    show_f64("fma_f64", vfmaq_f64(da, db, da));
    show_f32("sqrt_f32", vsqrtq_f32(vabsq_f32(fa)));
    show_f64("sqrt_f64", vsqrtq_f64(db));

    uint32x4_t cagt_f32 = vcagtq_f32(fa, fb);
    SHOW("cagt_f32", cagt_f32);
    uint32x4_t cagt_nan = vcagtq_f32(fc, fa);
    SHOW("cagt_nan", cagt_nan);
    uint64x2_t cagt_f64 = vcagtq_f64(da, db);
    SHOW("cagt_f64", cagt_f64);
    return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW {
// CHECK-NEXT:     ($name:expr, $v:expr) => {
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!($v) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut f32_in: {{\[\[}}f32; 4]; 2] = [
// CHECK-NEXT:     [1.5f32, -0.0f32, 3.25f32, -7.0f32],
// CHECK-NEXT:     [0.0f32, -2.5f32, 1e30f32, -1e-40f32],
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: static mut f64_in: {{\[\[}}f64; 2]; 2] = {{\[\[}}-0.0f64, 2.0f64], [0.0f64, -3.5f64]];
// CHECK-EMPTY:
// CHECK-NEXT: static mut s8_in: {{\[\[}}i8; 16]; 2] = [
// CHECK-NEXT:     [-128, 127, -1, 0, 5, -6, 7, -8, 100, -100, 64, -64, 1, 2, 3, -127],
// CHECK-NEXT:     [127, -128, 1, -1, -5, 6, -7, 8, 100, 100, -65, 63, -2, -3, 4, 126],
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: static mut u8_in: [u8; 16] = [
// CHECK-NEXT:     255, 0, 1, 254, 128, 127, 3, 9, 200, 17, 33, 99, 250, 251, 252, 253,
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: static mut s16_in: {{\[\[}}i16; 8]; 2] = [
// CHECK-NEXT:     [-32768, 32767, -1, 0, 1000, -1000, 7, -7],
// CHECK-NEXT:     [32767, -32768, 2, -2, -30000, 30000, 0, 1],
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: static mut u16_in: {{\[\[}}u16; 8]; 2] = [
// CHECK-NEXT:     [65535, 0, 1, 65534, 32768, 32767, 3, 9],
// CHECK-NEXT:     [1, 65535, 65535, 2, 40000, 30000, 0, 9],
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: static mut s32_in: {{\[\[}}i32; 4]; 2] = [
// CHECK-NEXT:     [-2147483647i32 - 1i32, 2147483647, -1, 7],
// CHECK-NEXT:     [-5, 2147483647, -2147483647i32 - 1i32, 7],
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: static mut u32_in: {{\[\[}}u32; 4]; 2] = [
// CHECK-NEXT:     [4294967295, 0, 1, 3000000000],
// CHECK-NEXT:     [1, 4294967295, 2, 1294967296],
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: static mut u64_in: {{\[\[}}u64; 2]; 2] = {{\[\[}}18446744073709551615, 5], [7, 10]];
// CHECK-EMPTY:
// CHECK-NEXT: fn show_f32(name: *const u8, mut v: core::simd::Simd<f32, 4>) {
// CHECK-NEXT:     let mut bits: [u32; 4] = [0u32; 4];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(v) as *const u8,
// CHECK-NEXT:             bits.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             (core::mem::size_of::<[u32; 4]>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %08x %08x %08x %08x\n".as_ptr(),
// CHECK-NEXT:             name,
// CHECK-NEXT:             bits[0],
// CHECK-NEXT:             bits[1],
// CHECK-NEXT:             bits[2],
// CHECK-NEXT:             bits[3],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show_f64(name: *const u8, mut v: core::simd::Simd<f64, 2>) {
// CHECK-NEXT:     let mut bits: [u64; 2] = [0u64; 2];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(v) as *const u8,
// CHECK-NEXT:             bits.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             (core::mem::size_of::<[u64; 2]>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %016llx %016llx\n".as_ptr(),
// CHECK-NEXT:             name,
// CHECK-NEXT:             bits[0] as u64,
// CHECK-NEXT:             bits[1] as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show_bytes(name: *const u8, data: *const (), size: u64) {
// CHECK-NEXT:     let bytes: *const u8 = data as *const u8;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s ".as_ptr(), name) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     for i in 0..size {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"%02x".as_ptr(), *bytes.add(i as usize) as i32)
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("");
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show_scalar_f32(name: *const u8, mut value: f32) {
// CHECK-NEXT:     let mut bits: u32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(bits) as *mut u8,
// CHECK-NEXT:             (core::mem::size_of::<u32>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s %08x\n".as_ptr(), name, bits) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn show_scalar_f64(name: *const u8, mut value: f64) {
// CHECK-NEXT:     let mut bits: u64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(bits) as *mut u8,
// CHECK-NEXT:             (core::mem::size_of::<u64>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%s %016llx\n".as_ptr(), name, bits as u64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut fa: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut fb: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut fc: core::simd::Simd<f32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut da: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut db: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut sa: core::simd::Simd<i8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut sb: core::simd::Simd<i8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut ua: core::simd::Simd<u8, 16> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut ha: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut hb: core::simd::Simd<i16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut wa: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut wb: core::simd::Simd<u16, 8> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut ia: core::simd::Simd<i32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut ib: core::simd::Simd<i32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut ja: core::simd::Simd<u32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut jb: core::simd::Simd<u32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut qa: core::simd::Simd<u64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut qb: core::simd::Simd<u64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(f32_in[0]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(fa) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(f32_in[1]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(fb) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(f64_in[0]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(da) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(f64_in[1]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(db) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(s8_in[0]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(sa) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(s8_in[1]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(sb) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(u8_in) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(ua) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(s16_in[0]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(ha) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(s16_in[1]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(hb) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(u16_in[0]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(wa) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(u16_in[1]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(wb) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(s32_in[0]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(ia) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(s32_in[1]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(ib) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(u32_in[0]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(ja) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(u32_in[1]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(jb) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(u64_in[0]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(qa) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             (core::ptr::addr_of_mut!(u64_in[1]) as *const ()) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(qb) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut nan_lanes: [f32; 4] = [
// CHECK-NEXT:         f32::from_bits(0x7fc00000), 1.0f32, -f32::from_bits(0x7fc00000), 2.0f32,
// CHECK-NEXT:     ];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             nan_lanes.as_mut_ptr() as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(fc) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut nan_doubles: [f64; 2] = [f32::from_bits(0x7fc00000) as f64, -1.0f64];
// CHECK-NEXT:     let mut dn: core::simd::Simd<f64, 2> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             nan_doubles.as_mut_ptr() as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(dn) as *mut u8,
// CHECK-NEXT:             16 as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_scalar_f32(
// CHECK-NEXT:         c"lane_f32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f32::<{ (2i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_scalar_f64(
// CHECK-NEXT:         c"lane_f64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_f64::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     da,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "lane_s8 {} {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_s8::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     sa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_s8::<{ (15i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     sa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"lane_u16 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u16::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     wa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "lane_s32 {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_s32::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     ia,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"lane_u64 %llu %lld\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u64::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                     qa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as u64,
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_s64::<{ (0i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::aarch64::int64x2_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::int64x2_t, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpretq_s64_u64(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                                 qa,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"lane_u32 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vgetq_lane_u32::<{ (3i32) as i32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     ja,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     show_scalar_f32(
// CHECK-NEXT:         c"addv_f32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vaddvq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_scalar_f32(
// CHECK-NEXT:         c"addv_f32_big".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vaddvq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_scalar_f64(
// CHECK-NEXT:         c"addv_f64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vaddvq_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     db,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"addv_u16 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vaddvq_u16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     wa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"addv_u32 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vaddvq_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     ja,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"addv_u64 %llu\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vaddvq_u64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                     qa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"addlv_u8 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vaddlvq_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     ua,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"addlv_u16 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vaddlvq_u16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     wa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     show_scalar_f32(
// CHECK-NEXT:         c"maxv_f32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vmaxvq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_scalar_f32(
// CHECK-NEXT:         c"maxv_f32_nan".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vmaxvq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fc,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_scalar_f32(
// CHECK-NEXT:         c"minv_f32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vminvq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_scalar_f64(
// CHECK-NEXT:         c"maxv_f64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vmaxvq_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     da,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_scalar_f64(
// CHECK-NEXT:         c"minv_f64_nan".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vminvq_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     dn,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_scalar_f32(
// CHECK-NEXT:         c"maxnmv_f32_nan".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vmaxnmvq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fc,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_scalar_f32(
// CHECK-NEXT:         c"minnmv_f32_nan".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vminnmvq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fc,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_scalar_f64(
// CHECK-NEXT:         c"maxnmv_f64_nan".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vmaxnmvq_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     dn,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_scalar_f64(
// CHECK-NEXT:         c"minnmv_f64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vminnmvq_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     db,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "maxv_s8 {} minv_s8 {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vmaxvq_s8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     sa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vminvq_s8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     sb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "maxv_s16 {} minv_s16 {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vmaxvq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     ha,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vminvq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     hb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "maxv_s32 {} minv_s32 {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vmaxvq_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     ia,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::aarch64::vminvq_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     ib,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"maxv_u8 %u minv_u8 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vmaxvq_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     ua,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:             core::arch::aarch64::vminvq_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     ua,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"maxv_u16 %u minv_u16 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vmaxvq_u16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     wa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:             core::arch::aarch64::vminvq_u16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     wb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"maxv_u32 %u minv_u32 %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::aarch64::vmaxvq_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     ja,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:             core::arch::aarch64::vminvq_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     jb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let select: core::simd::Simd<u32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [0xffffffffu32, 0u32, 0xffff0000u32, 0x0000ffffu32],
// CHECK-NEXT:     );
// CHECK-NEXT:     show_f32(
// CHECK-NEXT:         c"bsl_f32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vbslq_f32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                         select,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fa,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fb,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut bsl_u8: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vbslq_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     ua,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpretq_u8_s8(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                                 sa,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::arch::aarch64::vreinterpretq_u8_s8(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                                 sb,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"bsl_u8".as_ptr() as *mut u8, bsl_u8);
// CHECK-NEXT:     let mut abs_s8: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vabsq_s8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     sa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"abs_s8".as_ptr() as *mut u8, abs_s8);
// CHECK-NEXT:     let mut abs_s32: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vabsq_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     ia,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"abs_s32".as_ptr() as *mut u8, abs_s32);
// CHECK-NEXT:     show_f64(
// CHECK-NEXT:         c"abs_f64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vabsq_f64(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                         da,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_f32(
// CHECK-NEXT:         c"abs_f32_nan".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vabsq_f32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fc,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut max_u16: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint16x8_t, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vmaxq_u16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     wa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u16, 8>, core::arch::aarch64::uint16x8_t>(
// CHECK-NEXT:                     wb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"max_u16".as_ptr() as *mut u8, max_u16);
// CHECK-NEXT:     let mut max_s32: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vmaxq_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     ia,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     ib,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"max_s32".as_ptr() as *mut u8, max_s32);
// CHECK-NEXT:     let mut min_s8: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vminq_s8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     sa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     sb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"min_s8".as_ptr() as *mut u8, min_s8);
// CHECK-NEXT:     let mut min_u32: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vminq_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     ja,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     jb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"min_u32".as_ptr() as *mut u8, min_u32);
// CHECK-NEXT:     show_f32(
// CHECK-NEXT:         c"max_f32_nan".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vmaxq_f32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fa,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fc,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_f32(
// CHECK-NEXT:         c"max_f32_zero".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vmaxq_f32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fa,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fb,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_f64(
// CHECK-NEXT:         c"min_f64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vminq_f64(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                         da,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                         db,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_f32(
// CHECK-NEXT:         c"maxnm_f32_nan".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vmaxnmq_f32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fa,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fc,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_f32(
// CHECK-NEXT:         c"minnm_f32_nan".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vminnmq_f32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fc,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fb,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_f64(
// CHECK-NEXT:         c"maxnm_f64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vmaxnmq_f64(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                         dn,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                         db,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_f64(
// CHECK-NEXT:         c"minnm_f64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vminnmq_f64(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                         da,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                         db,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut qadd_s8: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vqaddq_s8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     sa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                     sb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"qadd_s8".as_ptr() as *mut u8, qadd_s8);
// CHECK-NEXT:     let mut qadd_u32: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vqaddq_u32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     ja,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                     jb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"qadd_u32".as_ptr() as *mut u8, qadd_u32);
// CHECK-NEXT:     let mut qsub_s16: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vqsubq_s16(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     ha,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                     hb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"qsub_s16".as_ptr() as *mut u8, qsub_s16);
// CHECK-NEXT:     let mut qsub_u64: core::simd::Simd<u64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint64x2_t, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vqsubq_u64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                     qb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                     qa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"qsub_u64".as_ptr() as *mut u8, qsub_u64);
// CHECK-NEXT:     let mut qadd_u8: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vqaddq_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     ua,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     ua,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"qadd_u8".as_ptr() as *mut u8, qadd_u8);
// CHECK-NEXT:     show_f32(
// CHECK-NEXT:         c"fma_f32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vfmaq_f32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fa,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fb,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         fa,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_f64(
// CHECK-NEXT:         c"fma_f64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vfmaq_f64(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                         da,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                         db,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                         da,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_f32(
// CHECK-NEXT:         c"sqrt_f32".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vsqrtq_f32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                             core::arch::aarch64::vabsq_f32(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                                     fa,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     show_f64(
// CHECK-NEXT:         c"sqrt_f64".as_ptr(),
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vsqrtq_f64(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                         db,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut cagt_f32: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcagtq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fb,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"cagt_f32".as_ptr() as *mut u8, cagt_f32);
// CHECK-NEXT:     let mut cagt_nan: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vcagtq_f32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fc,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                     fa,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"cagt_nan".as_ptr() as *mut u8, cagt_nan);
// CHECK-NEXT:     let mut cagt_f64: core::simd::Simd<u64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint64x2_t, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vcagtq_f64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     da,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                     db,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"cagt_f64".as_ptr() as *mut u8, cagt_f64);
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
