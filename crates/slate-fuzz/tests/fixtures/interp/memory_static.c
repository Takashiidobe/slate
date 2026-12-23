// INTERP-ONLY
struct Pair {
  int a;
  int b;
};

struct Outer {
  char tag;
  struct Pair inner;
};

int string_literal_index(void) {
  const char *s = "hello";
  return s[1];
}

int layout_queries(void) {
  return (int)sizeof(struct Outer) * 100 + (int)_Alignof(struct Outer) * 10 +
         (int)__builtin_offsetof(struct Outer, inner);
}

const int ro_global = 12;

int write_readonly_global(void) {
  int *p = (int *)&ro_global;
  *p = 99;
  return ro_global;
}

// CHECK: @string_literal_index: return i32 101
// CHECK-NEXT: @layout_queries: return i32 1244
// CHECK-NEXT: @write_readonly_global: ub readonly-write in store<i32> at line 26
