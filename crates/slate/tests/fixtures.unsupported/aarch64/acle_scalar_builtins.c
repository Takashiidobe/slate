/* { dg-options "-march=armv8.5-a" } */
#include <arm_acle.h>
#include <stdint.h>
#include <stdio.h>

__attribute__((noinline)) static void bits(uint32_t x, uint64_t y) {
  __nop();
  printf("clz %u %u %u %u\n", __clz(x), __clzl(y), __clzll(y >> 7), __clz(0));
  printf("cls %u %u %u\n", __cls(x), __clsll(y), __cls(0xffffffffu));
  printf("rbit %08x %016llx\n", __rbit(x), (unsigned long long)__rbitll(y));
}

__attribute__((noinline)) static void fp(double d, float f) {
  printf("jcvt %d %d\n", __jcvt(d), __jcvt(d * 1e12));
  printf("rint %.1f %.1f %.1f %.1f\n", __rint32z(d), __rint64x(d), __rint32xf(f), __rint64zf(f * 1e20f));
}

__attribute__((noinline)) static void sysregs(void) {
  uint64_t saved = __arm_rsr64("tpidr_el0");
  __arm_wsr64("tpidr_el0", 0x1234);
  uint64_t now = __arm_rsr64("tpidr_el0");
  __arm_wsr64("tpidr_el0", saved);
  printf("sysreg %llx %d\n", (unsigned long long)now, __arm_rsr64("cntvct_el0") != 0);
}

__attribute__((target("rand"), noinline)) static void random_numbers(void) {
  uint64_t v;
  int      failed = 1;
  for (int i = 0; i < 100 && failed; i++)
    failed = __rndr(&v) | __rndrrs(&v);
  printf("rndr %d\n", !failed);
}

int main(int argc, char **argv) {
  (void)argv;
  bits(0x00f0f001u * (unsigned)argc, 0x0000123456789abcull * (unsigned)argc);
  fp(-2.5e9 * argc, 3.75f * argc);
  sysregs();
  random_numbers();
  return 0;
}
