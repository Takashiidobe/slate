/* { dg-options "/Zc:preprocessor /O2 /MT /TC" } */
#include <immintrin.h>
#include <intrin.h>
void abort(void);

static int has_avx512(void) {
  int info[4];
  __cpuidex(info, 7, 0);
  return (info[1] & (1 << 16)) && (info[1] & (1 << 31)) && (info[1] & (1 << 30));
}

static void avx512_ops(unsigned mask, int seed) {
  int     out[16];
  __m512i a = _mm512_set1_epi32(seed * 3);
  __m512i b = _mm512_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
  _mm512_storeu_si512(out, _mm512_add_epi32(a, b));
  if (out[15] != seed * 3 + 15)
    abort();
  _mm512_storeu_si512(out, _mm512_mask_add_epi32(a, (__mmask16)mask, a, b));
  if (out[0] != seed * 3 || out[2] != seed * 3 + 2 || out[1] != seed * 3)
    abort();
  if (_mm512_reduce_add_epi32(b) != 120)
    abort();
  if (_mm512_cmplt_epi32_mask(b, a) != (__mmask16)((1u << (seed * 3)) - 1))
    abort();
  __m256i v = _mm256_maskz_mov_epi32((__mmask8)mask, _mm256_set1_epi32(9));
  _mm256_storeu_si256((__m256i *)out, v);
  if (out[0] != 9 || out[1] != 0)
    abort();
}

int main(int argc, char **argv) {
  (void)argv;
  if (has_avx512())
    avx512_ops(0x5555u * (unsigned)argc, argc);
  return 0;
}
