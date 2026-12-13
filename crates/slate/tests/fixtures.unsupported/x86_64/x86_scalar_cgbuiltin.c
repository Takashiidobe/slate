#include <immintrin.h>
#include <x86intrin.h>
#include <stdio.h>

__attribute__((noinline)) static void bit_counts(unsigned short h, unsigned w, unsigned long long q) {
  printf("tzcnt %u %u %llu\n", __tzcnt_u16(h), __tzcnt_u32(w), __tzcnt_u64(q));
  printf("lzcnt %u %u %llu\n", __lzcnt16(h), __lzcnt32(w), __lzcnt64(q));
  printf("tzcnt0 %u %u %llu\n", __tzcnt_u16(0), __tzcnt_u32(0), __tzcnt_u64(0));
}

__attribute__((target("bmi2"), noinline)) static void deposit_extract(unsigned w, unsigned long long q) {
  printf("pdep %08x %016llx\n", _pdep_u32(w, 0xf0f0f0f0u), _pdep_u64(q, 0x00ff00ff00ff00ffull));
  printf("pext %08x %016llx\n", _pext_u32(w, 0xff00ff00u), _pext_u64(q, 0xf0f0f0f0f0f0f0f0ull));
}

__attribute__((target("adx"), noinline)) static void carries(unsigned a, unsigned long long b) {
  unsigned           lo32;
  unsigned long long lo64;
  unsigned char      c1 = _addcarryx_u32(1, a, 0xffffffffu, &lo32);
  unsigned char      c2 = _addcarryx_u64(c1, b, 1ull, &lo64);
  printf("addcarryx %u %08x %u %016llx\n", c1, lo32, c2, lo64);
  unsigned char b1 = _subborrow_u32(0, 0u, a, &lo32);
  unsigned char b2 = _subborrow_u64(b1, b, b, &lo64);
  printf("subborrow %u %08x %u %016llx\n", b1, lo32, b2, lo64);
}

__attribute__((target("rdrnd,rdseed"), noinline)) static void randoms(void) {
  unsigned short     h;
  unsigned           w;
  unsigned long long q;
  int                ok = 0;
  for (int i = 0; i < 100 && !ok; i++)
    ok = _rdrand16_step(&h) & _rdrand32_step(&w) & _rdrand64_step(&q);
  printf("rdrand %d\n", ok);
  ok = 0;
  for (int i = 0; i < 1000 && !ok; i++)
    ok = _rdseed16_step(&h) & _rdseed32_step(&w) & _rdseed64_step(&q);
  printf("rdseed %d\n", ok);
}

__attribute__((noinline)) static void timestamps(void) {
  unsigned           aux   = 0xffffffffu;
  unsigned long long first = __rdtsc();
  unsigned long long next  = __rdtscp(&aux);
  printf("rdtscp %d %d\n", next >= first, aux < 0x10000000u);
}

__attribute__((noinline)) static void streams(int *w, long long *q) {
  _mm_stream_si32(w, 0x1234);
  _mm_stream_si64(q, 0x123456789ll);
  _mm_sfence();
  printf("movnti %x %llx\n", *w, *q);
}

__attribute__((target("xsave"), noinline)) static void save_restore(void) {
  static unsigned char area[4096] __attribute__((aligned(64)));
  _xsave(area, 3);
  _xrstor(area, 3);
  printf("xsave %d\n", area[0] | 1);
}

int main(int argc, char **argv) {
  (void)argv;
  bit_counts((unsigned short)(0x0100 * argc), 0x00080000u * argc, 0x0000010000000000ull * argc);
  deposit_extract(0x12345678u * argc, 0x0123456789abcdefull * argc);
  carries(0x80000000u * argc, 0xffffffffffffffffull);
  if (__builtin_cpu_supports("rdrnd") && __builtin_cpu_supports("rdseed"))
    randoms();
  else
    printf("rdrand 1\nrdseed 1\n");
  timestamps();
  int       w;
  long long q;
  streams(&w, &q);
  save_restore();
  return 0;
}
