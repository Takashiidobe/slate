// INTERP-ONLY
// INTERP-ARGS: --flavor=gcc -std=gnu23 -target x86_64-unknown-linux-gnu

static int sum(int n) {
  int a[n];
  for (int i = 0; i < n; i++)
    a[i] = i;
  int s = 0;
  for (int i = 0; i < n; i++)
    s += a[i];
  return s + (int)sizeof a;
}
int one_dimension(void) { return sum(5); }

static int strided(int n, int m) {
  int a[n][m];
  a[1][2] = 5;
  int(*p)[m] = a;
  p++;
  return (*p)[2] * 100 + (int)(p - a) * 10 + (int)sizeof(int[n][m]) / 8;
}
int two_dimensions(void) { return strided(2, 4); }

static int parameter(int n, int m, int a[n][m]) { return a[1][1]; }
int adjusted_parameter(void) {
  int a[2][3] = {{1, 2, 3}, {4, 5, 6}};
  return parameter(2, 3, a);
}

static int fixed_outer(int n) {
  int b[3][n];
  b[2][1] = 4;
  return b[2][1] + (int)sizeof b;
}
int fixed_around_variable(void) { return fixed_outer(2); }

static int cast(int n) {
  int x[6] = {1, 2, 3, 4, 5, 6};
  return ((int(*)[n])x)[1][0];
}
int captured_in_cast(void) { return cast(4); }

static int zeroed(int n) {
  int a[n] = {};
  return a[n - 1] + a[0];
}
int empty_initializer(void) { return zeroed(3); }

static int through_typedef(int n) {
  typedef int T[n];
  n = 1;
  T t;
  t[2] = 3;
  return (int)sizeof t + t[2];
}
int typedef_extent(void) { return through_typedef(4); }

static int jump(int n) {
  int r = 0;
again:;
  int a[n];
  a[n - 1] = n;
  r += a[n - 1] * (int)sizeof a;
  if (--n > 0)
    goto again;
  return r;
}
int redeclared_by_goto(void) { return jump(3); }

static int record(int n) {
  struct S {
    int head;
    int tail[n];
  } s;
  s.head = 3;
  s.tail[n - 1] = 4;
  return s.head + s.tail[n - 1] + (int)sizeof s;
}
int record_member(void) { return record(3); }

int out_of_bounds(void) {
  int n = 3;
  int a[n];
  a[n] = 1;
  return 0;
}

int not_positive(void) {
  int n = 0;
  int a[n];
  return 0;
}

int same_object_after_goto(void) {
  int *p = 0, i = 0, r = 0;
again:;
  int x;
  x = i + 40;
  if (!p)
    p = &x;
  r = *p;
  if (i++ < 2)
    goto again;
  return r;
}

struct Flexible {
  int count;
  short items[];
};
struct Flexible global_flexible = {3, {10, 20, 30}};
int flexible_member(void) {
  static struct Flexible local = {2, {4, 5}};
  struct Flexible *p = &global_flexible;
  return p->items[2] + p->count + local.items[1];
}
int flexible_out_of_bounds(void) { return global_flexible.items[3]; }

// CHECK: @one_dimension: return i32 30
// CHECK-NEXT: @two_dimensions: return i32 514
// CHECK-NEXT: @adjusted_parameter: return i32 5
// CHECK-NEXT: @fixed_around_variable: return i32 28
// CHECK-NEXT: @captured_in_cast: return i32 5
// CHECK-NEXT: @empty_initializer: return i32 0
// CHECK-NEXT: @typedef_extent: return i32 19
// CHECK-NEXT: @redeclared_by_goto: return i32 56
// CHECK-NEXT: @record_member: return i32 23
// CHECK-NEXT: @out_of_bounds: ub out-of-bounds in {{.*}}
// CHECK-NEXT: @not_positive: ub array-extent in declaration of a
// CHECK-NEXT: @same_object_after_goto: return i32 42
// CHECK-NEXT: @flexible_member: return i32 38
// CHECK-NEXT: @flexible_out_of_bounds: ub out-of-bounds in {{.*}}
