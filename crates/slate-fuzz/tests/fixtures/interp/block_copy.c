// INTERP-ONLY
// INTERP-ARGS: -fblocks -target x86_64-unknown-linux-gnu

void *_Block_copy(const void *);
void _Block_release(const void *);
typedef int (^Counter)(void);

static Counter make(int start) {
  __block int count = start;
  int step = 2;
  return (Counter)_Block_copy(^{
    count += step;
    return count;
  });
}
int outlives_function(void) {
  Counter a = make(10);
  Counter b = make(20);
  a();
  int r = a() * 100 + b();
  _Block_release(a);
  _Block_release(b);
  return r;
}

int shares_variable(void) {
  __block int x = 1;
  int (^copy)(void) = (Counter)_Block_copy(^{
    return ++x;
  });
  x = 5;
  copy();
  return x;
}

// CHECK: @outlives_function: return i32 1422
// CHECK-NEXT: @shares_variable: return i32 6
