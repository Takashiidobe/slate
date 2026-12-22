// INTERP-ONLY
// INTERP-ARGS: -target i686-unknown-linux-gnu

typedef __builtin_va_list List;

static int next(List ap) {
  return __builtin_va_arg(ap, int);
}

static int read_twice(int n, ...) {
  List ap, copy;
  __builtin_va_start(ap, n);
  int a = next(ap);
  int b = __builtin_va_arg(ap, int);
  __builtin_va_copy(copy, ap);
  int c = __builtin_va_arg(copy, int);
  int d = __builtin_va_arg(ap, int);
  __builtin_va_end(copy);
  __builtin_va_end(ap);
  return a + b + c + d;
}

int test_by_value(void) { return read_twice(2, 10, 11); }

// CHECK: @test_by_value: return i32 42
