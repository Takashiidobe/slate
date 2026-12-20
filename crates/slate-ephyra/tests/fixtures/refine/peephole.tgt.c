int mul_to_shl(int x) {
  return x << 1;
}

int compare_folds(int x) {
  return 1;
}

int signed_div_to_shr(int x) {
  return x >> 1;
}

unsigned unsigned_div_to_shr(unsigned u) {
  return u >> 1;
}

int add_sub_cancels(int a, int b) {
  return a;
}

unsigned char char_wraps(unsigned char c, unsigned char d) {
  return (unsigned char)(c + d);
}

int drops_ub_division(int y) {
  return 3;
}

int introduces_division(int y) {
  return 10 / y;
}

int wrong_constant(signed char c) {
  return c == 100 ? 0 : c * 3;
}

int signature_changes(long x) {
  return (int)x;
}
