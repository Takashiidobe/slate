// INTERP-ONLY
// INTERP-ARGS: -std=gnu17 -target x86_64-unknown-linux-gnu

typedef __builtin_va_list List;
struct Pair { int left, right; };

static int next(List *list) {
  return __builtin_va_arg(*list, int);
}

static int collect(int n, ...) {
  List ap, copy;
  __builtin_va_start(ap, n);
  int first = next(&ap);
  __builtin_va_copy(copy, ap);
  double a = __builtin_va_arg(ap, double);
  double b = __builtin_va_arg(copy, double);
  __builtin_va_end(ap);
  struct Pair pair = __builtin_va_arg(copy, struct Pair);
  int *p = __builtin_va_arg(copy, int *);
  __builtin_va_end(copy);
  return first + (int)(a + b) + pair.left + pair.right + *p;
}

static int nested(int depth, ...) {
  List ap;
  __builtin_va_start(ap, depth);
  int a = __builtin_va_arg(ap, int);
  if (depth)
    a += nested(depth - 1, a + 1, 10);
  int b = __builtin_va_arg(ap, int);
  __builtin_va_end(ap);
  return a + b;
}

static int excess(int n, ...) {
  List ap;
  __builtin_va_start(ap, n);
  return __builtin_va_arg(ap, int);
}

static int wrong_type(int n, ...) {
  List ap;
  __builtin_va_start(ap, n);
  return (int)__builtin_va_arg(ap, double);
}

static int ended(int n, ...) {
  List ap;
  __builtin_va_start(ap, n);
  __builtin_va_end(ap);
  return __builtin_va_arg(ap, int);
}

static unsigned matching_unsigned(int n, ...) {
  List ap;
  __builtin_va_start(ap, n);
  unsigned x = __builtin_va_arg(ap, unsigned);
  __builtin_va_end(ap);
  return x;
}

static int read_aliases(List a, List b) {
  int first = __builtin_va_arg(a, int);
  return first + __builtin_va_arg(b, int);
}

static int shared(int n, ...) {
  List ap;
  __builtin_va_start(ap, n);
  int result = read_aliases(ap, ap);
  __builtin_va_end(ap);
  return result;
}

static int no_tail(int n, ...) {
  List ap;
  __builtin_va_start(ap, n);
  __builtin_va_end(ap);
  return n;
}

int test_promotions_and_copy(void) {
  int x = 20;
  int (*f)(int, ...) = collect;
  return f(4, (short)5, 2.5f, (struct Pair){4, 8}, &x);
}

int test_recursive(void) { return nested(1, 5, 21); }
int test_excess(void) { return excess(0); }
int test_wrong_type(void) { return wrong_type(1, 42); }
int test_ended(void) { return ended(1, 42); }
int test_matching_unsigned(void) { return matching_unsigned(1, 42); }
int test_shared(void) { return shared(2, 20, 22); }
int test_no_tail(void) { return no_tail(42); }

static int later();
int test_early_call(void) { return later((short)42); }
static int later(int x) { return x; }

static int old_style(x) short x; { return x; }
int test_old_style(void) { return old_style((short)42); }

static int empty() { return 42; }
int test_empty(void) { return empty(); }

// CHECK: @test_promotions_and_copy: return i32 42
// CHECK-NEXT: @test_recursive: return i32 42
// CHECK-NEXT: @test_excess: ub variadic-arguments-exhausted in va_arg<i32> at line 39
// CHECK-NEXT: @test_wrong_type: ub variadic-argument-type in va_arg<f64> at line 45
// CHECK-NEXT: @test_ended: ub invalid-va-list in va_arg<i32> at line 52
// CHECK-NEXT: @test_matching_unsigned: return i32 42
// CHECK-NEXT: @test_shared: return i32 42
// CHECK-NEXT: @test_no_tail: return i32 42
// CHECK-NEXT: @test_early_call: return i32 42
// CHECK-NEXT: @test_old_style: return i32 42
// CHECK-NEXT: @empty: return i32 42
// CHECK-NEXT: @test_empty: return i32 42
