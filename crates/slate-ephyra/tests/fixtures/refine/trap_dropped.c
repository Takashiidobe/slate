// REFINE-ARGS: -ftrapv
int add_one(int x) {
  return x + 1;
}

int neg(int x) {
  return -x;
}

// CHECK: @add_one: violation at (i32 2147483647): source trap in add<i32> at line 3, target return i32 -2147483648
// CHECK-NEXT: @neg: refines (2013 inputs)
