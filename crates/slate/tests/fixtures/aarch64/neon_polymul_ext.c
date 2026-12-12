/* { dg-options "-march=armv8-a+crypto" } */
#include <arm_neon.h>
#include <stdint.h>
#include <stdio.h>

static uint8_t a_in[16] = {0x00, 0x01, 0x02, 0x03, 0x80, 0xff, 0x55, 0xaa,
                           0x1b, 0x87, 0xc3, 0x3c, 0x7f, 0x10, 0xe1, 0x9d};
static uint8_t b_in[16] = {0xff, 0x80, 0x03, 0x11, 0x02, 0xff, 0xaa, 0x55,
                           0x1d, 0x8e, 0x01, 0x00, 0xfe, 0x40, 0x37, 0xc8};
static uint64_t c_in[4] = {0x42f0e1eba9ea3693ull, 0xffffffffffffffffull, 0x8000000000000001ull,
                           0x0123456789abcdefull};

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

int main(void) {
    poly8x16_t pa = vld1q_p8(a_in);
    poly8x16_t pb = vld1q_p8(b_in);
    SHOW("vmulq_p8", vmulq_p8(pa, pb));
    SHOW("vmul_p8", vmul_p8(vget_low_p8(pa), vget_high_p8(pb)));
    SHOW("vmull_p8", vmull_p8(vget_low_p8(pa), vget_low_p8(pb)));
    SHOW("vmull_high_p8", vmull_high_p8(pa, pb));
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            SHOW("vmull_p64", vmull_p64(c_in[i], c_in[j]));
    uint8x16_t ua = vld1q_u8(a_in);
    uint8x16_t ub = vld1q_u8(b_in);
    SHOW("vextq_u8 0", vextq_u8(ua, ub, 0));
    SHOW("vextq_u8 1", vextq_u8(ua, ub, 1));
    SHOW("vextq_u8 8", vextq_u8(ua, ub, 8));
    SHOW("vextq_u8 15", vextq_u8(ua, ub, 15));
    uint64x2_t ca = vld1q_u64(c_in);
    uint64x2_t cb = vld1q_u64(c_in + 2);
    SHOW("vextq_u64 0", vextq_u64(ca, cb, 0));
    SHOW("vextq_u64 1", vextq_u64(ca, cb, 1));
    SHOW("vextq_s16 3", vextq_s16(vreinterpretq_s16_u8(ua), vreinterpretq_s16_u8(ub), 3));
    SHOW("vext_u8 5", vext_u8(vget_low_u8(ua), vget_high_u8(ub), 5));
    SHOW("vext_f32 1", vext_f32(vreinterpret_f32_u8(vget_low_u8(ua)),
                                vreinterpret_f32_u8(vget_high_u8(ub)), 1));
    return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-march=armv8-a+crypto" }
// CHECK-NEXT: macro_rules! SHOW__2 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<u8, 8> = $value;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             show_bytes(
// CHECK-NEXT:                 ($name) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:                 8u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__3 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<u8, 16> = $value;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             show_bytes(
// CHECK-NEXT:                 ($name) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:                 16u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW__4 {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: u128 = $value;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             show_bytes(
// CHECK-NEXT:                 ($name) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:                 core::mem::size_of::<u128>() as u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW {
// CHECK-NEXT:     ($name:expr, $value:expr) => {
// CHECK-NEXT:         let mut shown: core::simd::Simd<u16, 8> = $value;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             show_bytes(
// CHECK-NEXT:                 ($name) as *const u8,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:                 16u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.pmul.v8i8"]
// CHECK-NEXT:     fn __slate_intrinsic_11bae3b3c0ad397f(
// CHECK-NEXT:         [[ARG_0:arg[0-9]+]]: core::simd::Simd<u8, 8>,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<u8, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.pmull.v8i16"]
// CHECK-NEXT:     fn __slate_intrinsic_2fde49a6c40670a9(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u8, 8>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     ) -> core::simd::Simd<u16, 8>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.pmul.v16i8"]
// CHECK-NEXT:     fn __slate_intrinsic_50dca28b819fa1f3(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u8, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u8, 16>,
// CHECK-NEXT:     ) -> core::simd::Simd<u8, 16>;
// CHECK-NEXT:     #[link_name = "llvm.aarch64.neon.pmull64"]
// CHECK-NEXT:     fn __slate_intrinsic_8bc825fb231c5d1a(
// CHECK-NEXT:         [[ARG_0]]: i64,
// CHECK-NEXT:         [[ARG_1]]: i64,
// CHECK-NEXT:     ) -> core::simd::Simd<i8, 16>;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vget_high_p8(__p0: core::simd::Simd<u8, 16>) -> core::simd::Simd<u8, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 8> = core::simd::simd_swizzle!(
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         [8, 9, 10, 11, 12, 13, 14, 15]
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vget_high_u8(__p0: core::simd::Simd<u8, 16>) -> core::simd::Simd<u8, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 8> = core::simd::simd_swizzle!(
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         [8, 9, 10, 11, 12, 13, 14, 15]
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vget_low_p8(__p0: core::simd::Simd<u8, 16>) -> core::simd::Simd<u8, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 8> = core::simd::simd_swizzle!(
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         [0, 1, 2, 3, 4, 5, 6, 7]
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vget_low_u8(__p0: core::simd::Simd<u8, 16>) -> core::simd::Simd<u8, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 8> = core::simd::simd_swizzle!(
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         __p0,
// CHECK-NEXT:         [0, 1, 2, 3, 4, 5, 6, 7]
// CHECK-NEXT:     );
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vmul_p8(
// CHECK-NEXT:     __p0: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     __p1: core::simd::Simd<u8, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<u8, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 __slate_intrinsic_11bae3b3c0ad397f(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vmulq_p8(
// CHECK-NEXT:     __p0: core::simd::Simd<u8, 16>,
// CHECK-NEXT:     __p1: core::simd::Simd<u8, 16>,
// CHECK-NEXT: ) -> core::simd::Simd<u8, 16> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_50dca28b819fa1f3(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vmull_p8(
// CHECK-NEXT:     __p0: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     __p1: core::simd::Simd<u8, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u16, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_2fde49a6c40670a9(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __p1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vmull_p64(__p0: u64, __p1: u64) -> u128 {
// CHECK-NEXT:     let __ret: u128 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u8, 16>, u128>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                 __slate_intrinsic_8bc825fb231c5d1a(__p0 as i64, __p1 as i64),
// CHECK-NEXT:             ),
// CHECK-NEXT:         ) as u128
// CHECK-NEXT:     };
// CHECK-NEXT:     __ret
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vmull_high_p8(
// CHECK-NEXT:     __p0: core::simd::Simd<u8, 16>,
// CHECK-NEXT:     __p1: core::simd::Simd<u8, 16>,
// CHECK-NEXT: ) -> core::simd::Simd<u16, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<u16, 8> = unsafe {
// CHECK-NEXT:         vmull_p8(vget_high_p8(__p0), vget_high_p8(__p1))
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vreinterpretq_s16_u8(
// CHECK-NEXT:     __p0: core::simd::Simd<u8, 16>,
// CHECK-NEXT: ) -> core::simd::Simd<i16, 8> {
// CHECK-NEXT:     let __ret: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i16, 8>>(__p0)
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2,neon")]
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: unsafe fn vreinterpret_f32_u8(
// CHECK-NEXT:     __p0: core::simd::Simd<u8, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<f32, 2> {
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<f32, 2>>(__p0)
// CHECK-NEXT:     };
// CHECK-NEXT:     return __ret;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut a_in: [u8; 16] = [
// CHECK-NEXT:     0x00, 0x01, 0x02, 0x03, 128, 255, 0x55, 170, 0x1b, 135, 195, 0x3c, 0x7f, 0x10, 225,
// CHECK-NEXT:     157,
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: static mut b_in: [u8; 16] = [
// CHECK-NEXT:     255, 128, 0x03, 0x11, 0x02, 255, 170, 0x55, 0x1d, 142, 0x01, 0x00, 254, 0x40, 0x37,
// CHECK-NEXT:     200,
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: static mut c_in: [u64; 4] = [
// CHECK-NEXT:     0x42f0e1eba9ea3693, 0xffffffffffffffff, 0x8000000000000001, 0x0123456789abcdef,
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "aes,sha2")]
// CHECK-NEXT: unsafe fn show_bytes(name: *const u8, data: *const (), size: u64) {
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
// CHECK-NEXT: #[target_feature(enable = "aes,sha2")]
// CHECK-NEXT: unsafe fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: core::simd::Simd<u8, 16>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!(a_in) as *const ())
// CHECK-NEXT:                         as *mut core::simd::Simd<u8, 16>)
// CHECK-NEXT:                     .read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_0]] = __ret;
// CHECK-NEXT:     let pa: core::simd::Simd<u8, 16> = [[V_0]];
// CHECK-NEXT:     let mut [[V_1:__v[0-9]+]]: core::simd::Simd<u8, 16>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!(b_in) as *const ())
// CHECK-NEXT:                         as *mut core::simd::Simd<u8, 16>)
// CHECK-NEXT:                     .read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_1]] = __ret;
// CHECK-NEXT:     let pb: core::simd::Simd<u8, 16> = [[V_1]];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         SHOW__3!(c"vmulq_p8".as_ptr() as *mut u8, vmulq_p8(pa, pb));
// CHECK-NEXT:         SHOW__2!(
// CHECK-NEXT:             c"vmul_p8".as_ptr() as *mut u8,
// CHECK-NEXT:             vmul_p8(vget_low_p8(pa), vget_high_p8(pb))
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(
// CHECK-NEXT:             c"vmull_p8".as_ptr() as *mut u8,
// CHECK-NEXT:             vmull_p8(vget_low_p8(pa), vget_low_p8(pb))
// CHECK-NEXT:         );
// CHECK-NEXT:         SHOW!(c"vmull_high_p8".as_ptr() as *mut u8, vmull_high_p8(pa, pb));
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..4i32 {
// CHECK-NEXT:         for j in 0i32..4i32 {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 SHOW__4!(
// CHECK-NEXT:                     c"vmull_p64".as_ptr() as *mut u8,
// CHECK-NEXT:                     vmull_p64(c_in[i as usize], c_in[j as usize])
// CHECK-NEXT:                 );
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut [[V_2:__v[0-9]+]]: core::simd::Simd<u8, 16>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!(a_in) as *const ())
// CHECK-NEXT:                         as *mut core::simd::Simd<u8, 16>)
// CHECK-NEXT:                     .read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_2]] = __ret;
// CHECK-NEXT:     let ua: core::simd::Simd<u8, 16> = [[V_2]];
// CHECK-NEXT:     let mut [[V_3:__v[0-9]+]]: core::simd::Simd<u8, 16>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!(b_in) as *const ())
// CHECK-NEXT:                         as *mut core::simd::Simd<u8, 16>)
// CHECK-NEXT:                     .read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_3]] = __ret;
// CHECK-NEXT:     let ub: core::simd::Simd<u8, 16> = [[V_3]];
// CHECK-NEXT:     let mut [[V_4:__v[0-9]+]]: core::simd::Simd<u8, 16>;
// CHECK-NEXT:     let __s0: core::simd::Simd<u8, 16> = ua;
// CHECK-NEXT:     let __s1: core::simd::Simd<u8, 16> = ub;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_4]] = __ret;
// CHECK-NEXT:     let mut shown: core::simd::Simd<u8, 16> = [[V_4]];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             c"vextq_u8 0".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_5:__v[0-9]+]]: core::simd::Simd<u8, 16>;
// CHECK-NEXT:     let __s0: core::simd::Simd<u8, 16> = ua;
// CHECK-NEXT:     let __s1: core::simd::Simd<u8, 16> = ub;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_5]] = __ret;
// CHECK-NEXT:     let mut shown: core::simd::Simd<u8, 16> = [[V_5]];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             c"vextq_u8 1".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_6:__v[0-9]+]]: core::simd::Simd<u8, 16>;
// CHECK-NEXT:     let __s0: core::simd::Simd<u8, 16> = ua;
// CHECK-NEXT:     let __s1: core::simd::Simd<u8, 16> = ub;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_6]] = __ret;
// CHECK-NEXT:     let mut shown: core::simd::Simd<u8, 16> = [[V_6]];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             c"vextq_u8 8".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_7:__v[0-9]+]]: core::simd::Simd<u8, 16>;
// CHECK-NEXT:     let __s0: core::simd::Simd<u8, 16> = ua;
// CHECK-NEXT:     let __s1: core::simd::Simd<u8, 16> = ub;
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u8, 16>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 16>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_7]] = __ret;
// CHECK-NEXT:     let mut shown: core::simd::Simd<u8, 16> = [[V_7]];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             c"vextq_u8 15".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_8:__v[0-9]+]]: core::simd::Simd<u64, 2>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!(c_in) as *const ())
// CHECK-NEXT:                         as *mut core::simd::Simd<u64, 2>)
// CHECK-NEXT:                     .read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_8]] = __ret;
// CHECK-NEXT:     let ca: core::simd::Simd<u64, 2> = [[V_8]];
// CHECK-NEXT:     let mut [[V_9:__v[0-9]+]]: core::simd::Simd<u64, 2>;
// CHECK-NEXT:     let __ret: core::simd::Simd<u64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!(c_in) as *mut u64).add(2)
// CHECK-NEXT:                         as *mut core::simd::Simd<u64, 2>)
// CHECK-NEXT:                     .read_unaligned(),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_9]] = __ret;
// CHECK-NEXT:     let cb: core::simd::Simd<u64, 2> = [[V_9]];
// CHECK-NEXT:     let mut [[V_10:__v[0-9]+]]: core::simd::Simd<u64, 2>;
// CHECK-NEXT:     let __s0: core::simd::Simd<u64, 2> = ca;
// CHECK-NEXT:     let __s1: core::simd::Simd<u64, 2> = cb;
// CHECK-NEXT:     let __ret: core::simd::Simd<u64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [0, 1]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_10]] = __ret;
// CHECK-NEXT:     let mut shown: core::simd::Simd<u64, 2> = [[V_10]];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             c"vextq_u64 0".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_11:__v[0-9]+]]: core::simd::Simd<u64, 2>;
// CHECK-NEXT:     let __s0: core::simd::Simd<u64, 2> = ca;
// CHECK-NEXT:     let __s1: core::simd::Simd<u64, 2> = cb;
// CHECK-NEXT:     let __ret: core::simd::Simd<u64, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<u64, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u64, 2>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [1, 2]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_11]] = __ret;
// CHECK-NEXT:     let mut shown: core::simd::Simd<u64, 2> = [[V_11]];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             c"vextq_u64 1".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_12:__v[0-9]+]]: core::simd::Simd<i16, 8>;
// CHECK-NEXT:     let __s0: core::simd::Simd<i16, 8> = unsafe { vreinterpretq_s16_u8(ua) };
// CHECK-NEXT:     let __s1: core::simd::Simd<i16, 8> = unsafe { vreinterpretq_s16_u8(ub) };
// CHECK-NEXT:     let __ret: core::simd::Simd<i16, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 16>, core::simd::Simd<i16, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i16, 8>, core::simd::Simd<i8, 16>>(
// CHECK-NEXT:                             __s1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [3, 4, 5, 6, 7, 8, 9, 10]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_12]] = __ret;
// CHECK-NEXT:     let mut shown: core::simd::Simd<i16, 8> = [[V_12]];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             c"vextq_s16 3".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             16u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_13:__v[0-9]+]]: core::simd::Simd<u8, 8>;
// CHECK-NEXT:     let __s0: core::simd::Simd<u8, 8> = unsafe { vget_low_u8(ua) };
// CHECK-NEXT:     let __s1: core::simd::Simd<u8, 8> = unsafe { vget_high_u8(ub) };
// CHECK-NEXT:     let __ret: core::simd::Simd<u8, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<u8, 8>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<u8, 8>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __s1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [5, 6, 7, 8, 9, 10, 11, 12]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_13]] = __ret;
// CHECK-NEXT:     let mut shown: core::simd::Simd<u8, 8> = [[V_13]];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             c"vext_u8 5".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             8u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[V_14:__v[0-9]+]]: core::simd::Simd<f32, 2>;
// CHECK-NEXT:     let __s0: core::simd::Simd<f32, 2> = unsafe { vreinterpret_f32_u8(vget_low_u8(ua)) };
// CHECK-NEXT:     let __s1: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         vreinterpret_f32_u8(vget_high_u8(ub))
// CHECK-NEXT:     };
// CHECK-NEXT:     let __ret: core::simd::Simd<f32, 2> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                 core::simd::simd_swizzle!(
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __s0,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     core::mem::transmute::<core::simd::Simd<i8, 8>, core::simd::Simd<f32, 2>>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 2>, core::simd::Simd<i8, 8>>(
// CHECK-NEXT:                             __s1,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                     [1, 2]
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_14]] = __ret;
// CHECK-NEXT:     let mut shown: core::simd::Simd<f32, 2> = [[V_14]];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         show_bytes(
// CHECK-NEXT:             c"vext_f32 1".as_ptr(),
// CHECK-NEXT:             core::ptr::addr_of_mut!(shown) as *const (),
// CHECK-NEXT:             8u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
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
