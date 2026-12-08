#include <stdio.h>

typedef int v4si __attribute__((vector_size(16)));
typedef unsigned char v8qi __attribute__((vector_size(8)));
typedef short v4hi __attribute__((vector_size(8)));

static v4si one(v4si a, v4si m) { return __builtin_shuffle(a, m); }
static v4si two(v4si a, v4si b, v4si m) { return __builtin_shuffle(a, b, m); }
static v8qi bytes(v8qi a, v8qi b, v8qi m) { return __builtin_shuffle(a, b, m); }

int main(void) {
    v4si a = {10, 20, 30, 40};
    v4si b = {50, 60, 70, 80};
    v4si m = {3, -1, 6, 9};
    v4si r1 = one(a, m);
    v4si r2 = two(a, b, m);
    v8qi c = {1, 2, 3, 4, 5, 6, 7, 8};
    v8qi d = {11, 12, 13, 14, 15, 16, 17, 18};
    v8qi k = {15, 0, 8, 255, 3, 17, 9, 7};
    v8qi r3 = bytes(c, d, k);
    v4hi f = {-5, 6, -7, 8};
    v4hi fm = {2, 2, 0, 7};
    v4hi r4 = __builtin_shuffle(f, fm);
    for (int i = 0; i < 4; i++)
        printf("%d %d %d\n", r1[i], r2[i], r4[i]);
    for (int i = 0; i < 8; i++)
        printf("%u\n", r3[i]);
    return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn one(
// CHECK-NEXT:     a: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     m: core::simd::Simd<i32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     return {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]] = a.to_array();
// CHECK-NEXT:         let [[T_1:__t[0-9]+]] = m.to_array();
// CHECK-NEXT:         let [[T_2:__t[0-9]+]] = [[[T_0]][0], [[T_0]][1], [[T_0]][2], [[T_0]][3]];
// CHECK-NEXT:         core::simd::Simd::from_array(
// CHECK-NEXT:             [
// CHECK-NEXT:                 [[T_2]][([[T_1]][0] as usize) & 3],
// CHECK-NEXT:                 [[T_2]][([[T_1]][1] as usize) & 3],
// CHECK-NEXT:                 [[T_2]][([[T_1]][2] as usize) & 3],
// CHECK-NEXT:                 [[T_2]][([[T_1]][3] as usize) & 3],
// CHECK-NEXT:             ],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn two(
// CHECK-NEXT:     a: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     b: core::simd::Simd<i32, 4>,
// CHECK-NEXT:     m: core::simd::Simd<i32, 4>,
// CHECK-NEXT: ) -> core::simd::Simd<i32, 4> {
// CHECK-NEXT:     return {
// CHECK-NEXT:         let [[T_0]] = a.to_array();
// CHECK-NEXT:         let [[T_1]] = b.to_array();
// CHECK-NEXT:         let [[T_2]] = m.to_array();
// CHECK-NEXT:         let [[T_3:__t[0-9]+]] = [
// CHECK-NEXT:             [[T_0]][0],
// CHECK-NEXT:             [[T_0]][1],
// CHECK-NEXT:             [[T_0]][2],
// CHECK-NEXT:             [[T_0]][3],
// CHECK-NEXT:             [[T_1]][0],
// CHECK-NEXT:             [[T_1]][1],
// CHECK-NEXT:             [[T_1]][2],
// CHECK-NEXT:             [[T_1]][3],
// CHECK-NEXT:         ];
// CHECK-NEXT:         core::simd::Simd::from_array(
// CHECK-NEXT:             [
// CHECK-NEXT:                 [[T_3]][([[T_2]][0] as usize) & 7],
// CHECK-NEXT:                 [[T_3]][([[T_2]][1] as usize) & 7],
// CHECK-NEXT:                 [[T_3]][([[T_2]][2] as usize) & 7],
// CHECK-NEXT:                 [[T_3]][([[T_2]][3] as usize) & 7],
// CHECK-NEXT:             ],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bytes(
// CHECK-NEXT:     a: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     b: core::simd::Simd<u8, 8>,
// CHECK-NEXT:     m: core::simd::Simd<u8, 8>,
// CHECK-NEXT: ) -> core::simd::Simd<u8, 8> {
// CHECK-NEXT:     return {
// CHECK-NEXT:         let [[T_0]] = a.to_array();
// CHECK-NEXT:         let [[T_1]] = b.to_array();
// CHECK-NEXT:         let [[T_2]] = m.to_array();
// CHECK-NEXT:         let [[T_3]] = [
// CHECK-NEXT:             [[T_0]][0],
// CHECK-NEXT:             [[T_0]][1],
// CHECK-NEXT:             [[T_0]][2],
// CHECK-NEXT:             [[T_0]][3],
// CHECK-NEXT:             [[T_0]][4],
// CHECK-NEXT:             [[T_0]][5],
// CHECK-NEXT:             [[T_0]][6],
// CHECK-NEXT:             [[T_0]][7],
// CHECK-NEXT:             [[T_1]][0],
// CHECK-NEXT:             [[T_1]][1],
// CHECK-NEXT:             [[T_1]][2],
// CHECK-NEXT:             [[T_1]][3],
// CHECK-NEXT:             [[T_1]][4],
// CHECK-NEXT:             [[T_1]][5],
// CHECK-NEXT:             [[T_1]][6],
// CHECK-NEXT:             [[T_1]][7],
// CHECK-NEXT:         ];
// CHECK-NEXT:         core::simd::Simd::from_array(
// CHECK-NEXT:             [
// CHECK-NEXT:                 [[T_3]][([[T_2]][0] as usize) & 15],
// CHECK-NEXT:                 [[T_3]][([[T_2]][1] as usize) & 15],
// CHECK-NEXT:                 [[T_3]][([[T_2]][2] as usize) & 15],
// CHECK-NEXT:                 [[T_3]][([[T_2]][3] as usize) & 15],
// CHECK-NEXT:                 [[T_3]][([[T_2]][4] as usize) & 15],
// CHECK-NEXT:                 [[T_3]][([[T_2]][5] as usize) & 15],
// CHECK-NEXT:                 [[T_3]][([[T_2]][6] as usize) & 15],
// CHECK-NEXT:                 [[T_3]][([[T_2]][7] as usize) & 15],
// CHECK-NEXT:             ],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let a: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [10i32, 20i32, 30i32, 40i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let b: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [50i32, 60i32, 70i32, 80i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let m: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [3i32, -1i32, 6i32, 9i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let r1: core::simd::Simd<i32, 4> = one(a, m);
// CHECK-NEXT:     let r2: core::simd::Simd<i32, 4> = two(a, b, m);
// CHECK-NEXT:     let c: core::simd::Simd<u8, 8> = core::simd::Simd::from_array(
// CHECK-NEXT:         [1u8, 2u8, 3u8, 4u8, 5u8, 6u8, 7u8, 8u8],
// CHECK-NEXT:     );
// CHECK-NEXT:     let d: core::simd::Simd<u8, 8> = core::simd::Simd::from_array(
// CHECK-NEXT:         [11u8, 12u8, 13u8, 14u8, 15u8, 16u8, 17u8, 18u8],
// CHECK-NEXT:     );
// CHECK-NEXT:     let k: core::simd::Simd<u8, 8> = core::simd::Simd::from_array(
// CHECK-NEXT:         [15u8, 0u8, 8u8, 255u8, 3u8, 17u8, 9u8, 7u8],
// CHECK-NEXT:     );
// CHECK-NEXT:     let r3: core::simd::Simd<u8, 8> = bytes(c, d, k);
// CHECK-NEXT:     let f: core::simd::Simd<i16, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [-5i16, 6i16, -7i16, 8i16],
// CHECK-NEXT:     );
// CHECK-NEXT:     let fm: core::simd::Simd<i16, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [2i16, 2i16, 0i16, 7i16],
// CHECK-NEXT:     );
// CHECK-NEXT:     let r4: core::simd::Simd<i16, 4> = {
// CHECK-NEXT:         let [[T_0]] = f.to_array();
// CHECK-NEXT:         let [[T_1]] = fm.to_array();
// CHECK-NEXT:         let [[T_2]] = [[[T_0]][0], [[T_0]][1], [[T_0]][2], [[T_0]][3]];
// CHECK-NEXT:         core::simd::Simd::from_array(
// CHECK-NEXT:             [
// CHECK-NEXT:                 [[T_2]][([[T_1]][0] as usize) & 3],
// CHECK-NEXT:                 [[T_2]][([[T_1]][1] as usize) & 3],
// CHECK-NEXT:                 [[T_2]][([[T_1]][2] as usize) & 3],
// CHECK-NEXT:                 [[T_2]][([[T_1]][3] as usize) & 3],
// CHECK-NEXT:             ],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     for i in 0i32..4i32 {
// CHECK-NEXT:         println!("{} {} {}", r1[i as usize], r2[i as usize], r4[i as usize] as i32);
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..8i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"%u\n".as_ptr(), r3[i as usize] as i32) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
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
