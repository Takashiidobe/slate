void load_barrier(void) { __asm__ volatile("dmb ishld" ::: "memory"); }
