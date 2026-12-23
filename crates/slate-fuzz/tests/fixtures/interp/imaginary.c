// INTERP-ONLY
// INTERP-ARGS: --flavor=clang -target x86_64-unknown-linux-gnu

static double _Imaginary imaginary(double y) {
  union {
    double real;
    double _Imaginary imaginary;
  } u = {y};
  return u.imaginary;
}
static double part(double _Imaginary y) { return __imag__(double _Complex) y; }
static int digits(double _Complex z) { return (int)(__real__ z * 100 + __imag__ z); }

int real_and_imaginary_products(void) {
  return (int)(part(3.0 * imaginary(2)) * 100 + imaginary(3) * imaginary(-5)) * 10 + (int)part(imaginary(2) * 3.0);
}
int quotients(void) {
  return (int)(imaginary(6) / imaginary(2)) * 100 + (int)part(imaginary(8) / 2.0) * 10 + (int)(part(6.0 / imaginary(3)) * -1);
}
int sums(void) { return (int)part(imaginary(2) + imaginary(3)) * 10 + (int)part(imaginary(2) - imaginary(1)); }
int mixed_sums_are_complex(void) {
  return digits(3.0 + imaginary(4)) * 1000 + digits(5.0 - imaginary(-6));
}
int imaginary_minus_real(void) { return digits(imaginary(7) - -2.0); }
int complex_sums(void) {
  double _Complex z = 1.0 + imaginary(2);
  return digits(z + imaginary(3)) * 1000 + digits(imaginary(9) - -z);
}
int complex_products(void) {
  double _Complex z = 3.0 + imaginary(-4);
  return digits(z * imaginary(2)) * 1000 + digits(imaginary(2) * z);
}
int complex_quotients(void) {
  double _Complex z = -6.0 + imaginary(8);
  return digits(z / imaginary(2)) * 1000 + digits(imaginary(25) / (3.0 + imaginary(4)));
}
int sign_of_zero(void) {
  double _Complex z = imaginary(-0.0);
  return (__builtin_signbit(__real__ z) != 0) * 10 + (__builtin_signbit(__imag__ z) != 0);
}
int comparisons(void) {
  double _Complex z = imaginary(2);
  return (imaginary(2) == imaginary(2)) + (0.0 == imaginary(0)) * 10 + (2.0 == imaginary(2)) * 100 +
         (z == imaginary(2)) * 1000 + (2.0 != imaginary(2)) * 10000;
}
int conversions_drop_the_other_domain(void) {
  double _Imaginary i = 5.0;
  double r = imaginary(5);
  double _Imaginary kept = 3.0 + imaginary(4);
  return (int)part(i) * 100 + (int)r * 10 + (int)part(kept);
}
int narrows(void) {
  float _Imaginary f = imaginary(0.1);
  return part(f) == (double)0.1f;
}
int truth_and_negation(void) { return !imaginary(0) * 100 + (imaginary(3) ? 10 : 0) + (int)part(-imaginary(-4)); }
int updates(void) {
  double _Imaginary y = imaginary(3);
  y *= 2.0;
  y += imaginary(1);
  return (int)part(y);
}
int product_of_two_in_a_sum(void) {
  double x = 10;
  return (int)(x + imaginary(2) * imaginary(3));
}

// CHECK: @real_and_imaginary_products: return i32 6156
// CHECK-NEXT: @quotients: return i32 342
// CHECK-NEXT: @sums: return i32 51
// CHECK-NEXT: @mixed_sums_are_complex: return i32 304506
// CHECK-NEXT: @imaginary_minus_real: return i32 207
// CHECK-NEXT: @complex_sums: return i32 105111
// CHECK-NEXT: @complex_products: return i32 806806
// CHECK-NEXT: @complex_quotients: return i32 403403
// CHECK-NEXT: @sign_of_zero: return i32 1
// CHECK-NEXT: @comparisons: return i32 11011
// CHECK-NEXT: @conversions_drop_the_other_domain: return i32 4
// CHECK-NEXT: @narrows: return i32 1
// CHECK-NEXT: @truth_and_negation: return i32 114
// CHECK-NEXT: @updates: return i32 7
// CHECK-NEXT: @product_of_two_in_a_sum: return i32 4
