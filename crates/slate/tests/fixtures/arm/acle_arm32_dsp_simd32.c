#include <arm_acle.h>
#include <stdint.h>
#include <stdio.h>

__attribute__((noinline)) static void saturate(int32_t a, int32_t b) {
  printf("ssat %d %d usat %u %u\n", __ssat(a, 8), __ssat(b, 16), __usat(a, 8), __usat(-b, 4));
  printf("qadd %d qsub %d qdbl %d\n", __qadd(a, b), __qsub(b, a), __qdbl(a));
}

__attribute__((noinline)) static void halfword_multiply(int32_t a, int32_t b, int32_t acc) {
  printf("smulbb %d smultt %d smulwb %d\n", __smulbb(a, b), __smultt(a, b), __smulwb(a, b));
  printf("smlabb %d smlawt %d\n", __smlabb(a, b, acc), __smlawt(a, b, acc));
  printf("smuad %d smusd %d smlad %d smlald %lld\n", __smuad(a, b), __smusd(a, b), __smlad(a, b, acc),
         (long long)__smlald(a, b, (int64_t)acc << 20));
}

__attribute__((noinline)) static void simd32(uint32_t a, uint32_t b) {
  printf("sadd16 %08x uqsub8 %08x shasx %08x usad8 %u\n", (uint32_t)__sadd16((int16x2_t)a, (int16x2_t)b),
         (uint32_t)__uqsub8((uint8x4_t)a, (uint8x4_t)b), (uint32_t)__shasx((int16x2_t)a, (int16x2_t)b), __usad8((uint8x4_t)a, (uint8x4_t)b));
  printf("sel %08x uxtb16 %08x sxtab16 %08x\n", (uint32_t)__sel((uint8x4_t)a, (uint8x4_t)b), (uint32_t)__uxtb16(a),
         (uint32_t)__sxtab16((int16x2_t)a, b));
}

__attribute__((noinline)) static void bits(uint32_t x, uint64_t y) {
  __nop();
  printf("clz %u %u cls %u rbit %08x %016llx\n", __clz(x), __clzll(y), __cls(x), __rbit(x), (unsigned long long)__rbitll(y));
}

__attribute__((target("crc"), noinline)) static void crc(uint32_t x) {
  printf("crc32 %08x %08x\n", __crc32w(x, 0x12345678u), __crc32cb(x, 0x9a));
  printf("crc32d %08x %08x\n", __crc32d(x, 0x0123456789abcdefull * x), __crc32cd(x, 0xfedcba9876543210ull));
}

__attribute__((noinline)) static void hints(const uint32_t *p) {
  __pld(p);
  __pld(p + 16);
  __yield();
  printf("clsll %u pld %u\n", __clsll(0xffff0000ull * p[0]), p[1]);
}

int main(int argc, char **argv) {
  (void)argv;
  saturate(300 * argc, -70000 * argc);
  halfword_multiply(0x00057ffd * argc, 0x8001fffe * argc, 1000 * argc);
  simd32(0x7f80ff01u * (unsigned)argc, 0x0102fe7fu * (unsigned)argc);
  crc(0xdeadbeefu * (unsigned)argc);
  bits(0x00f0f001u * (unsigned)argc, 0x0000123456789abcull * (unsigned)argc);
  uint32_t words[32];
  for (int i = 0; i < 32; i++)
    words[i] = (uint32_t)(i * 7 * argc + 1);
  hints(words);
  return 0;
}

// SLATE-FILECHECK-BEGIN armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(link_llvm_intrinsics)]
// CHECK-NEXT: #![feature(arm_target_feature)]
// CHECK-NEXT: #![feature(stdarch_aarch32_crc32)]
// CHECK-NEXT: #![feature(stdarch_arm_dsp)]
// CHECK-NEXT: #![feature(stdarch_arm_hints)]
// CHECK-NEXT: #![feature(stdarch_arm_sat)]
// CHECK-NEXT: #![feature(stdarch_arm_neon_intrinsics)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "llvm-intrinsic" {
// CHECK-NEXT:     #[link_name = "llvm.arm.smusd"]
// CHECK-NEXT:     fn __slate_intrinsic_130ba2a4a1746e2f([[ARG_0:arg[0-9]+]]: i32, [[ARG_1:arg[0-9]+]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.arm.uxtb16"]
// CHECK-NEXT:     fn __slate_intrinsic_6085564f7b7deaf4([[ARG_0]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.arm.sel"]
// CHECK-NEXT:     fn __slate_intrinsic_654ae52171065b15([[ARG_0]]: i32, [[ARG_1]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.arm.usad8"]
// CHECK-NEXT:     fn __slate_intrinsic_669a78b2cc1b94c1([[ARG_0]]: i32, [[ARG_1]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.arm.sxtab16"]
// CHECK-NEXT:     fn __slate_intrinsic_796b631a3a94e5ba([[ARG_0]]: i32, [[ARG_1]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.arm.smuad"]
// CHECK-NEXT:     fn __slate_intrinsic_8663d3146a205459([[ARG_0]]: i32, [[ARG_1]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.arm.shasx"]
// CHECK-NEXT:     fn __slate_intrinsic_9fb5e42a622658cc([[ARG_0]]: i32, [[ARG_1]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.arm.smlad"]
// CHECK-NEXT:     fn __slate_intrinsic_a0801091ec860e2b([[ARG_0]]: i32, [[ARG_1]]: i32, [[ARG_2:arg[0-9]+]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.arm.cls64"]
// CHECK-NEXT:     fn __slate_intrinsic_a92a3177c6eb8449([[ARG_0]]: i64) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.arm.smlald"]
// CHECK-NEXT:     fn __slate_intrinsic_b8901a8c1f7263a8([[ARG_0]]: i32, [[ARG_1]]: i32, [[ARG_2]]: i64) -> i64;
// CHECK-NEXT:     #[link_name = "llvm.arm.sadd16"]
// CHECK-NEXT:     fn __slate_intrinsic_d975f39b9b0ef49([[ARG_0]]: i32, [[ARG_1]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.arm.cls"]
// CHECK-NEXT:     fn __slate_intrinsic_e65eb5144fc62457([[ARG_0]]: i32) -> i32;
// CHECK-NEXT:     #[link_name = "llvm.arm.uqsub8"]
// CHECK-NEXT:     fn __slate_intrinsic_fb24d1b1f13311fb([[ARG_0]]: i32, [[ARG_1]]: i32) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __clz(__t: u32) -> u32 {
// CHECK-NEXT:     __t.leading_zeros() as u32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __clzll(__t: u64) -> u32 {
// CHECK-NEXT:     __t.leading_zeros() as u32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __cls(__t: u32) -> u32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_e65eb5144fc62457(__t as i32) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __clsll(__t: u64) -> u32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_a92a3177c6eb8449(__t as i64) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __rbit(__t: u32) -> u32 {
// CHECK-NEXT:     u32::reverse_bits(__t)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __rbitll(__t: u64) -> u64 {
// CHECK-NEXT:     (u32::reverse_bits(__t as u32) as u64) << 32i32
// CHECK-NEXT:         | (u32::reverse_bits((__t >> 32i32) as u32) as u64)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __sxtab16(__a: i32, __b: i32) -> i32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_796b631a3a94e5ba(__a, __b) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __uxtb16(__a: i32) -> i32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_6085564f7b7deaf4(__a) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __sel(__a: u32, __b: u32) -> u32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_654ae52171065b15(__a as i32, __b as i32) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __uqsub8(__a: u32, __b: u32) -> u32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_fb24d1b1f13311fb(__a as i32, __b as i32) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __usad8(__a: u32, __b: u32) -> u32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_669a78b2cc1b94c1(__a as i32, __b as i32) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __sadd16(__a: i32, __b: i32) -> i32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_d975f39b9b0ef49(__a, __b) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __shasx(__a: i32, __b: i32) -> i32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_9fb5e42a622658cc(__a, __b) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __smlad(__a: i32, __b: i32, __c: i32) -> i32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_a0801091ec860e2b(__a, __b, __c) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __smlald(__a: i32, __b: i32, __c: i64) -> i64 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_b8901a8c1f7263a8(__a, __b, __c) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __smuad(__a: i32, __b: i32) -> i32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_8663d3146a205459(__a, __b) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __smusd(__a: i32, __b: i32) -> i32 {
// CHECK-NEXT:     unsafe { __slate_intrinsic_130ba2a4a1746e2f(__a, __b) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn saturate(a: i32, b: i32) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"ssat %d %d usat %u %u\n".as_ptr(),
// CHECK-NEXT:             core::arch::arm::__ssat::<{ 8u32 }>(a),
// CHECK-NEXT:             core::arch::arm::__ssat::<{ 16u32 }>(b),
// CHECK-NEXT:             core::arch::arm::__usat::<{ 8u32 }>(a),
// CHECK-NEXT:             core::arch::arm::__usat::<{ 4u32 }>(-b),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "qadd {} qsub {} qdbl {}",
// CHECK-NEXT:         unsafe { core::arch::arm::__qadd(a, b) },
// CHECK-NEXT:         unsafe { core::arch::arm::__qsub(b, a) },
// CHECK-NEXT:         unsafe { core::arch::arm::__qdbl(a) }
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn halfword_multiply(a: i32, b: i32, acc: i32) {
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "smulbb {} smultt {} smulwb {}",
// CHECK-NEXT:         unsafe { core::arch::arm::__smulbb(a, b) },
// CHECK-NEXT:         unsafe { core::arch::arm::__smultt(a, b) },
// CHECK-NEXT:         unsafe { core::arch::arm::__smulwb(a, b) }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "smlabb {} smlawt {}",
// CHECK-NEXT:         unsafe { core::arch::arm::__smlabb(a, b, acc) },
// CHECK-NEXT:         unsafe { core::arch::arm::__smlawt(a, b, acc) }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"smuad %d smusd %d smlad %d smlald %lld\n".as_ptr(),
// CHECK-NEXT:             __smuad(a, b),
// CHECK-NEXT:             __smusd(a, b),
// CHECK-NEXT:             __smlad(a, b, acc),
// CHECK-NEXT:             __smlald(a, b, (acc as i64) << 20i32) as i64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn simd32(a: u32, b: u32) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"sadd16 %08x uqsub8 %08x shasx %08x usad8 %u\n".as_ptr(),
// CHECK-NEXT:             __sadd16(a as i32, b as i32) as u32,
// CHECK-NEXT:             __uqsub8(a as u32, b as u32) as u32,
// CHECK-NEXT:             __shasx(a as i32, b as i32) as u32,
// CHECK-NEXT:             __usad8(a as u32, b as u32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"sel %08x uxtb16 %08x sxtab16 %08x\n".as_ptr(),
// CHECK-NEXT:             __sel(a as u32, b as u32) as u32,
// CHECK-NEXT:             __uxtb16(a as i32) as u32,
// CHECK-NEXT:             __sxtab16(a as i32, b as i32) as u32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn bits(x: u32, y: u64) {
// CHECK-NEXT:     unsafe { core::arch::arm::__nop() };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"clz %u %u cls %u rbit %08x %016llx\n".as_ptr(),
// CHECK-NEXT:             __clz(x),
// CHECK-NEXT:             __clzll(y),
// CHECK-NEXT:             __cls(x),
// CHECK-NEXT:             __rbit(x),
// CHECK-NEXT:             __rbitll(y) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[target_feature(enable = "crc")]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: unsafe fn crc(x: u32) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"crc32 %08x %08x\n".as_ptr(),
// CHECK-NEXT:             core::arch::arm::__crc32w(x, 0x12345678u32),
// CHECK-NEXT:             core::arch::arm::__crc32cb(x, 154u8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"crc32d %08x %08x\n".as_ptr(),
// CHECK-NEXT:             core::arch::arm::__crc32d(x, 0x0123456789abcdefu64.wrapping_mul(x as u64)),
// CHECK-NEXT:             core::arch::arm::__crc32cd(x, 0xfedcba9876543210u64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn hints(p: &[u32]) {
// CHECK-NEXT:     unsafe { core::arch::arm::__yield() };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"clsll %u pld %u\n".as_ptr(),
// CHECK-NEXT:             __clsll(0xffff0000u64.wrapping_mul(p[0] as u64)),
// CHECK-NEXT:             p[1],
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     saturate(300 * argc, -70000 * argc);
// CHECK-NEXT:     halfword_multiply(
// CHECK-NEXT:         0x00057ffd * argc,
// CHECK-NEXT:         0x8001fffeu32.wrapping_mul(argc as u32) as i32,
// CHECK-NEXT:         1000 * argc,
// CHECK-NEXT:     );
// CHECK-NEXT:     simd32(
// CHECK-NEXT:         0x7f80ff01u32.wrapping_mul(argc as u32),
// CHECK-NEXT:         0x0102fe7fu32.wrapping_mul(argc as u32),
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe { crc(0xdeadbeefu32.wrapping_mul(argc as u32)) };
// CHECK-NEXT:     bits(
// CHECK-NEXT:         0x00f0f001u32.wrapping_mul(argc as u32),
// CHECK-NEXT:         0x0000123456789abcu64.wrapping_mul((argc as u32) as u64),
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut words: [u32; 32] = [0u32; 32];
// CHECK-NEXT:     for i in 0i32..32i32 {
// CHECK-NEXT:         words[i as usize] = (i * 7 * argc + 1) as u32;
// CHECK-NEXT:     }
// CHECK-NEXT:     hints(words.as_slice());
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
