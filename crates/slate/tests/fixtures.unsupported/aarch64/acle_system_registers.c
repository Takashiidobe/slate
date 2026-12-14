#include <arm_acle.h>
#include <stdint.h>
#include <stdio.h>

__attribute__((noinline)) static void sysregs(void) {
  uint64_t saved = __arm_rsr64("tpidr_el0");
  __arm_wsr64("tpidr_el0", 0x1234);
  uint64_t now = __arm_rsr64("tpidr_el0");
  __arm_wsr64("tpidr_el0", saved);
  printf("sysreg %llx %d\n", (unsigned long long)now, __arm_rsr64("cntvct_el0") != 0);
}

int main(void) {
  sysregs();
  return 0;
}
