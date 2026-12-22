// INTERP-ONLY
// INTERP-ARGS: --flavor=gcc -target x86_64-unknown-linux-gnu

typedef int V4 __attribute__((vector_size(16)));

int dynamic_shuffle(void) {
  V4 a = {1, 10, 20, 30}, b = {2, 12, 22, 32};
  V4 mask = {9, -3, 4, -1};
  V4 v = __builtin_shuffle(a, b, mask);
  return v[0] + v[3];
}

// CHECK: @dynamic_shuffle: return i32 42
