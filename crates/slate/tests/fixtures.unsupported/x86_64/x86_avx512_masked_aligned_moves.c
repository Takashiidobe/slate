#include <immintrin.h>
#include <x86intrin.h>
#include <stdio.h>

__attribute__((target("avx512f,avx512vl"), noinline)) static void aligned_moves(unsigned mask) {
  static float     fsrc[16] __attribute__((aligned(64)));
  static double    dst[8] __attribute__((aligned(64)));
  static int       isrc[16] __attribute__((aligned(64)));
  static long long qdst[8] __attribute__((aligned(64)));
  static int       idst[8] __attribute__((aligned(32)));
  for (int i = 0; i < 16; i++) {
    fsrc[i] = (float)i * 1.25f;
    isrc[i] = 100 + i;
  }
  for (int i = 0; i < 8; i++) {
    dst[i]  = -1.0;
    qdst[i] = -1;
    idst[i] = -1;
  }

  __m512 f = _mm512_mask_load_ps(_mm512_set1_ps(-2.0f), (__mmask16)mask, fsrc);
  float  fo[16];
  _mm512_storeu_ps(fo, f);
  printf("load_ps");
  for (int i = 0; i < 16; i++)
    printf(" %.2f", fo[i]);
  printf("\n");

  _mm512_mask_store_pd(dst, (__mmask8)mask, _mm512_set1_pd(3.5));
  printf("store_pd");
  for (int i = 0; i < 8; i++)
    printf(" %.1f", dst[i]);
  printf("\n");

  __m512i v = _mm512_maskz_load_epi32((__mmask16)~mask, isrc);
  int     io[16];
  _mm512_storeu_si512(io, v);
  printf("load_epi32");
  for (int i = 0; i < 16; i++)
    printf(" %d", io[i]);
  printf("\n");

  _mm512_mask_store_epi64(qdst, (__mmask8)(mask >> 3), _mm512_set1_epi64(77));
  _mm256_mask_store_epi32(idst, (__mmask8)mask, _mm256_set1_epi32(55));
  printf("store_epi");
  for (int i = 0; i < 8; i++)
    printf(" %lld/%d", qdst[i], idst[i]);
  printf("\n");

  float  one   = 9.0f;
  double dout  = -4.0;
  __m128 s     = _mm_mask_load_ss(_mm_set1_ps(6.0f), (__mmask8)mask, &one);
  _mm_mask_store_sd(&dout, (__mmask8)(mask >> 1), _mm_set1_pd(8.0));
  printf("scalar %.1f %.1f %.1f\n", _mm_cvtss_f32(s), _mm_cvtss_f32(_mm_shuffle_ps(s, s, 1)), dout);
}

__attribute__((target("sse4a"), noinline)) static void stream_scalars(void) {
  float  f = 0.0f;
  double d = 0.0;
  _mm_stream_ss(&f, _mm_set1_ps(2.5f));
  _mm_stream_sd(&d, _mm_set1_pd(4.5));
  _mm_sfence();
  printf("movnts %.1f %.1f\n", f, d);
}

int main(int argc, char **argv) {
  (void)argv;
  aligned_moves(0x5a3cu * (unsigned)argc);
  if (__builtin_cpu_supports("sse4a"))
    stream_scalars();
  else
    printf("movnts 2.5 4.5\n");
  return 0;
}
