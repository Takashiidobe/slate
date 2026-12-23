int f(void) { int a[1]; a[0] = 1; return a[0]; }

// CHECK: @f: lifted C rejected: entry was skipped by the lifter
// CHECK-NEXT: @f: violation at (): source return i32 1, target return i32 2
