// INTERP-ONLY
// INTERP-ARGS: --flavor=gcc -std=gnu89 -O2 -target x86_64-unknown-linux-gnu

static int constant(int x) { return __builtin_constant_p(x); }
int is_constant(void) { return constant(3); }
int either_answer(void) { return constant(3) ? 7 : 7; }

static unsigned long size(char *p, int minimum) {
  return minimum ? __builtin_object_size(p, 2) : __builtin_object_size(p, 0);
}
static char buffer[10];
int remaining_size(void) { return (int)size(buffer + 4, 0); }
int minimum_size(void) { return (int)size(buffer + 4, 1); }
int past_the_end(void) { return (int)size(buffer + 10, 1); }

int complex_equals_real(void) {
  _Complex double z = 2.0;
  _Atomic(double) r = 2.0;
  return (z == r) * 100 + (r != z) * 10 + (z == 3.0);
}

union Overlap {
  char *p;
  struct {
    unsigned a : 4;
    unsigned b;
  } s;
};
int clears_part_of_pointer(void) {
  union Overlap u;
  char c;
  u.p = &c;
  __builtin_clear_padding(&u.s);
  return u.s.a == ((unsigned long)&c & 15);
}

// CHECK: @is_constant: unspecified: return i32 0 | return i32 1
// CHECK-NEXT: @either_answer: return i32 7
// CHECK-NEXT: @remaining_size: unspecified: return i32 6 | return i32 -1
// CHECK-NEXT: @minimum_size: unspecified: return i32 6 | return i32 0
// CHECK-NEXT: @past_the_end: return i32 0
// CHECK-NEXT: @complex_equals_real: return i32 100
// CHECK-NEXT: @clears_part_of_pointer: return i32 1
