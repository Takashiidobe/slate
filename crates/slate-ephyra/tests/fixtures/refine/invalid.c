int add_one(int x) { return x + 1; }

// CHECK: violation: invalid target IR: @add_one {{.*}}: invalid add operands i32, u32 for i32
