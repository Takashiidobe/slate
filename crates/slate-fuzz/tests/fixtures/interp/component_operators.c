// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu

typedef int V4 __attribute__((ext_vector_type(4)));
typedef float F4 __attribute__((ext_vector_type(4)));

int vector_unary(void) {
  V4 a = {1, -2, 3, -4};
  V4 b = -a, c = ~a;
  return b[1] + c[2] + 44;
}

int vector_compare(void) {
  V4 a = {1, 2, 3, 4};
  V4 b = a > 2;
  return b[0] + b[2] + 43;
}

int float_vector_compare(void) {
  F4 a = {1, 2, 3, 4};
  V4 b = a <= 2;
  return b[0] + b[2] + 43;
}

int complex_compare(void) {
  _Complex double a = __builtin_complex(2.0, 3.0);
  _Complex double b = __builtin_complex(2.0, 4.0);
  return (a != b) + (a == a) + 40;
}

int complex_negate(void) {
  _Complex double a = __builtin_complex(-20.0, -22.0);
  a = -a;
  return (int)(__real__ a + __imag__ a);
}

int complex_conjugate(void) {
  _Complex double a = __builtin_complex(20.0, -22.0);
  a = ~a;
  return (int)(__real__ a + __imag__ a);
}

// CHECK: @vector_unary: return i32 42
// CHECK-NEXT: @vector_compare: return i32 42
// CHECK-NEXT: @float_vector_compare: return i32 42
// CHECK-NEXT: @complex_compare: return i32 42
// CHECK-NEXT: @complex_negate: return i32 42
// CHECK-NEXT: @complex_conjugate: return i32 42
