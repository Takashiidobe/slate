#include <immintrin.h>
#include <stdint.h>
#include <stdio.h>

typedef int32_t v4si __attribute__((vector_size(16)));
typedef uint32_t v4su __attribute__((vector_size(16)));
typedef int64_t v2di __attribute__((vector_size(16)));
typedef uint8_t v16qu __attribute__((vector_size(16)));

static long long fold(const int64_t *lanes, int count) {
  long long h = 17;
  for (int i = 0; i < count; i++) h = h * 1000003 + lanes[i];
  return h;
}

#define PRINT(label, v, n)                                  \
  do {                                                      \
    int64_t lanes[n];                                       \
    for (int i = 0; i < n; i++) lanes[i] = (int64_t)(v)[i]; \
    printf("%s %lld\n", label, fold(lanes, n));             \
  } while (0)

static int calls;

static v4si counted(v4si v) {
  calls++;
  return v;
}

static void generic(void) {
  v4si a = {7, -3, 1000000, -2147483647};
  v4su u = {7, 0xfffffffdu, 1000000, 0x80000001u};
  v2di d = {0x123456789abcdefll, -0x0fedcba987654321ll};
  printf("reduce %d %d %d %d %d %d %d\n", __builtin_reduce_add(a), __builtin_reduce_mul(a),
         __builtin_reduce_and(a), __builtin_reduce_or(a), __builtin_reduce_xor(a),
         __builtin_reduce_max(a), __builtin_reduce_min(a));
  printf("ureduce %u %u %lld\n", __builtin_reduce_max(u), __builtin_reduce_min(u),
         (long long)__builtin_reduce_add(d));
  PRINT("popcount", __builtin_elementwise_popcount(u), 4);
  PRINT("max", __builtin_elementwise_max(a, (v4si){0, 0, 5, 5}), 4);
  PRINT("umax", __builtin_elementwise_max(u, (v4su){8, 8, 8, 8}), 4);
  PRINT("min", __builtin_elementwise_min(a, (v4si){0, 0, 5, 5}), 4);
  v16qu bytes = {0, 1, 2, 250, 251, 252, 253, 254, 255, 9, 10, 11, 12, 13, 14, 15};
  PRINT("bytemax", __builtin_elementwise_max(bytes, (v16qu){128, 128, 128, 128, 128, 128, 128,
                                                             128, 3, 3, 3, 3, 3, 3, 3, 3}),
        16);
  int once = __builtin_reduce_add(counted(a));
  printf("once %d %d\n", once, calls);
}

__attribute__((target("avx2,fma"))) static void avx2(void) {
  __m256i bytes = _mm256_setr_epi8(1, 200, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18,
                                   19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 250);
  __m256i other = _mm256_set1_epi8(16);
  __m256i max = _mm256_max_epu8(bytes, other);
  int64_t out[2];
  _mm_storeu_si128((__m128i *)out, _mm256_extracti128_si256(max, 1));
  printf("hi %lld\n", fold(out, 2));
  _mm_storeu_si128((__m128i *)out, _mm256_extracti128_si256(max, 0));
  printf("lo %lld\n", fold(out, 2));
  __m256 floats = _mm256_setr_ps(1, 2, 3, 4, 5, 6, 7, 8);
  __m256 fused = _mm256_fmadd_ps(floats, floats, _mm256_set1_ps(0.5f));
  float f[4];
  _mm_storeu_ps(f, _mm256_extractf128_ps(fused, 1));
  printf("extractf %g %g %g %g\n", f[0], f[1], f[2], f[3]);
  _mm_storeu_ps(f, _mm256_extractf128_ps(fused, 0));
  printf("extractf %g %g %g %g\n", f[0], f[1], f[2], f[3]);
}

__attribute__((target("avx512f,avx512vpopcntdq"))) static void avx512(void) {
  __m512i words = _mm512_setr_epi64(1, 3, 7, -1, 0x5555, 0, 255, 0x8000000000000000ll);
  printf("popcnt %lld\n", _mm512_reduce_add_epi64(_mm512_popcnt_epi64(words)));
  __m512i ints = _mm512_set1_epi32(0x0f0f0f0f);
  __m512i ones = _mm512_set1_epi32(0x33333333);
  __m512i zero = _mm512_setzero_si512();
  __m512i tern = _mm512_ternarylogic_epi32(ints, ones, zero, 0xEA);
  printf("tern %d\n", _mm512_reduce_add_epi32(tern));
  __m512i seq = _mm512_setr_epi64(10, 20, 30, 40, 50, 60, 70, 80);
  int64_t out[4];
  _mm256_storeu_si256((__m256i *)out, _mm512_extracti64x4_epi64(seq, 1));
  printf("x4 %lld\n", fold(out, 4));
  _mm256_storeu_si256((__m256i *)out, _mm512_extracti64x4_epi64(seq, 0));
  printf("x4 %lld\n", fold(out, 4));
  __m512 floats = _mm512_setr_ps(1e8f, 1, -1e8f, 1, 0.1f, 0.2f, 0.3f, 0.4f, 3, 5e7f, 7, -5e7f,
                                 1e-3f, 2e-3f, 4e-3f, 8e-3f);
  __m512 fused = _mm512_fmadd_ps(floats, _mm512_set1_ps(1.5f), _mm512_set1_ps(0.25f));
  printf("fadd %.9g %.9g\n", _mm512_reduce_add_ps(floats), _mm512_reduce_add_ps(fused));
}

int main(void) {
  __builtin_cpu_init();
  generic();
  if (__builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma"))
    avx2();
  else
    printf("no avx2\n");
  if (__builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512vpopcntdq"))
    avx512();
  else
    printf("no avx512\n");
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! PRINT {
// CHECK-NEXT:     ($label:expr, $v:expr, $n:expr) => {
// CHECK-NEXT:         let mut lanes: __SlateAlign16<[i64; 4]> = __SlateAlign16([0i64; 4]);
// CHECK-NEXT:         for i in 0..$n {
// CHECK-NEXT:             lanes.0[i as usize] = $v[i as usize] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%s %lld\n".as_ptr(),
// CHECK-NEXT:                 $label,
// CHECK-NEXT:                 fold(lanes.0.as_mut_ptr() as *const i64, $n),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_cpu_init();
// CHECK-NEXT:     fn __builtin_cpu_supports([[ARG_0:arg[0-9]+]]: *const i8) -> bool;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.mul.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_272366d7b5a63fe7([[ARG_0]]: core::simd::Simd<i32, 4>) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.umax.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_29954df4ca6da281([[ARG_0]]: core::simd::Simd<u32, 4>) -> u32;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.or.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_35470cd72ed65547([[ARG_0]]: core::simd::Simd<i32, 4>) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.smax.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_5c586c009dd3a02a(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_1:arg[0-9]+]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.xor.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_5f15790692d7673b([[ARG_0]]: core::simd::Simd<i32, 4>) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.add.v2i64"]
// CHECK-NEXT:     fn __slate_intrinsic_6b1441a4f890a44b([[ARG_0]]: core::simd::Simd<i64, 2>) -> i64;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.add.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_98bc3c92f4c5619d([[ARG_0]]: core::simd::Simd<i32, 4>) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.smax.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_9a56b33d8f4248b0([[ARG_0]]: core::simd::Simd<i32, 4>) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.smin.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_afca5a85971f27f(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<i32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.umax.v16i8"]
// CHECK-NEXT:     fn __slate_intrinsic_c1676c3c31174ecb(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u8, 16>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u8, 16>,
// CHECK-NEXT:     ) -> core::simd::Simd<u8, 16>;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.smin.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_c5bcd0d7d8d03b90([[ARG_0]]: core::simd::Simd<i32, 4>) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.and.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_c68e9f550aa86d53([[ARG_0]]: core::simd::Simd<i32, 4>) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.umax.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_d981c1ac60ab73c5(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u32, 4>,
// CHECK-NEXT:         [[ARG_1]]: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<u32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.ctpop.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_e2fed15f520ad794(
// CHECK-NEXT:         [[ARG_0]]: core::simd::Simd<u32, 4>,
// CHECK-NEXT:     ) -> core::simd::Simd<u32, 4>;
// CHECK-NEXT:     #[link_name = "llvm.vector.reduce.umin.v4i32"]
// CHECK-NEXT:     fn __slate_intrinsic_fd617c98b499a8ae([[ARG_0]]: core::simd::Simd<u32, 4>) -> u32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: fn fold(lanes: *const i64, count: i32) -> i64 {
// CHECK-NEXT:     let mut h: i64 = 17;
// CHECK-NEXT:     for i in 0..count {
// CHECK-NEXT:         h = h * 1000003 + unsafe { *lanes.offset(i as isize) };
// CHECK-NEXT:     }
// CHECK-NEXT:     h
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn counted(v: core::simd::Simd<i32, 4>) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     return v;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn generic() {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: core::simd::Simd<u32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_2:__slate_compound_[0-9]+]]: core::simd::Simd<i32, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_3:__slate_compound_[0-9]+]]: core::simd::Simd<u8, 16> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     let a: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [7i32, -3i32, 1000000i32, -2147483647i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let u: core::simd::Simd<u32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [7u32, 0xfffffffdu32, 1000000u32, 0x80000001u32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let d: core::simd::Simd<i64, 2> = core::simd::Simd::from_array(
// CHECK-NEXT:         [0x123456789abcdefi64, -0x0fedcba987654321i64],
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "reduce {} {} {} {} {} {} {}",
// CHECK-NEXT:         unsafe { __slate_intrinsic_98bc3c92f4c5619d(a) },
// CHECK-NEXT:         unsafe { __slate_intrinsic_272366d7b5a63fe7(a) },
// CHECK-NEXT:         unsafe { __slate_intrinsic_c68e9f550aa86d53(a) },
// CHECK-NEXT:         unsafe { __slate_intrinsic_35470cd72ed65547(a) },
// CHECK-NEXT:         unsafe { __slate_intrinsic_5f15790692d7673b(a) },
// CHECK-NEXT:         unsafe { __slate_intrinsic_9a56b33d8f4248b0(a) },
// CHECK-NEXT:         unsafe { __slate_intrinsic_c5bcd0d7d8d03b90(a) }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"ureduce %u %u %lld\n".as_ptr(),
// CHECK-NEXT:             __slate_intrinsic_29954df4ca6da281(u),
// CHECK-NEXT:             __slate_intrinsic_fd617c98b499a8ae(u),
// CHECK-NEXT:             __slate_intrinsic_6b1441a4f890a44b(d) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         PRINT!(
// CHECK-NEXT:             c"popcount".as_ptr() as *mut i8,
// CHECK-NEXT:             __slate_intrinsic_e2fed15f520ad794(u),
// CHECK-NEXT:             4i32
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut lanes: __SlateAlign16<[i64; 4]> = __SlateAlign16([0i64; 4]);
// CHECK-NEXT:     for i in 0i32..4i32 {
// CHECK-NEXT:         lanes.0[i as usize] = unsafe {
// CHECK-NEXT:             __slate_intrinsic_5c586c009dd3a02a(
// CHECK-NEXT:                 a,
// CHECK-NEXT:                 *{
// CHECK-NEXT:                     [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                         [0i32, 0i32, 5i32, 5i32],
// CHECK-NEXT:                     );
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:                 },
// CHECK-NEXT:             )[i as usize] as i64
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %lld\n".as_ptr(),
// CHECK-NEXT:             c"max".as_ptr() as *mut i8,
// CHECK-NEXT:             fold(lanes.0.as_mut_ptr() as *const i64, 4i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut lanes: __SlateAlign16<[i64; 4]> = __SlateAlign16([0i64; 4]);
// CHECK-NEXT:     for i in 0i32..4i32 {
// CHECK-NEXT:         lanes.0[i as usize] = unsafe {
// CHECK-NEXT:             __slate_intrinsic_d981c1ac60ab73c5(
// CHECK-NEXT:                 u,
// CHECK-NEXT:                 *{
// CHECK-NEXT:                     [[SLATE_COMPOUND_1]] = core::simd::Simd::from_array(
// CHECK-NEXT:                         [8u32, 8u32, 8u32, 8u32],
// CHECK-NEXT:                     );
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:                 },
// CHECK-NEXT:             )[i as usize] as i64
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %lld\n".as_ptr(),
// CHECK-NEXT:             c"umax".as_ptr() as *mut i8,
// CHECK-NEXT:             fold(lanes.0.as_mut_ptr() as *const i64, 4i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut lanes: __SlateAlign16<[i64; 4]> = __SlateAlign16([0i64; 4]);
// CHECK-NEXT:     for i in 0i32..4i32 {
// CHECK-NEXT:         lanes.0[i as usize] = unsafe {
// CHECK-NEXT:             __slate_intrinsic_afca5a85971f27f(
// CHECK-NEXT:                 a,
// CHECK-NEXT:                 *{
// CHECK-NEXT:                     [[SLATE_COMPOUND_2]] = core::simd::Simd::from_array(
// CHECK-NEXT:                         [0i32, 0i32, 5i32, 5i32],
// CHECK-NEXT:                     );
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_2]])
// CHECK-NEXT:                 },
// CHECK-NEXT:             )[i as usize] as i64
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %lld\n".as_ptr(),
// CHECK-NEXT:             c"min".as_ptr() as *mut i8,
// CHECK-NEXT:             fold(lanes.0.as_mut_ptr() as *const i64, 4i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let bytes: core::simd::Simd<u8, 16> = core::simd::Simd::from_array(
// CHECK-NEXT:         [
// CHECK-NEXT:             0u8, 1u8, 2u8, 250u8, 251u8, 252u8, 253u8, 254u8, 255u8, 9u8, 10u8, 11u8,
// CHECK-NEXT:             12u8, 13u8, 14u8, 15u8,
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut lanes: __SlateAlign16<[i64; 16]> = __SlateAlign16([0i64; 16]);
// CHECK-NEXT:     for i in 0i32..16i32 {
// CHECK-NEXT:         lanes.0[i as usize] = unsafe {
// CHECK-NEXT:             __slate_intrinsic_c1676c3c31174ecb(
// CHECK-NEXT:                 bytes,
// CHECK-NEXT:                 *{
// CHECK-NEXT:                     [[SLATE_COMPOUND_3]] = core::simd::Simd::from_array(
// CHECK-NEXT:                         [
// CHECK-NEXT:                             128u8, 128u8, 128u8, 128u8, 128u8, 128u8, 128u8, 128u8, 3u8,
// CHECK-NEXT:                             3u8, 3u8, 3u8, 3u8, 3u8, 3u8, 3u8,
// CHECK-NEXT:                         ],
// CHECK-NEXT:                     );
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_3]])
// CHECK-NEXT:                 },
// CHECK-NEXT:             )[i as usize] as i64
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %lld\n".as_ptr(),
// CHECK-NEXT:             c"bytemax".as_ptr() as *mut i8,
// CHECK-NEXT:             fold(lanes.0.as_mut_ptr() as *const i64, 16i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let once: i32 = unsafe { __slate_intrinsic_98bc3c92f4c5619d(counted(a)) };
// CHECK-NEXT:     println!("once {} {}", once, unsafe { calls });
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx2,fma")]
// CHECK-NEXT: unsafe fn avx2() {
// CHECK-NEXT:     let bytes: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_setr_epi8(
// CHECK-NEXT:                 1i8, -56i8, 3i8, 4i8, 5i8, 6i8, 7i8, 8i8, 9i8, 10i8, 11i8, 12i8, 13i8,
// CHECK-NEXT:                 14i8, 15i8, 16i8, 17i8, 18i8, 19i8, 20i8, 21i8, 22i8, 23i8, 24i8, 25i8,
// CHECK-NEXT:                 26i8, 27i8, 28i8, 29i8, 30i8, 31i8, -6i8,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let other: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_set1_epi8(16i8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let max: core::simd::Simd<i64, 4> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_max_epu8(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     bytes,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                     other,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut out: __SlateAlign16<[i64; 2]> = __SlateAlign16([0i64; 2]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_si128(
// CHECK-NEXT:             (out.0.as_mut_ptr() as *mut core::simd::Simd<i64, 2>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m128i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_extracti128_si256::<{ 1i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             max,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"hi %lld\n".as_ptr(),
// CHECK-NEXT:             fold(out.0.as_mut_ptr() as *const i64, 2i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_si128(
// CHECK-NEXT:             (out.0.as_mut_ptr() as *mut core::simd::Simd<i64, 2>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m128i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 2>, core::arch::x86_64::__m128i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128i, core::simd::Simd<i64, 2>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_extracti128_si256::<{ 0i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                             max,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"lo %lld\n".as_ptr(),
// CHECK-NEXT:             fold(out.0.as_mut_ptr() as *const i64, 2i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let floats: core::simd::Simd<f32, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_setr_ps(
// CHECK-NEXT:                 1i32 as f32,
// CHECK-NEXT:                 2i32 as f32,
// CHECK-NEXT:                 3i32 as f32,
// CHECK-NEXT:                 4i32 as f32,
// CHECK-NEXT:                 5i32 as f32,
// CHECK-NEXT:                 6i32 as f32,
// CHECK-NEXT:                 7i32 as f32,
// CHECK-NEXT:                 8i32 as f32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let fused: core::simd::Simd<f32, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm256_fmadd_ps(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     floats,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     floats,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m256, core::simd::Simd<f32, 8>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm256_set1_ps(0.5f32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut f: __SlateAlign16<[f32; 4]> = __SlateAlign16([0 as f32; 4]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ps(
// CHECK-NEXT:             f.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_extractf128_ps::<{ 1i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             fused,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"extractf %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             f.0[0] as f64,
// CHECK-NEXT:             f.0[1] as f64,
// CHECK-NEXT:             f.0[2] as f64,
// CHECK-NEXT:             f.0[3] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm_storeu_ps(
// CHECK-NEXT:             f.0.as_mut_ptr(),
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<f32, 4>, core::arch::x86_64::__m128>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m128, core::simd::Simd<f32, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm256_extractf128_ps::<{ 0i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<f32, 8>, core::arch::x86_64::__m256>(
// CHECK-NEXT:                             fused,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"extractf %g %g %g %g\n".as_ptr(),
// CHECK-NEXT:             f.0[0] as f64,
// CHECK-NEXT:             f.0[1] as f64,
// CHECK-NEXT:             f.0[2] as f64,
// CHECK-NEXT:             f.0[3] as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "avx512f,avx512vpopcntdq")]
// CHECK-NEXT: unsafe fn avx512() {
// CHECK-NEXT:     let words: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_setr_epi64(
// CHECK-NEXT:                 1i64, 3i64, 7i64, -1i64, 0x5555i64, 0i64, 255i64, -9223372036854775808i64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"popcnt %lld\n".as_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm512_reduce_add_epi64(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_popcnt_epi64(
// CHECK-NEXT:                             core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                                 words,
// CHECK-NEXT:                             ),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let ints: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_set1_epi32(0x0f0f0f0fi32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let ones: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_set1_epi32(0x33333333i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let zero: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_setzero_si512(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let tern: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_ternarylogic_epi32::<{ 0xeai32 }>(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     ints,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     ones,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     zero,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "tern {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::x86_64::_mm512_reduce_add_epi32(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                     tern,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     let seq: core::simd::Simd<i64, 8> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512i, core::simd::Simd<i64, 8>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_setr_epi64(
// CHECK-NEXT:                 10i64, 20i64, 30i64, 40i64, 50i64, 60i64, 70i64, 80i64,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut out: __SlateAlign16<[i64; 4]> = __SlateAlign16([0i64; 4]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_si256(
// CHECK-NEXT:             (out.0.as_mut_ptr() as *mut core::simd::Simd<i64, 4>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m256i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_extracti64x4_epi64::<{ 1i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             seq,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"x4 %lld\n".as_ptr(),
// CHECK-NEXT:             fold(out.0.as_mut_ptr() as *const i64, 4i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::x86_64::_mm256_storeu_si256(
// CHECK-NEXT:             (out.0.as_mut_ptr() as *mut core::simd::Simd<i64, 4>)
// CHECK-NEXT:                 as *mut core::arch::x86_64::__m256i,
// CHECK-NEXT:             core::mem::transmute::<core::simd::Simd<i64, 4>, core::arch::x86_64::__m256i>(
// CHECK-NEXT:                 core::mem::transmute::<core::arch::x86_64::__m256i, core::simd::Simd<i64, 4>>(
// CHECK-NEXT:                     core::arch::x86_64::_mm512_extracti64x4_epi64::<{ 0i32 }>(
// CHECK-NEXT:                         core::mem::transmute::<core::simd::Simd<i64, 8>, core::arch::x86_64::__m512i>(
// CHECK-NEXT:                             seq,
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"x4 %lld\n".as_ptr(),
// CHECK-NEXT:             fold(out.0.as_mut_ptr() as *const i64, 4i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let floats: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_setr_ps(
// CHECK-NEXT:                 1e8f32,
// CHECK-NEXT:                 1i32 as f32,
// CHECK-NEXT:                 -1e8f32,
// CHECK-NEXT:                 1i32 as f32,
// CHECK-NEXT:                 0.1f32,
// CHECK-NEXT:                 0.2f32,
// CHECK-NEXT:                 0.3f32,
// CHECK-NEXT:                 0.4f32,
// CHECK-NEXT:                 3i32 as f32,
// CHECK-NEXT:                 5e7f32,
// CHECK-NEXT:                 7i32 as f32,
// CHECK-NEXT:                 -5e7f32,
// CHECK-NEXT:                 1e-3f32,
// CHECK-NEXT:                 2e-3f32,
// CHECK-NEXT:                 4e-3f32,
// CHECK-NEXT:                 8e-3f32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let fused: core::simd::Simd<f32, 16> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:             core::arch::x86_64::_mm512_fmadd_ps(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     floats,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_set1_ps(1.5f32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     core::mem::transmute::<core::arch::x86_64::__m512, core::simd::Simd<f32, 16>>(
// CHECK-NEXT:                         core::arch::x86_64::_mm512_set1_ps(0.25f32),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"fadd %.9g %.9g\n".as_ptr(),
// CHECK-NEXT:             core::arch::x86_64::_mm512_reduce_add_ps(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     floats,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:             core::arch::x86_64::_mm512_reduce_add_ps(
// CHECK-NEXT:                 core::mem::transmute::<core::simd::Simd<f32, 16>, core::arch::x86_64::__m512>(
// CHECK-NEXT:                     fused,
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     generic();
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx2")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("fma") {
// CHECK-NEXT:         unsafe { avx2() };
// CHECK-NEXT:     } else {
// CHECK-NEXT:         println!("no avx2");
// CHECK-NEXT:     }
// CHECK-NEXT:     if std::arch::is_x86_feature_detected!("avx512f")
// CHECK-NEXT:         && std::arch::is_x86_feature_detected!("avx512vpopcntdq") {
// CHECK-NEXT:         unsafe { avx512() };
// CHECK-NEXT:     } else {
// CHECK-NEXT:         println!("no avx512");
// CHECK-NEXT:     }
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
