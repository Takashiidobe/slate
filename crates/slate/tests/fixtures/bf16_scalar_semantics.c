#include <stdio.h>
#include <string.h>

typedef __bf16 v4bf __attribute__((vector_size(8)));

__bf16 global_half = 1.5;
__bf16 global_table[3] = {0.1, -2.75, 1e30};

struct pair {
  __bf16 low;
  short tag;
  __bf16 high;
};

static unsigned bits(__bf16 value) {
  unsigned short raw;
  memcpy(&raw, &value, sizeof raw);
  return raw;
}

__attribute__((noinline)) static __bf16 fused(__bf16 a, __bf16 b, __bf16 c) { return a + b * c; }

__attribute__((noinline)) static __bf16 from_double(double d) { return (__bf16)d; }

__attribute__((noinline)) static __bf16 from_long(long n) { return (__bf16)n; }

__attribute__((noinline)) static __bf16 from_unsigned(unsigned long long n) { return (__bf16)n; }

__attribute__((noinline)) static __bf16 from_int(int n) { return (__bf16)n; }

int main(int argc, char **argv) {
  (void)argv;
#ifdef __arm__
  return 0;
#endif
  volatile double scale = (double)argc;
  printf("global %04x %04x %04x %04x\n", bits(global_half), bits(global_table[0]), bits(global_table[1]), bits(global_table[2]));

  __bf16 a = (__bf16)(1.0 * scale), b = (__bf16)(0.0078125 * scale), c = (__bf16)(0.5 * scale);
  printf("fused %04x %04x\n", bits(fused(a, b, c)), bits((__bf16)(a + b) + c));

  double ties[] = {1.00390625, 1.0039062500000002, 1.01171875, -1.01171875, 3.3961e38, 1e-40, 9.2e-41, 0.0, -0.0};
  for (unsigned i = 0; i < sizeof ties / sizeof ties[0]; i++)
    printf("double %04x\n", bits(from_double(ties[i] * scale)));

  long longs[] = {16777217L, 1077936128L, -1082130432L, 0x7fffffffL, -255};
  for (unsigned i = 0; i < sizeof longs / sizeof longs[0]; i++)
    printf("long %04x\n", bits(from_long(longs[i] * argc)));
  printf("unsigned %04x %04x\n", bits(from_unsigned(0xffffffffffffffffULL / (unsigned)argc)), bits(from_unsigned(0x8080000000000000ULL)));
  printf("int %04x %04x\n", bits(from_int(33554431 * argc)), bits(from_int(-129 * argc)));

  __bf16 x = (__bf16)(2.5 * scale);
  printf("to int %d %u %lld\n", (int)x, (unsigned)(x * (__bf16)3), (long long)(x * (__bf16)-1e10));
  printf("to float %.9g %.17g\n", (float)x, (double)global_table[0]);

  __bf16 nan = (__bf16)(__builtin_nan("") * scale), zero = (__bf16)(0.0 * scale), neg_zero = -zero;
  printf("compare %d %d %d %d %d %d\n", nan == nan, nan < x, zero == neg_zero, x > zero, x <= x, a != c);
  printf("class %d %d %d %d\n", __builtin_isnan(nan), __builtin_isinf((__bf16)1e39), __builtin_signbit(neg_zero), __builtin_isfinite(x));

  __bf16 counter = (__bf16)0;
  for (int i = 0; i < 300; i++)
    counter += (__bf16)1;
  counter++;
  printf("accumulate %04x\n", bits(counter));

  struct pair p = {(__bf16)(-3.0 * scale), 7, (__bf16)(65504.0 * scale)};
  printf("struct %zu %04x %d %04x\n", sizeof p, bits(p.low), p.tag, bits(p.high));

  v4bf lanes = {(__bf16)(1.0 * scale), (__bf16)2.0, (__bf16)-0.5, (__bf16)3e38};
  v4bf sum = lanes + lanes;
  v4bf product = lanes * (v4bf){(__bf16)3.0, (__bf16)0.5, (__bf16)1.0078125, (__bf16)2.0};
  printf("vector %04x %04x %04x %04x\n", bits(sum[0]), bits(sum[2]), bits(product[2]), bits(product[3]));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![allow(arithmetic_overflow, unconditional_panic)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static mut global_half: slate_support::bf16 = slate_support::bf16::from_bits(16320u16);
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut global_table: [slate_support::bf16; 3] = [
// CHECK-NEXT:     slate_support::bf16::from_bits(15821u16),
// CHECK-NEXT:     slate_support::bf16::from_bits(49200u16),
// CHECK-NEXT:     slate_support::bf16::from_bits(29002u16),
// CHECK-NEXT: ];
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct pair {
// CHECK-NEXT:     low: slate_support::bf16,
// CHECK-NEXT:     tag: i16,
// CHECK-NEXT:     high: slate_support::bf16,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bits(mut value: slate_support::bf16) -> u32 {
// CHECK-NEXT:     let mut raw: u16 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(value) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(raw) as *mut u8,
// CHECK-NEXT:             (core::mem::size_of::<u16>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     raw as u32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn fused(
// CHECK-NEXT:     a: slate_support::bf16,
// CHECK-NEXT:     b: slate_support::bf16,
// CHECK-NEXT:     c: slate_support::bf16,
// CHECK-NEXT: ) -> slate_support::bf16 {
// CHECK-NEXT:     slate_support::bf16::from_f32(
// CHECK-NEXT:         slate_support::bf16::to_f32(a)
// CHECK-NEXT:             + slate_support::bf16::to_f32(b) * slate_support::bf16::to_f32(c),
// CHECK-NEXT:     )
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn from_double(d: f64) -> slate_support::bf16 {
// CHECK-NEXT:     slate_support::bf16::from_f64(d)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn from_long(n: i64) -> slate_support::bf16 {
// CHECK-NEXT:     slate_support::bf16::from_i128(n as i128)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn from_unsigned(n: u64) -> slate_support::bf16 {
// CHECK-NEXT:     slate_support::bf16::from_u128(n as u128)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn from_int(n: i32) -> slate_support::bf16 {
// CHECK-NEXT:     slate_support::bf16::from_i128(n as i128)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: core::simd::Simd<u16, 4> = unsafe {
// CHECK-NEXT:         core::mem::zeroed()
// CHECK-NEXT:     };
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let scale: f64 = argc as f64;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"global %04x %04x %04x %04x\n".as_ptr(),
// CHECK-NEXT:             bits(global_half),
// CHECK-NEXT:             bits(global_table[0]),
// CHECK-NEXT:             bits(global_table[1]),
// CHECK-NEXT:             bits(global_table[2]),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let a: slate_support::bf16 = slate_support::bf16::from_f64(
// CHECK-NEXT:         1.0f64 * unsafe { core::ptr::read_volatile(core::ptr::addr_of!(scale)) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let b: slate_support::bf16 = slate_support::bf16::from_f64(
// CHECK-NEXT:         0.0078125f64 * unsafe { core::ptr::read_volatile(core::ptr::addr_of!(scale)) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let c: slate_support::bf16 = slate_support::bf16::from_f64(
// CHECK-NEXT:         0.5f64 * unsafe { core::ptr::read_volatile(core::ptr::addr_of!(scale)) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"fused %04x %04x\n".as_ptr(),
// CHECK-NEXT:             bits(fused(a, b, c)),
// CHECK-NEXT:             bits(
// CHECK-NEXT:                 slate_support::bf16::from_f32(
// CHECK-NEXT:                     slate_support::bf16::to_f32(
// CHECK-NEXT:                         slate_support::bf16::from_f32(
// CHECK-NEXT:                             slate_support::bf16::to_f32(a)
// CHECK-NEXT:                                 + slate_support::bf16::to_f32(b),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                     ) + slate_support::bf16::to_f32(c),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let ties: __SlateAlign16<[f64; 9]> = __SlateAlign16(
// CHECK-NEXT:         [
// CHECK-NEXT:             1.00390625f64, 1.0039062500000002f64, 1.01171875f64, -1.01171875f64,
// CHECK-NEXT:             3.3961e38f64, 1e-40f64, 9.2e-41f64, 0.0f64, -0.0f64,
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<[f64; 9]>() as u64)
// CHECK-NEXT:             / (core::mem::size_of::<f64>() as u64) {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"double %04x\n".as_ptr(),
// CHECK-NEXT:                 bits(
// CHECK-NEXT:                     from_double(
// CHECK-NEXT:                         ties.0[i as usize]
// CHECK-NEXT:                             * core::ptr::read_volatile(core::ptr::addr_of!(scale)),
// CHECK-NEXT:                     ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     let longs: __SlateAlign16<[i64; 5]> = __SlateAlign16(
// CHECK-NEXT:         [16777217i64, 1077936128i64, -1082130432i64, 0x7fffffffi64, -255i64],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<[i64; 5]>() as u64)
// CHECK-NEXT:             / (core::mem::size_of::<i64>() as u64) {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"long %04x\n".as_ptr(),
// CHECK-NEXT:                 bits(from_long(longs.0[i as usize] * (argc as i64))),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"unsigned %04x %04x\n".as_ptr(),
// CHECK-NEXT:             bits(from_unsigned(0xffffffffffffffff / ((argc as u32) as u64))),
// CHECK-NEXT:             bits(from_unsigned(0x8080000000000000u64)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"int %04x %04x\n".as_ptr(),
// CHECK-NEXT:             bits(from_int(33554431 * argc)),
// CHECK-NEXT:             bits(from_int(-129 * argc)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let x: slate_support::bf16 = slate_support::bf16::from_f64(
// CHECK-NEXT:         2.5f64 * unsafe { core::ptr::read_volatile(core::ptr::addr_of!(scale)) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"to int %d %u %lld\n".as_ptr(),
// CHECK-NEXT:             slate_support::bf16::to_f32(x) as i32,
// CHECK-NEXT:             slate_support::bf16::to_f32(
// CHECK-NEXT:                 slate_support::bf16::from_f32(
// CHECK-NEXT:                     slate_support::bf16::to_f32(x)
// CHECK-NEXT:                         * slate_support::bf16::to_f32(
// CHECK-NEXT:                             slate_support::bf16::from_bits(16448u16),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as u32,
// CHECK-NEXT:             slate_support::bf16::to_f32(
// CHECK-NEXT:                 slate_support::bf16::from_f32(
// CHECK-NEXT:                     slate_support::bf16::to_f32(x)
// CHECK-NEXT:                         * slate_support::bf16::to_f32(
// CHECK-NEXT:                             slate_support::bf16::from_bits(53269u16),
// CHECK-NEXT:                         ),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"to float %.9g %.17g\n".as_ptr(),
// CHECK-NEXT:             slate_support::bf16::to_f32(x) as f64,
// CHECK-NEXT:             slate_support::bf16::to_f32(global_table[0]) as f64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let nan: slate_support::bf16 = slate_support::bf16::from_f64(
// CHECK-NEXT:         f64::from_bits(0x7ff8000000000000)
// CHECK-NEXT:             * unsafe { core::ptr::read_volatile(core::ptr::addr_of!(scale)) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let zero: slate_support::bf16 = slate_support::bf16::from_f64(
// CHECK-NEXT:         0.0f64 * unsafe { core::ptr::read_volatile(core::ptr::addr_of!(scale)) },
// CHECK-NEXT:     );
// CHECK-NEXT:     let neg_zero: slate_support::bf16 = -zero;
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "compare {} {} {} {} {} {}",
// CHECK-NEXT:         (slate_support::bf16::to_f32(nan) == slate_support::bf16::to_f32(nan)) as i32,
// CHECK-NEXT:         (slate_support::bf16::to_f32(nan) < slate_support::bf16::to_f32(x)) as i32,
// CHECK-NEXT:         (slate_support::bf16::to_f32(zero) == slate_support::bf16::to_f32(neg_zero))
// CHECK-NEXT:             as i32,
// CHECK-NEXT:         (slate_support::bf16::to_f32(x) > slate_support::bf16::to_f32(zero)) as i32,
// CHECK-NEXT:         (slate_support::bf16::to_f32(x) <= slate_support::bf16::to_f32(x)) as i32,
// CHECK-NEXT:         (slate_support::bf16::to_f32(a) != slate_support::bf16::to_f32(c)) as i32
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "class {} {} {} {}",
// CHECK-NEXT:         slate_support::bf16::to_f32(nan).is_nan() as i32,
// CHECK-NEXT:         slate_support::bf16::to_f32(slate_support::bf16::from_bits(32640u16))
// CHECK-NEXT:             .is_infinite() as i32,
// CHECK-NEXT:         slate_support::bf16::to_f32(neg_zero).is_sign_negative() as i32,
// CHECK-NEXT:         slate_support::bf16::to_f32(x).is_finite() as i32
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut counter: slate_support::bf16 = slate_support::bf16::from_bits(0u16);
// CHECK-NEXT:     for i in 0i32..300i32 {
// CHECK-NEXT:         counter = slate_support::bf16::from_f32(
// CHECK-NEXT:             slate_support::bf16::to_f32(counter)
// CHECK-NEXT:                 + slate_support::bf16::to_f32(slate_support::bf16::from_bits(16256u16)),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     counter = slate_support::bf16::from_f32(
// CHECK-NEXT:         slate_support::bf16::to_f32(counter)
// CHECK-NEXT:             + slate_support::bf16::to_f32(slate_support::bf16::from_bits(16256u16)),
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"accumulate %04x\n".as_ptr(), bits(counter)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let p: pair = pair {
// CHECK-NEXT:         low: slate_support::bf16::from_f64(
// CHECK-NEXT:             -3.0f64 * unsafe { core::ptr::read_volatile(core::ptr::addr_of!(scale)) },
// CHECK-NEXT:         ),
// CHECK-NEXT:         tag: 7,
// CHECK-NEXT:         high: slate_support::bf16::from_f64(
// CHECK-NEXT:             65504.0f64 * unsafe { core::ptr::read_volatile(core::ptr::addr_of!(scale)) },
// CHECK-NEXT:         ),
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"struct %zu %04x %d %04x\n".as_ptr(),
// CHECK-NEXT:             6u64,
// CHECK-NEXT:             bits(p.low),
// CHECK-NEXT:             p.tag as i32,
// CHECK-NEXT:             bits(p.high),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let lanes: core::simd::Simd<u16, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [
// CHECK-NEXT:             slate_support::bf16::to_bits(
// CHECK-NEXT:                 slate_support::bf16::from_f64(
// CHECK-NEXT:                     1.0f64
// CHECK-NEXT:                         * unsafe { core::ptr::read_volatile(core::ptr::addr_of!(scale)) },
// CHECK-NEXT:                 ),
// CHECK-NEXT:             ) as u16,
// CHECK-NEXT:             slate_support::bf16::to_bits(slate_support::bf16::from_bits(16384u16))
// CHECK-NEXT:                 as u16,
// CHECK-NEXT:             slate_support::bf16::to_bits(slate_support::bf16::from_bits(48896u16))
// CHECK-NEXT:                 as u16,
// CHECK-NEXT:             slate_support::bf16::to_bits(slate_support::bf16::from_bits(32610u16)) as u16,
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let sum: core::simd::Simd<u16, 4> = slate_support::bf16::lanes_from_f32(
// CHECK-NEXT:         slate_support::bf16::lanes_to_f32(lanes)
// CHECK-NEXT:             + slate_support::bf16::lanes_to_f32(lanes),
// CHECK-NEXT:     );
// CHECK-NEXT:     let product: core::simd::Simd<u16, 4> = slate_support::bf16::lanes_from_f32(
// CHECK-NEXT:         slate_support::bf16::lanes_to_f32(lanes)
// CHECK-NEXT:             * slate_support::bf16::lanes_to_f32(
// CHECK-NEXT:                 unsafe {
// CHECK-NEXT:                     *{
// CHECK-NEXT:                         [[SLATE_COMPOUND_0]] = core::simd::Simd::from_array(
// CHECK-NEXT:                             [
// CHECK-NEXT:                                 slate_support::bf16::to_bits(
// CHECK-NEXT:                                     slate_support::bf16::from_bits(16448u16),
// CHECK-NEXT:                                 ) as u16,
// CHECK-NEXT:                                 slate_support::bf16::to_bits(
// CHECK-NEXT:                                     slate_support::bf16::from_bits(16128u16),
// CHECK-NEXT:                                 ) as u16,
// CHECK-NEXT:                                 slate_support::bf16::to_bits(
// CHECK-NEXT:                                     slate_support::bf16::from_bits(16257u16),
// CHECK-NEXT:                                 ) as u16,
// CHECK-NEXT:                                 slate_support::bf16::to_bits(
// CHECK-NEXT:                                     slate_support::bf16::from_bits(16384u16),
// CHECK-NEXT:                                 ) as u16,
// CHECK-NEXT:                             ],
// CHECK-NEXT:                         );
// CHECK-NEXT:                         core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:                     }
// CHECK-NEXT:                 },
// CHECK-NEXT:             ),
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"vector %04x %04x %04x %04x\n".as_ptr(),
// CHECK-NEXT:             bits(slate_support::bf16::from_bits(sum[0])),
// CHECK-NEXT:             bits(slate_support::bf16::from_bits(sum[2])),
// CHECK-NEXT:             bits(slate_support::bf16::from_bits(product[2])),
// CHECK-NEXT:             bits(slate_support::bf16::from_bits(product[3])),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main(argc as _, argv as _) }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
