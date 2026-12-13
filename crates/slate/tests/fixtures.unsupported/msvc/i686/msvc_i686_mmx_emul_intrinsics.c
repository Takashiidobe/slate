/* { dg-options "/Zc:preprocessor /O2 /MT /TC" } */
#include <intrin.h>
#include <stdio.h>

static __declspec(noinline) void mmx(int seed) {
  __m64 a = _mm_set_pi16(1, 2, 3, (short)seed), b = _mm_set1_pi16(7);
  __m64 c = _mm_add_pi16(a, b);
  __m64 d = _m_pmullw(c, a);
  __m64 e = _mm_unpacklo_pi8(d, _mm_cmpgt_pi16(c, b));
  __m64 f = _mm_srli_pi32(_mm_sub_pi8(e, a), 3);
  int lo = _mm_cvtsi64_si32(d), hi = _mm_cvtsi64_si32(_mm_srli_si64(f, 32));
  _mm_empty();
  printf("mmx %08x %08x\n", lo, hi);
}

static __declspec(noinline) void ssse3_mmx(int seed) {
  __m64 a = _mm_set_pi8(-8, 7, -6, 5, -4, 3, (char)-seed, 1), b = _mm_set1_pi8(3);
  __m64 r = _mm_abs_pi8(a);
  __m64 s = _mm_maddubs_pi16(r, b);
  __m64 t = _mm_shuffle_pi8(s, _mm_set_pi8(0, 1, 2, 3, 4, 5, 6, 7));
  int lo = _mm_cvtsi64_si32(t);
  _mm_empty();
  printf("ssse3 %08x\n", lo);
}

static __declspec(noinline) void emul(int seed) {
  unsigned long long m = __emulu(0xffffffffu, (unsigned)seed + 1);
  long long          s = __emul(-3, seed);
  unsigned long long l = __ll_lshift(0x123456789ll * seed, 4);
  long long          r = __ll_rshift(-0x123456789ll * seed, 8);
  unsigned long long u = __ull_rshift(0x8000000000000000ull, seed + 3);
  printf("emul %llu %lld %llu %lld %llu\n", m, s, l, r, u);
}

static __declspec(noinline) void interlocked64(int seed) {
  volatile long long v = 0x123456789ll * seed;
  long long old = _InterlockedCompareExchange64(&v, 5, 0x123456789ll * seed);
  printf("cmpxchg8b %lld %lld\n", old, v);
}

int main(int argc, char **argv) {
  (void)argv;
  mmx(argc);
  ssse3_mmx(argc);
  emul(argc);
  interlocked64(argc);
  return 0;
}
