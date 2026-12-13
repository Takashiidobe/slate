#include <immintrin.h>
#include <x86intrin.h>
#include <stdio.h>

__attribute__((target("clwb"), noinline)) static int write_back(int *slot) {
  *slot = 41;
  _mm_clwb(slot);
  _mm_sfence();
  return *slot + 1;
}

__attribute__((target("crc32"), noinline)) static unsigned crc_bytes(void) {
  unsigned crc = __crc32b(0u, 0x12u);
  crc          = __crc32w(crc, 0x3456u);
  return __crc32d(crc, 0x789abcdeu);
}

__attribute__((target("rdpid"), noinline)) static int cpu_id_in_range(void) { return _rdpid_u32() < 4096u; }

__attribute__((target("fsgsbase"), noinline)) static int fs_base_set(void) { return _readfsbase_u64() != 0; }

__attribute__((target("serialize"), noinline)) static int serialized(void) {
  _serialize();
  return 1;
}

int main(void) {
  int slot = 0;
  printf("clwb %d\n", write_back(&slot));
  printf("crc32 %08x\n", crc_bytes());
  printf("rdpid %d\n", __builtin_cpu_supports("rdpid") ? cpu_id_in_range() : 1);
  printf("fsgsbase %d\n", fs_base_set());
  printf("serialize %d\n", __builtin_cpu_supports("serialize") ? serialized() : 1);
  return 0;
}
