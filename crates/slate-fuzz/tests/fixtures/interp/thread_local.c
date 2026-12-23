// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu

_Thread_local int initialized = 5;
static __thread int zeroed;
int file_scope(void) {
  initialized += 1;
  zeroed += 2;
  return initialized * 10 + zeroed;
}

static int next(void) {
  static _Thread_local int count = 3;
  return count++;
}
int block_scope(void) { return next() * 100 + next() * 10 + next(); }

int *address(void) { return &initialized; }
int same_address(void) { return address() == &initialized; }

int jumped_over(void) {
  int k = 1;
  switch (k) {
    static _Thread_local int hidden = 8;
  case 1:
    return hidden;
  }
  return 0;
}

// CHECK: @file_scope: return i32 62
// CHECK-NEXT: @next: return i32 3
// CHECK-NEXT: @block_scope: return i32 345
// CHECK-NEXT: @address: return ptr({{.*}})
// CHECK-NEXT: @same_address: return i32 1
// CHECK-NEXT: @jumped_over: return i32 8
