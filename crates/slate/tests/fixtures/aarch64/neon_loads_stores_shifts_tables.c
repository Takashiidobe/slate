#include <arm_neon.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static float f32_buf[13] = {1.5f, -0.0f, 3.25f, -7.0f, 0.0f, -2.5f, 1e30f,
                            -1e-40f, 9.0f, 10.0f, 11.0f, 12.0f, 13.0f};
static double f64_buf[5] = {-0.0, 2.0, 0.0, -3.5, 4.0};
static uint8_t u8_buf[48];
static int16_t s16_buf[17];
static int32_t s32_buf[9] = {INT32_MIN, INT32_MAX, -1, 7, -5, 3, 2, 1, 0};
static uint64_t u64_buf[3] = {UINT64_MAX, 5, 0x8000000000000000ull};
static int8_t shift_counts[16] = {0, 1, -1, 7, -7, 8, -8, 9, -9, 64, -64, 127, -128, 3, -3, 2};
static int32_t shift32_counts[4] = {-31, 33, -32, 31};
static int16_t shift16_counts[8] = {-16, 16, -15, 15, 0, -1, 17, -17};

static void show_bytes(const char *name, const void *data, size_t size) {
    const unsigned char *bytes = data;
    printf("%s ", name);
    for (size_t i = 0; i < size; i++)
        printf("%02x", bytes[i]);
    printf("\n");
}

#define SHOW(name, value)                                                                          \
    do {                                                                                           \
        __typeof__(value) shown = (value);                                                         \
        show_bytes(name, &shown, sizeof shown);                                                    \
    } while (0)

static int calls;

static const float *next_f32(const float *p) {
    calls++;
    return p;
}

static void loads(void) {
    SHOW("vld1q_f32+1", vld1q_f32(f32_buf + 1));
    SHOW("vld1q_f64+1", vld1q_f64(f64_buf + 1));
    SHOW("vld1q_u8+3", vld1q_u8(u8_buf + 3));
    SHOW("vld1q_s16+1", vld1q_s16(s16_buf + 1));
    SHOW("vld1q_u64+1", vld1q_u64(u64_buf + 1));
    SHOW("vld1_s32+1", vld1_s32(s32_buf + 1));
    SHOW("vld1_u8+5", vld1_u8(u8_buf + 5));
    SHOW("vld1_s16+3", vld1_s16(s16_buf + 3));

    float32x4_t base = vld1q_f32(f32_buf + 8);
    SHOW("vld1q_lane_f32", vld1q_lane_f32(f32_buf + 7, base, 2));
    SHOW("vld1q_lane_s16", vld1q_lane_s16(s16_buf + 5, vld1q_s16(s16_buf), 7));
    SHOW("vld1_lane_s32", vld1_lane_s32(s32_buf, vld1_s32(s32_buf + 2), 1));
    SHOW("vld1q_lane_u64", vld1q_lane_u64(u64_buf + 2, vld1q_u64(u64_buf), 0));

    float32x4x2_t pair = vld2q_f32(next_f32(f32_buf + 1));
    SHOW("vld2q_f32.0", pair.val[0]);
    SHOW("vld2q_f32.1", pair.val[1]);
    uint8x16x2_t bytes = vld2q_u8(u8_buf + 1);
    SHOW("vld2q_u8.0", bytes.val[0]);
    SHOW("vld2q_u8.1", bytes.val[1]);
    int16x8x2_t words = vld2q_s16(s16_buf + 1);
    SHOW("vld2q_s16.0", words.val[0]);
    SHOW("vld2q_s16.1", words.val[1]);
    printf("calls %d\n", calls);
}

static void stores(void) {
    uint8_t out[80];
    memset(out, 0xee, sizeof out);
    vst1q_f32((float *)(out + 4), vld1q_f32(f32_buf));
    vst1q_u8(out + 21, vld1q_u8(u8_buf + 7));
    vst1_s16((int16_t *)(out + 38), vld1_s16(s16_buf + 2));
    vst1q_lane_s32((int32_t *)(out + 48), vld1q_s32(s32_buf), 3);
    vst1q_lane_f64((double *)(out + 56), vld1q_f64(f64_buf + 2), 1);
    vst1_lane_u8(out + 47, vld1_u8(u8_buf + 9), 6);
    vst1q_lane_u64((uint64_t *)(out + 64), vld1q_u64(u64_buf + 1), 1);
    show_bytes("stores", out, sizeof out);

    float f32_out[9];
    memset(f32_out, 0, sizeof f32_out);
    float32x4x2_t pair = {{vld1q_f32(f32_buf), vld1q_f32(f32_buf + 4)}};
    vst2q_f32(f32_out + 1, pair);
    show_bytes("vst2q_f32", f32_out, sizeof f32_out);

    uint8_t u8_out[33];
    memset(u8_out, 0, sizeof u8_out);
    uint8x16x2_t bytes = {{vld1q_u8(u8_buf), vld1q_u8(u8_buf + 16)}};
    vst2q_u8(u8_out + 1, bytes);
    show_bytes("vst2q_u8", u8_out, sizeof u8_out);

    int16_t s16_out[17];
    memset(s16_out, 0, sizeof s16_out);
    int16x8x2_t words = {{vld1q_s16(s16_buf), vld1q_s16(s16_buf + 8)}};
    vst2q_s16(s16_out + 1, words);
    show_bytes("vst2q_s16", s16_out, sizeof s16_out);
}

static void shifts(void) {
    int32x4_t s32 = vld1q_s32(s32_buf);
    uint32x4_t u32 = vreinterpretq_u32_s32(s32);
    int8x16_t s8 = vld1q_s8((const int8_t *)u8_buf + 20);
    uint8x16_t u8 = vld1q_u8(u8_buf + 20);
    int16x8_t s16 = vld1q_s16(s16_buf + 1);
    uint64x2_t u64 = vld1q_u64(u64_buf);

    SHOW("vshrq_n_s32 1", vshrq_n_s32(s32, 1));
    SHOW("vshrq_n_s32 31", vshrq_n_s32(s32, 31));
    SHOW("vshrq_n_s32 32", vshrq_n_s32(s32, 32));
    SHOW("vshrq_n_u32 32", vshrq_n_u32(u32, 32));
    SHOW("vshrq_n_u32 5", vshrq_n_u32(u32, 5));
    SHOW("vshrq_n_s8 8", vshrq_n_s8(s8, 8));
    SHOW("vshrq_n_u8 3", vshrq_n_u8(u8, 3));
    SHOW("vshrq_n_s16 9", vshrq_n_s16(s16, 9));
    SHOW("vshrq_n_u64 64", vshrq_n_u64(u64, 64));
    SHOW("vshrq_n_s64 63", vshrq_n_s64(vreinterpretq_s64_u64(u64), 63));
    SHOW("vshr_n_u16 16", vshr_n_u16(vld1_u16((const uint16_t *)s16_buf), 16));

    SHOW("vshlq_n_s32 0", vshlq_n_s32(s32, 0));
    SHOW("vshlq_n_s32 31", vshlq_n_s32(s32, 31));
    SHOW("vshlq_n_u8 7", vshlq_n_u8(u8, 7));
    SHOW("vshlq_n_s16 4", vshlq_n_s16(s16, 4));
    SHOW("vshlq_n_u64 63", vshlq_n_u64(u64, 63));
    SHOW("vshl_n_s32 3", vshl_n_s32(vld1_s32(s32_buf), 3));

    int8x16_t counts = vld1q_s8(shift_counts);
    SHOW("vshlq_s8", vshlq_s8(s8, counts));
    SHOW("vshlq_u8", vshlq_u8(u8, counts));
    int32x4_t counts32 = vld1q_s32(shift32_counts);
    SHOW("vshlq_s32", vshlq_s32(s32, counts32));
    SHOW("vshlq_u32", vshlq_u32(u32, counts32));
    SHOW("vshlq_s16", vshlq_s16(s16, vld1q_s16(shift16_counts)));
    SHOW("vshl_s32", vshl_s32(vld1_s32(s32_buf), vld1_s32(shift32_counts)));
}

static void tables(void) {
    uint8x16_t t0 = vld1q_u8(u8_buf);
    uint8x16_t t1 = vld1q_u8(u8_buf + 16);
    uint8x16_t t2 = vld1q_u8(u8_buf + 32);
    uint8x16_t t3 = vaddq_u8(t0, t2);
    static const uint8_t idx_bytes[16] = {0, 15, 16, 31, 32, 47, 48, 63, 64, 255, 1, 17, 33, 49, 128, 7};
    uint8x16_t idx = vld1q_u8(idx_bytes);
    SHOW("vqtbl1q_u8", vqtbl1q_u8(t0, idx));
    SHOW("vqtbl1q_s8", vqtbl1q_s8(vreinterpretq_s8_u8(t1), idx));
    uint8x16x2_t two = {{t0, t1}};
    SHOW("vqtbl2q_u8", vqtbl2q_u8(two, idx));
    uint8x16x3_t three = {{t0, t1, t2}};
    SHOW("vqtbl3q_u8", vqtbl3q_u8(three, idx));
    uint8x16x4_t four = {{t0, t1, t2, t3}};
    SHOW("vqtbl4q_u8", vqtbl4q_u8(four, idx));
    SHOW("vqtbl1_u8", vqtbl1_u8(t2, vld1_u8(idx_bytes + 8)));
}

int main(void) {
    for (int i = 0; i < 48; i++)
        u8_buf[i] = (uint8_t)(i * 37 + 11);
    for (int i = 0; i < 17; i++)
        s16_buf[i] = (int16_t)(i * 7919 - 32768);
    loads();
    stores();
    shifts();
    tables();
    return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__4 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<f32, 4> = $value;
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__2 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<i16, 8> = $value;
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__9 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<u8, 8> = $value;
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             8u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__7 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<i8, 16> = $value;
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<u8, 16> = $value;
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__10 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<f64, 2> = $value;
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__8 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<u32, 4> = $value;
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__11 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<u16, 4> = $value;
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             8u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__5 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<i32, 2> = $value;
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             8u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__12 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<i64, 2> = $value;
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__6 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<u64, 2> = $value;
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__3 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<i32, 4> = $value;
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__13 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<i16, 4> = $value;
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             ($name) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             8u64,
// CHECK-NEXT:         );
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct int16x8x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<i16, 8>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint8x16x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct float32x4x2_t {
// CHECK-NEXT:     val: [core::simd::Simd<f32, 4>; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint8x16x3_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct uint8x16x4_t {
// CHECK-NEXT:     val: [core::simd::Simd<u8, 16>; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut f32_buf: [f32; 13] = [
// CHECK-NEXT:     1.5f32, -0.0f32, 3.25f32, -7.0f32, 0.0f32, -2.5f32, 1e30f32, -1e-40f32, 9.0f32,
// CHECK-NEXT:     10.0f32, 11.0f32, 12.0f32, 13.0f32,
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: static mut f64_buf: [f64; 5] = [-0.0f64, 2.0f64, 0.0f64, -3.5f64, 4.0f64];
// CHECK-EMPTY:
// CHECK-NEXT: static mut u8_buf: [u8; 48] = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static mut s16_buf: [i16; 17] = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static mut s32_buf: [i32; 9] = [
// CHECK-NEXT:     -2147483647i32 - 1i32,
// CHECK-NEXT:     2147483647,
// CHECK-NEXT:     -1,
// CHECK-NEXT:     7,
// CHECK-NEXT:     -5,
// CHECK-NEXT:     3,
// CHECK-NEXT:     2,
// CHECK-NEXT:     1,
// CHECK-NEXT:     0,
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: static mut u64_buf: [u64; 3] = [18446744073709551615, 5, 0x8000000000000000];
// CHECK-EMPTY:
// CHECK-NEXT: static mut shift_counts: [i8; 16] = [
// CHECK-NEXT:     0, 1, -1, 7, -7, 8, -8, 9, -9, 64, -64, 127, -128, 3, -3, 2,
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: static mut shift32_counts: [i32; 4] = [-31, 33, -32, 31];
// CHECK-EMPTY:
// CHECK-NEXT: static mut shift16_counts: [i16; 8] = [-16, 16, -15, 15, 0, -1, 17, -17];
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
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn next_f32(p: *const f32) -> *const f32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     p
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn loads() {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"vld1q_f32+1".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1q_f32(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(f32_buf) as *mut f32).add(1) as *const f32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__10!(
// CHECK-NEXT:             c"vld1q_f64+1".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1q_f64(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(f64_buf) as *mut f64).add(1) as *const f64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vld1q_u8+3".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1q_u8(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(u8_buf) as *mut u8).add(3) as *const u8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"vld1q_s16+1".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1q_s16(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(s16_buf) as *mut i16).add(1) as *const i16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__6!(
// CHECK-NEXT:             c"vld1q_u64+1".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint64x2_t, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1q_u64(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(u64_buf) as *mut u64).add(1) as *const u64,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"vld1_s32+1".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1_s32(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(s32_buf) as *mut i32).add(1) as *const i32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__9!(
// CHECK-NEXT:             c"vld1_u8+5".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1_u8(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(u8_buf) as *mut u8).add(5) as *const u8,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__13!(
// CHECK-NEXT:             c"vld1_s16+3".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1_s16(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(s16_buf) as *mut i16).add(3) as *const i16,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let base: core::simd::Simd<f32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_f32(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(f32_buf) as *mut f32).add(8) as *const f32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__4!(
// CHECK-NEXT:             c"vld1q_lane_f32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1q_lane_f32::<{ (2i32) as i32 }>(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(f32_buf) as *mut f32).add(7) as *const f32,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                         base,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"vld1q_lane_s16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1q_lane_s16::<{ (7i32) as i32 }>(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(s16_buf) as *mut i16).add(5) as *const i16,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                             core::arch::aarch64::vld1q_s16(
// CHECK-NEXT:                                 (core::ptr::addr_of_mut!(s16_buf) as *const ())
// CHECK-NEXT:                                     as *const i16,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"vld1_lane_s32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1_lane_s32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(s32_buf) as *const ()) as *const i32,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                             core::arch::aarch64::vld1_s32(
// CHECK-NEXT:                                 (core::ptr::addr_of_mut!(s32_buf) as *mut i32).add(2)
// CHECK-NEXT:                                     as *const i32,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__6!(
// CHECK-NEXT:             c"vld1q_lane_u64".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint64x2_t, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vld1q_lane_u64::<{ (0i32) as i32 }>(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(u64_buf) as *mut u64).add(2) as *const u64,
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::uint64x2_t, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                             core::arch::aarch64::vld1q_u64(
// CHECK-NEXT:                                 (core::ptr::addr_of_mut!(u64_buf) as *const ())
// CHECK-NEXT:                                     as *const u64,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let pair: float32x4x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::float32x4x2_t, float32x4x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2q_f32(
// CHECK-NEXT:                 next_f32(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(f32_buf) as *mut f32).add(1) as *const f32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW__4!(c"vld2q_f32.0".as_ptr() as *mut u8, pair.val[0]);
// CHECK-NEXT:     SHOW__4!(c"vld2q_f32.1".as_ptr() as *mut u8, pair.val[1]);
// CHECK-NEXT:     let bytes: uint8x16x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16x2_t, uint8x16x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2q_u8(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(u8_buf) as *mut u8).add(1) as *const u8,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW!(c"vld2q_u8.0".as_ptr() as *mut u8, bytes.val[0]);
// CHECK-NEXT:     SHOW!(c"vld2q_u8.1".as_ptr() as *mut u8, bytes.val[1]);
// CHECK-NEXT:     let words: int16x8x2_t = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8x2_t, int16x8x2_t>(
// CHECK-NEXT:             core::arch::aarch64::vld2q_s16(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(s16_buf) as *mut i16).add(1) as *const i16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     SHOW__2!(c"vld2q_s16.0".as_ptr() as *mut u8, words.val[0]);
// CHECK-NEXT:     SHOW__2!(c"vld2q_s16.1".as_ptr() as *mut u8, words.val[1]);
// CHECK-NEXT:     println!("calls {}", unsafe { calls });
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn stores() {
// CHECK-NEXT:     let mut out: [u8; 80] = [0u8; 80];
// CHECK-NEXT:     out[0usize..80usize].fill(0xeeu8);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_f32(
// CHECK-NEXT:             out.as_mut_ptr().add(4) as *mut f32,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::aarch64::float32x4_t>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     core::arch::aarch64::vld1q_f32(
// CHECK-NEXT:                         (core::ptr::addr_of_mut!(f32_buf) as *const ()) as *const f32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_u8(
// CHECK-NEXT:             out.as_mut_ptr().add(21),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                     core::arch::aarch64::vld1q_u8(
// CHECK-NEXT:                         (core::ptr::addr_of_mut!(u8_buf) as *mut u8).add(7) as *const u8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_s16(
// CHECK-NEXT:             out.as_mut_ptr().add(38) as *mut i16,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 4>, core::arch::aarch64::int16x4_t>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::int16x4_t, core::simd::Simd<i16, 4>>(
// CHECK-NEXT:                     core::arch::aarch64::vld1_s16(
// CHECK-NEXT:                         (core::ptr::addr_of_mut!(s16_buf) as *mut i16).add(2)
// CHECK-NEXT:                             as *const i16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_lane_s32::<{ (3i32) as i32 }>(
// CHECK-NEXT:             out.as_mut_ptr().add(48) as *mut i32,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                     core::arch::aarch64::vld1q_s32(
// CHECK-NEXT:                         (core::ptr::addr_of_mut!(s32_buf) as *const ()) as *const i32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_lane_f64::<{ (1i32) as i32 }>(
// CHECK-NEXT:             out.as_mut_ptr().add(56) as *mut f64,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f64, 2>, core::arch::aarch64::float64x2_t>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::float64x2_t, core::simd::Simd<f64, 2>>(
// CHECK-NEXT:                     core::arch::aarch64::vld1q_f64(
// CHECK-NEXT:                         (core::ptr::addr_of_mut!(f64_buf) as *mut f64).add(2)
// CHECK-NEXT:                             as *const f64,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1_lane_u8::<{ (6i32) as i32 }>(
// CHECK-NEXT:             out.as_mut_ptr().add(47),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                     core::arch::aarch64::vld1_u8(
// CHECK-NEXT:                         (core::ptr::addr_of_mut!(u8_buf) as *mut u8).add(9) as *const u8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst1q_lane_u64::<{ (1i32) as i32 }>(
// CHECK-NEXT:             out.as_mut_ptr().add(64) as *mut u64,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::uint64x2_t, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                     core::arch::aarch64::vld1q_u64(
// CHECK-NEXT:                         (core::ptr::addr_of_mut!(u64_buf) as *mut u64).add(1)
// CHECK-NEXT:                             as *const u64,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_bytes(
// CHECK-NEXT:         c"stores".as_ptr(),
// CHECK-NEXT:         out.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 80]>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut f32_out: [f32; 9] = [0 as f32; 9];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             f32_out.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<[f32; 9]>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let pair: float32x4x2_t = float32x4x2_t {
// CHECK-NEXT:         val: unsafe {
// CHECK-NEXT:             [
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     core::arch::aarch64::vld1q_f32(
// CHECK-NEXT:                         (core::ptr::addr_of_mut!(f32_buf) as *const ()) as *const f32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::float32x4_t, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     core::arch::aarch64::vld1q_f32(
// CHECK-NEXT:                         (core::ptr::addr_of_mut!(f32_buf) as *mut f32).add(4)
// CHECK-NEXT:                             as *const f32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ]
// CHECK-NEXT:         },
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2q_f32(
// CHECK-NEXT:             f32_out.as_mut_ptr().add(1),
// CHECK-NEXT:             core::mem::transmute::<float32x4x2_t, core::arch::aarch64::float32x4x2_t>(
// CHECK-NEXT:                 pair,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_bytes(
// CHECK-NEXT:         c"vst2q_f32".as_ptr(),
// CHECK-NEXT:         f32_out.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[f32; 9]>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut u8_out: [u8; 33] = [0u8; 33];
// CHECK-NEXT:     u8_out[0usize..33usize].fill(0u8);
// CHECK-NEXT:     let bytes: uint8x16x2_t = uint8x16x2_t {
// CHECK-NEXT:         val: unsafe {
// CHECK-NEXT:             [
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                     core::arch::aarch64::vld1q_u8(
// CHECK-NEXT:                         (core::ptr::addr_of_mut!(u8_buf) as *const ()) as *const u8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                     core::arch::aarch64::vld1q_u8(
// CHECK-NEXT:                         (core::ptr::addr_of_mut!(u8_buf) as *mut u8).add(16) as *const u8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ]
// CHECK-NEXT:         },
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2q_u8(
// CHECK-NEXT:             u8_out.as_mut_ptr().add(1),
// CHECK-NEXT:             core::mem::transmute::<uint8x16x2_t, core::arch::aarch64::uint8x16x2_t>(
// CHECK-NEXT:                 bytes,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_bytes(
// CHECK-NEXT:         c"vst2q_u8".as_ptr(),
// CHECK-NEXT:         u8_out.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[u8; 33]>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut s16_out: [i16; 17] = [0i16; 17];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             s16_out.as_mut_ptr() as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<[i16; 17]>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let words: int16x8x2_t = int16x8x2_t {
// CHECK-NEXT:         val: unsafe {
// CHECK-NEXT:             [
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     core::arch::aarch64::vld1q_s16(
// CHECK-NEXT:                         (core::ptr::addr_of_mut!(s16_buf) as *const ()) as *const i16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                     core::arch::aarch64::vld1q_s16(
// CHECK-NEXT:                         (core::ptr::addr_of_mut!(s16_buf) as *mut i16).add(8)
// CHECK-NEXT:                             as *const i16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ]
// CHECK-NEXT:         },
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::aarch64::vst2q_s16(
// CHECK-NEXT:             s16_out.as_mut_ptr().add(1),
// CHECK-NEXT:             core::mem::transmute::<int16x8x2_t, core::arch::aarch64::int16x8x2_t>(words),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     show_bytes(
// CHECK-NEXT:         c"vst2q_s16".as_ptr(),
// CHECK-NEXT:         s16_out.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[i16; 17]>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn shifts() {
// CHECK-NEXT:     let s32: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s32(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(s32_buf) as *const ()) as *const i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let u32: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vreinterpretq_u32_s32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                     s32,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let s8: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s8(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(u8_buf) as *const i8).add(20),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let u8: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u8(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(u8_buf) as *mut u8).add(20) as *const u8,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let s16: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s16(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(s16_buf) as *mut i16).add(1) as *const i16,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let u64: core::simd::Simd<u64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint64x2_t, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u64(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(u64_buf) as *const ()) as *const u64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"vshrq_n_s32 1".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vshrq_n_s32::<{ (1i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         s32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"vshrq_n_s32 31".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vshrq_n_s32::<{ (31i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         s32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"vshrq_n_s32 32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vshrq_n_s32::<{ (32i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         s32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__8!(
// CHECK-NEXT:             c"vshrq_n_u32 32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vshrq_n_u32::<{ (32i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                         u32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__8!(
// CHECK-NEXT:             c"vshrq_n_u32 5".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vshrq_n_u32::<{ (5i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                         u32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__7!(
// CHECK-NEXT:             c"vshrq_n_s8 8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::arch::aarch64::vshrq_n_s8::<{ (8i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                         s8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vshrq_n_u8 3".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                 core::arch::aarch64::vshrq_n_u8::<{ (3i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                         u8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"vshrq_n_s16 9".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vshrq_n_s16::<{ (9i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                         s16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__6!(
// CHECK-NEXT:             c"vshrq_n_u64 64".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint64x2_t, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vshrq_n_u64::<{ (64i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                         u64,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__12!(
// CHECK-NEXT:             c"vshrq_n_s64 63".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int64x2_t, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vshrq_n_s64::<{ (63i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::aarch64::int64x2_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int64x2_t, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                             core::arch::aarch64::vreinterpretq_s64_u64(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                                     u64,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__11!(
// CHECK-NEXT:             c"vshr_n_u16 16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint16x4_t, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vshr_n_u16::<{ (16i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u16, 4>, core::arch::aarch64::uint16x4_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::uint16x4_t, core::simd::Simd<u16, 4>>(
// CHECK-NEXT:                             core::arch::aarch64::vld1_u16(
// CHECK-NEXT:                                 core::ptr::addr_of_mut!(s16_buf) as *const u16,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"vshlq_n_s32 0".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vshlq_n_s32::<{ (0i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         s32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"vshlq_n_s32 31".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vshlq_n_s32::<{ (31i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         s32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vshlq_n_u8 7".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                 core::arch::aarch64::vshlq_n_u8::<{ (7i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                         u8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"vshlq_n_s16 4".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vshlq_n_s16::<{ (4i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                         s16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__6!(
// CHECK-NEXT:             c"vshlq_n_u64 63".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint64x2_t, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vshlq_n_u64::<{ (63i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u64, 2>, core::arch::aarch64::uint64x2_t>(
// CHECK-NEXT:                         u64,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"vshl_n_s32 3".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vshl_n_s32::<{ (3i32) as i32 }>(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                             core::arch::aarch64::vld1_s32(
// CHECK-NEXT:                                 (core::ptr::addr_of_mut!(s32_buf) as *const ())
// CHECK-NEXT:                                     as *const i32,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let counts: core::simd::Simd<i8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s8(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(shift_counts) as *const ()) as *const i8,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__7!(
// CHECK-NEXT:             c"vshlq_s8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::arch::aarch64::vshlq_s8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                         s8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                         counts,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vshlq_u8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                 core::arch::aarch64::vshlq_u8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                         u8,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                         counts,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let counts32: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_s32(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(shift32_counts) as *const ()) as *const i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__3!(
// CHECK-NEXT:             c"vshlq_s32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x4_t, core::simd::Simd<i32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vshlq_s32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         s32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         counts32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__8!(
// CHECK-NEXT:             c"vshlq_u32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint32x4_t, core::simd::Simd<u32, 4>>(
// CHECK-NEXT:                 core::arch::aarch64::vshlq_u32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u32, 4>, core::arch::aarch64::uint32x4_t>(
// CHECK-NEXT:                         u32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 4>, core::arch::aarch64::int32x4_t>(
// CHECK-NEXT:                         counts32,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"vshlq_s16".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vshlq_s16(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                         s16,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i16, 8>, core::arch::aarch64::int16x8_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int16x8_t, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                             core::arch::aarch64::vld1q_s16(
// CHECK-NEXT:                                 (core::ptr::addr_of_mut!(shift16_counts) as *const ())
// CHECK-NEXT:                                     as *const i16,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__5!(
// CHECK-NEXT:             c"vshl_s32".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                 core::arch::aarch64::vshl_s32(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                             core::arch::aarch64::vld1_s32(
// CHECK-NEXT:                                 (core::ptr::addr_of_mut!(s32_buf) as *const ())
// CHECK-NEXT:                                     as *const i32,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i32, 2>, core::arch::aarch64::int32x2_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int32x2_t, core::simd::Simd<i32, 2>>(
// CHECK-NEXT:                             core::arch::aarch64::vld1_s32(
// CHECK-NEXT:                                 (core::ptr::addr_of_mut!(shift32_counts) as *const ())
// CHECK-NEXT:                                     as *const i32,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn tables() {
// CHECK-NEXT:     let t0: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u8(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(u8_buf) as *const ()) as *const u8,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let t1: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u8(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(u8_buf) as *mut u8).add(16) as *const u8,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let t2: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u8(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(u8_buf) as *mut u8).add(32) as *const u8,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let t3: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vaddq_u8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     t0,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                     t2,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let idx: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::arch::aarch64::vld1q_u8(
// CHECK-NEXT:                 (core::ptr::addr_of!(idx_bytes) as *const ()) as *const u8,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vqtbl1q_u8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                 core::arch::aarch64::vqtbl1q_u8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                         t0,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                         idx,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__7!(
// CHECK-NEXT:             c"vqtbl1q_s8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::arch::aarch64::vqtbl1q_s8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::arch::aarch64::int8x16_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::int8x16_t, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             core::arch::aarch64::vreinterpretq_s8_u8(
// CHECK-NEXT:                                 core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                                     t1,
// CHECK-NEXT:                                 ),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                         idx,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let two: uint8x16x2_t = uint8x16x2_t { val: [t0, t1] };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vqtbl2q_u8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                 core::arch::aarch64::vqtbl2q_u8(
// CHECK-NEXT:                     core::mem::transmute::<uint8x16x2_t, core::arch::aarch64::uint8x16x2_t>(
// CHECK-NEXT:                         two,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                         idx,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let three: uint8x16x3_t = uint8x16x3_t { val: [t0, t1, t2] };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vqtbl3q_u8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                 core::arch::aarch64::vqtbl3q_u8(
// CHECK-NEXT:                     core::mem::transmute::<uint8x16x3_t, core::arch::aarch64::uint8x16x3_t>(
// CHECK-NEXT:                         three,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                         idx,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let four: uint8x16x4_t = uint8x16x4_t {
// CHECK-NEXT:         val: [t0, t1, t2, t3],
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vqtbl4q_u8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x16_t, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                 core::arch::aarch64::vqtbl4q_u8(
// CHECK-NEXT:                     core::mem::transmute::<uint8x16x4_t, core::arch::aarch64::uint8x16x4_t>(
// CHECK-NEXT:                         four,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                         idx,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW__9!(
// CHECK-NEXT:             c"vqtbl1_u8".as_ptr() as *mut u8,
// CHECK-NEXT:             core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                 core::arch::aarch64::vqtbl1_u8(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 16>, core::arch::aarch64::uint8x16_t>(
// CHECK-NEXT:                         t2,
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<u8, 8>, core::arch::aarch64::uint8x8_t>(
// CHECK-NEXT:                         core::mem::transmute::<core::arch::aarch64::uint8x8_t, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                             core::arch::aarch64::vld1_u8(
// CHECK-NEXT:                                 (core::ptr::addr_of!(idx_bytes) as *const u8).add(8),
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static idx_bytes: [u8; 16] = [
// CHECK-NEXT:     0, 15, 16, 31, 32, 47, 48, 63, 64, 255, 1, 17, 33, 49, 128, 7,
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     for i in 0i32..48i32 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             u8_buf[i as usize] = (i * 37 + 11) as u8;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..17i32 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             s16_buf[i as usize] = (i * 7919 - 32768) as i16;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     loads();
// CHECK-NEXT:     stores();
// CHECK-NEXT:     shifts();
// CHECK-NEXT:     tables();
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
