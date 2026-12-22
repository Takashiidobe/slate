// REFINE-ARGS: -fwrapv
int add_one(int x) {
  return x + 1;
}

// CHECK: @add_one: violation at (i32 2147483647): source return i32 -2147483648, target ub signed-overflow in add<i32>
