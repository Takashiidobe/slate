// INTERP-ONLY
// INTERP-ARGS: -fblocks -target x86_64-unknown-linux-gnu

typedef int (^Unary)(int);
static int apply(Unary b, int x) { return b(x); }
Unary file_scope = ^(int x) {
  return x + 100;
};

int captures(void) {
  int a = 3;
  __block int c = 0;
  struct {
    int q[2];
  } s = {{4, 5}};
  Unary b = ^(int x) {
    c += x;
    return a + x + s.q[1];
  };
  a = 50;
  s.q[1] = 60;
  int r = apply(b, 2);
  return r * 100 + c;
}

int nested(void) {
  int n = 2;
  int (^outer)(void) = ^{
    int (^inner)(void) = ^{
      return n * 3;
    };
    return inner() + n;
  };
  return outer() + file_scope(1);
}

int separate_copies(void) {
  int sum = 0;
  int (^blocks[3])(void);
  for (int i = 0; i < 3; i++) {
    int v = i + 1;
    if (i == 0)
      blocks[0] = ^{
        return v;
      };
    sum = sum * 10 + ^{
      return v;
    }();
  }
  return sum;
}

int null_block(void) {
  Unary b = 0;
  return b == 0;
}

int dead_block(void) {
  Unary b;
  {
    int v = 4;
    b = ^(int x) {
      return x + v;
    };
  }
  return b(1);
}

// CHECK: @captures: return i32 1002
// CHECK-NEXT: @nested: return i32 109
// CHECK-NEXT: @separate_copies: return i32 123
// CHECK-NEXT: @null_block: return i32 1
// CHECK-NEXT: @dead_block: ub use-after-scope in {{.*}}
