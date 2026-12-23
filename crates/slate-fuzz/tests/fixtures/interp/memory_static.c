// INTERP-ONLY
struct Pair {
  int a;
  int b;
};

struct Outer {
  char tag;
  struct Pair inner;
};

int layout_queries(void) {
  return (int)sizeof(struct Outer) * 100 + (int)_Alignof(struct Outer) * 10 +
         (int)__builtin_offsetof(struct Outer, inner);
}

// CHECK: @layout_queries: return i32 1244
