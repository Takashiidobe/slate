#include <immintrin.h>
#include <stdio.h>

static void print_bytes(const char *name, const void *p, int n) {
  const unsigned char *b = p;
  printf("%s", name);
  for (int i = 0; i < n; i++)
    printf(" %02x", b[i]);
  printf("\n");
}

__attribute__((target("avx512f,avx512vl,avx512bw"), noinline)) static void truncations(unsigned mask, int seed) {
  int       d[16];
  long long q[8];
  short     w[32];
  for (int i = 0; i < 16; i++)
    d[i] = seed * 0x01010101 * (i + 1);
  for (int i = 0; i < 8; i++)
    q[i] = (long long)seed * 0x0102030405060708ll * (i + 1);
  for (int i = 0; i < 32; i++)
    w[i] = (short)(seed * 0x0123 * (i + 1));
  __m512i vd = _mm512_loadu_si512(d);
  __m512i vq = _mm512_loadu_si512(q);
  __m512i vw = _mm512_loadu_si512(w);

  __m256i dw = _mm512_cvtepi32_epi16(vd);
  print_bytes("pmovdw", &dw, 32);
  __m128i db = _mm512_mask_cvtepi32_epi8(_mm_set1_epi8(0x55), (__mmask16)mask, vd);
  print_bytes("pmovdb", &db, 16);
  __m256i qd = _mm512_maskz_cvtepi64_epi32((__mmask8)mask, vq);
  print_bytes("pmovqd", &qd, 32);
  __m128i qw = _mm512_cvtepi64_epi16(vq);
  print_bytes("pmovqw", &qw, 16);
  __m128i qb = _mm512_mask_cvtepi64_epi8(_mm_set1_epi8(0x33), (__mmask8)mask, vq);
  print_bytes("pmovqb", &qb, 16);
  __m256i wb = _mm512_cvtepi16_epi8(vw);
  print_bytes("pmovwb", &wb, 32);
  __m128i dw256 = _mm256_mask_cvtepi32_epi16(_mm_set1_epi16(-1), (__mmask8)mask, _mm512_castsi512_si256(vd));
  print_bytes("pmovdw256", &dw256, 16);
}

int main(int argc, char **argv) {
  (void)argv;
  truncations(0xb6u * (unsigned)argc, argc);
  return 0;
}
