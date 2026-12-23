int f(void) { return 1; }

// CHECK: @f: lifted C rejected: behavior changed: {{.*}}
// CHECK-NEXT: @f: violation at (): source return i32 1, target return i32 2
