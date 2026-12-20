// INTERP-ONLY
struct Pair {
  int a;
  int b;
};

struct Outer {
  char tag;
  struct Pair inner;
};

struct Bits {
  unsigned a : 3;
  unsigned b : 5;
  int c : 4;
};

union Pun {
  int i;
  unsigned char bytes[4];
};

int addr_and_deref(void) {
  int x = 10;
  int *p = &x;
  *p = 42;
  return x;
}

int double_pointer(void) {
  int x = 1;
  int *p = &x;
  int **pp = &p;
  **pp = 9;
  return x;
}

int array_sum(void) {
  int a[4] = {10, 20, 30, 40};
  int sum = 0;
  for (int i = 0; i < 4; i++)
    sum += a[i];
  return sum;
}

int array_write(void) {
  int a[3] = {1, 2, 3};
  a[1] = 7;
  return a[0] + a[1] + a[2];
}

int array_2d(void) {
  int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
  return m[1][2] * 10 + m[0][1];
}

int array_partial_zero_fill(void) {
  int a[5] = {7};
  return a[0] + a[4];
}

int array_uninit_element(void) {
  int a[3];
  a[0] = 1;
  return a[1];
}

int struct_fields(void) {
  struct Pair p = {3, 4};
  p.a = 10;
  return p.a + p.b;
}

int struct_copy_partial_init(void) {
  struct Pair p;
  p.a = 5;
  struct Pair q = p;
  return q.a;
}

int struct_uninit_field(void) {
  struct Pair p;
  p.a = 5;
  return p.b;
}

int struct_nested(void) {
  struct Outer o = {'x', {2, 8}};
  return o.tag + o.inner.a * o.inner.b;
}

int struct_designated(void) {
  struct Pair p = {.b = 9};
  return p.a * 10 + p.b;
}

int union_type_pun(void) {
  union Pun u;
  u.i = 0x01020304;
  return u.bytes[0] + (u.bytes[1] << 8) + (u.bytes[2] << 16) + (u.bytes[3] << 24);
}

int bitfields_rw(void) {
  struct Bits b = {0};
  b.a = 5;
  b.b = 17;
  b.c = -3;
  return (int)b.a + (int)b.b + b.c;
}

int bitfield_uninit_sibling(void) {
  struct Bits b;
  b.a = 5;
  return (int)b.b;
}

int compound_literal_auto(void) {
  int *p = (int[3]){2, 4, 6};
  return p[0] + p[1] + p[2];
}

int compound_literal_struct(void) {
  return (struct Pair){11, 22}.b;
}

int compound_literal_loop(void) {
  int total = 0;
  for (int i = 0; i < 3; i++) {
    int *p = &(int){0};
    *p += 1;
    total += *p;
  }
  return total;
}

int string_literal_index(void) {
  const char *s = "hello";
  return s[1];
}

int layout_queries(void) {
  return (int)sizeof(struct Outer) * 100 + (int)_Alignof(struct Outer) * 10 +
         (int)__builtin_offsetof(struct Outer, inner);
}

static int *escape_local(void) {
  int x = 5;
  return &x;
}

int use_after_return(void) {
  int *p = escape_local();
  return *p;
}

int use_after_block(void) {
  int *p = 0;
  {
    int x = 7;
    p = &x;
  }
  return *p;
}

const int ro_global = 12;

int write_readonly_global(void) {
  int *p = (int *)&ro_global;
  *p = 99;
  return ro_global;
}

// CHECK: @addr_and_deref: return i32 42
// CHECK-NEXT: @double_pointer: return i32 9
// CHECK-NEXT: @array_sum: return i32 100
// CHECK-NEXT: @array_write: return i32 11
// CHECK-NEXT: @array_2d: return i32 62
// CHECK-NEXT: @array_partial_zero_fill: return i32 7
// CHECK-NEXT: @array_uninit_element: ub uninitialized-read in read<i32> at line 65
// CHECK-NEXT: @struct_fields: return i32 14
// CHECK-NEXT: @struct_copy_partial_init: return i32 5
// CHECK-NEXT: @struct_uninit_field: ub uninitialized-read in read<i32> at line 84
// CHECK-NEXT: @struct_nested: return i32 136
// CHECK-NEXT: @struct_designated: return i32 9
// CHECK-NEXT: @union_type_pun: return i32 16909060
// CHECK-NEXT: @bitfields_rw: return i32 19
// CHECK-NEXT: @bitfield_uninit_sibling: ub uninitialized-read in read<u32> at line 114
// CHECK-NEXT: @compound_literal_auto: return i32 12
// CHECK-NEXT: @compound_literal_struct: return i32 22
// CHECK-NEXT: @compound_literal_loop: return i32 3
// CHECK-NEXT: @string_literal_index: return i32 101
// CHECK-NEXT: @layout_queries: return i32 1244
// CHECK-NEXT: @escape_local: unsupported: pointer return from @escape_local
// CHECK-NEXT: @use_after_return: ub use-after-scope in deref<ptr<i32>> at line 153
// CHECK-NEXT: @use_after_block: ub use-after-scope in deref<ptr<i32>> at line 162
// CHECK-NEXT: @write_readonly_global: ub readonly-write in store<i32> at line 169
