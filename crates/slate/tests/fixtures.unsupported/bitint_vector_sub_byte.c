typedef _BitInt(4) nibbles __attribute__((ext_vector_type(4)));

static nibbles add_nibbles(nibbles left, nibbles right) {
  return left + right;
}

static nibbles abs_nibbles(nibbles value) {
  return __builtin_elementwise_abs(value);
}

int main(void) {
  nibbles small = {7, -8, 1, -1};
  nibbles sum = add_nibbles(small, small);
  if (sum[0] != -2 || sum[1] != 0 || sum[2] != 2 || sum[3] != -2)
    return 1;
  nibbles absolute = abs_nibbles(small);
  if (absolute[0] != 7 || absolute[1] != -8 || absolute[2] != 1 ||
      absolute[3] != 1)
    return 2;
  return 0;
}
