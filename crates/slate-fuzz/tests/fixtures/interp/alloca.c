// INTERP-ONLY
// INTERP-ARGS: --flavor=gcc -target x86_64-unknown-linux-gnu

int outlives_its_block(void) {
  int *p;
  {
    p = __builtin_alloca(4 * sizeof(int));
    p[3] = 42;
  }
  return p[3];
}

int spacing(void) {
  char *a = __builtin_alloca(16);
  char *b = __builtin_alloca(16);
  return (int)((unsigned long)a - (unsigned long)b);
}

int aligned(void) {
  char *a = __builtin_alloca_with_align(3, 512);
  return (int)((unsigned long)a % 64);
}

static int *leak(void) { return __builtin_alloca(sizeof(int)); }
int freed_on_return(void) { return *leak(); }

static long address(void) { return (long)__builtin_alloca(16); }
int stack_is_reused(void) { return address() == address(); }

int too_far(void) {
  int *p = __builtin_alloca(8);
  p[2] = 1;
  return 0;
}

// CHECK: @outlives_its_block: return i32 42
// CHECK-NEXT: @spacing: return i32 32
// CHECK-NEXT: @aligned: return i32 0
// CHECK-NEXT: @leak: return ptr(Some(Dangling)+0)
// CHECK-NEXT: @freed_on_return: ub use-after-scope in {{.*}}
// CHECK-NEXT: @address: {{.*}}
// CHECK-NEXT: @stack_is_reused: return i32 1
// CHECK-NEXT: @too_far: ub {{.*}}
