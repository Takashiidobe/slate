#include <stdio.h>

typedef int v4i __attribute__((ext_vector_type(4)));
typedef unsigned v4u __attribute__((ext_vector_type(4)));
typedef short v4s __attribute__((ext_vector_type(4)));
typedef float v4f __attribute__((ext_vector_type(4)));
typedef int v2i __attribute__((ext_vector_type(2)));

static v4i shuffled = __builtin_shufflevector((v4i){1, 2, 3, 4}, (v4i){5, 6, 7, 8}, 7, 0, 5, 2);
static v2i narrowed = __builtin_shufflevector((v4i){1, 2, 3, 4}, (v4i){5, 6, 7, 8}, 3, 4);
static v4f converted = __builtin_convertvector((v4i){1, -2, 3, 4}, v4f);
static v4u widened = __builtin_convertvector((v4s){1, -2, 3, 4}, v4u);
static v4i truncated = __builtin_convertvector((v4f){1.75f, -2.5f, 3.0f, 4.25f}, v4i);
static v4u reversed_shuffle = __builtin_elementwise_bitreverse(
    __builtin_shufflevector((v4u){1, 2, 3, 4}, (v4u){5, 6, 7, 8}, 1, 3, 5, 7));
static v4u reversed_convert =
    __builtin_elementwise_bitreverse(__builtin_convertvector((v4i){1, -2, 3, 4}, v4u));

int main(void) {
  for (int i = 0; i < 4; i++)
    printf("%d %g %u %d %08x %08x\n", shuffled[i], converted[i], widened[i], truncated[i],
           reversed_shuffle[i], reversed_convert[i]);
  printf("%d %d\n", narrowed[0], narrowed[1]);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static mut shuffled: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:     [8i32, 1i32, 6i32, 3i32],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut narrowed: core::simd::Simd<i32, 2> = core::simd::Simd::from_array(
// CHECK-NEXT:     [4i32, 5i32],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut converted: core::simd::Simd<f32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:     [1i32 as f32, -2i32 as f32, 3i32 as f32, 4i32 as f32],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut widened: core::simd::Simd<u32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:     [1i16 as u32, -2i16 as u32, 3i16 as u32, 4i16 as u32],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut truncated: core::simd::Simd<i32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:     [1.75f32 as i32, -2.5f32 as i32, 3.0f32 as i32, 4.25f32 as i32],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut reversed_shuffle: core::simd::Simd<u32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:     [1073741824u32, 536870912u32, 1610612736u32, 268435456u32],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut reversed_convert: core::simd::Simd<u32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:     [2147483648u32, 2147483647u32, 3221225472u32, 536870912u32],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     for i in 0i32..4i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%d %g %u %d %08x %08x\n".as_ptr(),
// CHECK-NEXT:                 shuffled[i as usize],
// CHECK-NEXT:                 converted[i as usize] as f64,
// CHECK-NEXT:                 widened[i as usize],
// CHECK-NEXT:                 truncated[i as usize],
// CHECK-NEXT:                 reversed_shuffle[i as usize],
// CHECK-NEXT:                 reversed_convert[i as usize],
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("{} {}", unsafe { narrowed[0] }, unsafe { narrowed[1] });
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
