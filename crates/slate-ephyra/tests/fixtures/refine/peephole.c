int mul_to_shl(int x) {
  return x * 2;
}

int compare_folds(int x) {
  return x + 1 > x;
}

int signed_div_to_shr(int x) {
  return x / 2;
}

unsigned unsigned_div_to_shr(unsigned u) {
  return u / 2;
}

int add_sub_cancels(int a, int b) {
  return a + b - b;
}

unsigned char char_wraps(unsigned char c, unsigned char d) {
  return (unsigned char)(c + d);
}

int drops_ub_division(int y) {
  int unused = 1 / y;
  return 3;
}

int introduces_division(int y) {
  return y ? 10 / y : 0;
}

int wrong_constant(signed char c) {
  return c * 3;
}

int only_in_source(void) {
  return 1;
}

int signature_changes(int x) {
  return x;
}

// CHECK: @mul_to_shl: violation at (i32 -2): source return i32 -4, target ub negative-shift in shl<i32> at line 2
// CHECK-NEXT: @compare_folds: refines (2013 inputs)
// CHECK-NEXT: @signed_div_to_shr: violation at (i32 -2147483647): source return i32 -1073741823, target return i32 -1073741824
// CHECK-NEXT: @unsigned_div_to_shr: refines (2010 inputs)
// CHECK-NEXT: @add_sub_cancels: refines (2169 inputs)
// CHECK-NEXT: @char_wraps: refines (65536 inputs)
// CHECK-NEXT: @drops_ub_division: refines (2013 inputs)
// CHECK-NEXT: @introduces_division: violation at (i32 0): source return i32 0, target ub division-by-zero in div<i32> at line 30
// CHECK-NEXT: @wrong_constant: violation at (i8 100): source return i32 300, target return i32 0
// CHECK-NEXT: @only_in_source: mismatch: not defined in target
// CHECK-NEXT: @signature_changes: mismatch: signature differs
