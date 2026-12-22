int pick(int x) {
  __asm__ volatile("");
  return x == 1 ? 4 : 0;
}

// CHECK: @pick: inconclusive: asm
