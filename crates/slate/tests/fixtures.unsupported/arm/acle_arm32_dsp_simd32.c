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
}

int main(int argc, char **argv) {
  (void)argv;
  saturate(300 * argc, -70000 * argc);
  halfword_multiply(0x00057ffd * argc, 0x8001fffe * argc, 1000 * argc);
  simd32(0x7f80ff01u * (unsigned)argc, 0x0102fe7fu * (unsigned)argc);
  crc(0xdeadbeefu * (unsigned)argc);
  bits(0x00f0f001u * (unsigned)argc, 0x0000123456789abcull * (unsigned)argc);
  return 0;
}
