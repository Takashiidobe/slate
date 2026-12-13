#include <immintrin.h>
#include <stdio.h>

static void print_i32(const char *name, const int *v, int n) {
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %d", v[i]);
  printf("\n");
}

__attribute__((target("avx512f,avx512vl,avx512vbmi2"), noinline)) static void compress_expand(unsigned mask) {
  int   src[16], out[16], packed[16];
  float fsrc[16], fout[16];
  char  bytes[64], bout[64];
  for (int i = 0; i < 16; i++) {
    src[i]    = i * 3 + 1;
    fsrc[i]   = (float)i + 0.5f;
    packed[i] = -1;
  }
  for (int i = 0; i < 64; i++)
    bytes[i] = (char)i;
  __m512i v = _mm512_loadu_si512(src);

  _mm512_storeu_si512(out, _mm512_maskz_compress_epi32((__mmask16)mask, v));
  print_i32("compress", out, 16);
  _mm512_storeu_si512(out, _mm512_mask_expand_epi32(_mm512_set1_epi32(-7), (__mmask16)mask, v));
  print_i32("expand", out, 16);
  _mm512_mask_compressstoreu_epi32(packed, (__mmask16)mask, v);
  print_i32("compressstore", packed, 16);

  _mm512_storeu_ps(fout, _mm512_maskz_expandloadu_ps((__mmask16)~mask, fsrc));
  printf("expandload");
  for (int i = 0; i < 16; i++)
    printf(" %.1f", fout[i]);
  printf("\n");

  _mm256_storeu_si256((__m256i *)out, _mm256_maskz_compress_epi32((__mmask8)mask, _mm256_loadu_si256((const __m256i *)src)));
  print_i32("compress256", out, 8);
  _mm_storeu_si128((__m128i *)out, _mm_mask_expand_epi32(_mm_set1_epi32(9), (__mmask8)mask, _mm_loadu_si128((const __m128i *)src)));
  print_i32("expand128", out, 4);

  __mmask64 bmask = ((unsigned long long)mask << 32) | mask;
  _mm512_storeu_si512(bout, _mm512_maskz_compress_epi8(bmask, _mm512_loadu_si512(bytes)));
  printf("compress8");
  for (int i = 0; i < 64; i++)
    printf(" %d", bout[i]);
  printf("\n");
}

int main(int argc, char **argv) {
  (void)argv;
  compress_expand(0xa5c3u * (unsigned)argc);
  return 0;
}
