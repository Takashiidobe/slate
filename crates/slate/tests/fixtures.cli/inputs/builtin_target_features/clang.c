typedef float v8sf __attribute__((vector_size(32)));

unsigned no_feature(unsigned a, unsigned b) { return __builtin_ia32_bextr_u32(a, b); }

__attribute__((target("bmi"))) unsigned own_feature(unsigned a, unsigned b) {
  return __builtin_ia32_bextr_u32(a, b);
}

__attribute__((target("avx2"))) v8sf implied_feature(v8sf a, v8sf b) {
  return __builtin_ia32_maxps256(a, b);
}

void *lwp_missing(void) { return __builtin_ia32_slwpcb(); }

unsigned long long baseline(void) { return __builtin_ia32_rdtsc(); }
