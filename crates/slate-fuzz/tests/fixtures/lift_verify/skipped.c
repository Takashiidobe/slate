static int g(int n, ...) { return n; }
int f(void) { return g(1); }

// CHECK: @f: lifted C rejected: entry was skipped by the lifter
// CHECK-NEXT: @f: violation at (): source return i32 1, target return i32 2
