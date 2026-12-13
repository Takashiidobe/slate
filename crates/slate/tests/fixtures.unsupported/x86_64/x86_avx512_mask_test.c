#include <immintrin.h>
#include <stdio.h>

__attribute__((target("avx512f,avx512dq,avx512bw"), noinline)) static void mask_tests(unsigned long long a, unsigned long long b) {
  __mmask16 a16 = (__mmask16)a, b16 = (__mmask16)b;
  __mmask8  a8 = (__mmask8)a, b8 = (__mmask8)b;
  __mmask32 a32 = (__mmask32)a, b32 = (__mmask32)b;
  __mmask64 a64 = a, b64 = b;
  unsigned char carry;
  printf("kortest16 %d %d\n", _mm512_kortestc(a16, b16), _mm512_kortestz(a16, b16));
  printf("kortestc8 %u kortestz8 %u\n", _kortestc_mask8_u8(a8, b8), _kortestz_mask8_u8(a8, b8));
  unsigned char zero = _kortest_mask16_u8(a16, b16, &carry);
  printf("kortest16 %u %u\n", zero, carry);
  zero = _kortest_mask32_u8(a32, b32, &carry);
  printf("kortest32 %u %u\n", zero, carry);
  zero = _kortest_mask64_u8(a64, b64, &carry);
  printf("kortest64 %u %u\n", zero, carry);
  printf("ktest8 %u %u\n", _ktestc_mask8_u8(a8, b8), _ktestz_mask8_u8(a8, b8));
  printf("ktest16 %u %u\n", _ktestc_mask16_u8(a16, b16), _ktestz_mask16_u8(a16, b16));
  printf("ktest32 %u %u\n", _ktestc_mask32_u8(a32, b32), _ktestz_mask32_u8(a32, b32));
  zero = _ktest_mask64_u8(a64, b64, &carry);
  printf("ktest64 %u %u\n", zero, carry);
}

int main(int argc, char **argv) {
  (void)argv;
  unsigned long long scale = (unsigned long long)argc;
  mask_tests(0xffff0000ffff0000ull * scale, 0x0000ffff0000ffffull * scale);
  mask_tests(0ull, 0ull);
  mask_tests(0x00ff00ff00ff00ffull * scale, 0x00f000f000f000f0ull * scale);
  return 0;
}
