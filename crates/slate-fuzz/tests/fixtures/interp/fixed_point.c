// INTERP-ONLY
// INTERP-ARGS: --flavor=clang -target x86_64-unknown-linux-gnu -ffixed-point

static _Accum third = 0.33334k;

int bits_of_literals(void) { return (int)((0.5r == 0.5hr) + (third * 3.0k > 0.99k) * 10 + (1.5uk > 1.25uk) * 100); }
int adds_and_subtracts(void) {
  _Accum a = 1.5k, b = 2.25k;
  return (int)((a + b) * 100) * 1000 + (int)((a - b) * -100);
}
int product_rounds_down(void) {
  _Accum e = 0x1p-15, half = -0.5k;
  return (e * half == -e) + (-e * half == 0) * 10;
}
int quotient_rounds_down(void) {
  _Accum q = -1.0k / 3.0k;
  return (int)(q * 32768);
}
int shifts(void) {
  _Accum e = 0x1p-15, three = 3.0k;
  return ((-3 * e) >> 1 == -2 * e) + (int)(three << 2) * 10 + (int)((three >> 1) * 10) * 1000;
}
int to_integer_truncates(void) { return (int)-1.5k * -10 + (int)1.99k; }
int from_floating_truncates(void) {
  double d = -0x1.8p-15;
  return (_Accum)d == (_Accum)-0x1p-15;
}
int to_floating(void) { return (int)((double)-2.75k * -100) + (int)((float)0.5r * 10); }
int converts_between_types(void) {
  _Accum a = 0.75k;
  _Fract f = a;
  short _Fract s = f;
  long _Accum l = f;
  unsigned _Accum u = a;
  return (f == 0.75r) + (s == 0.75hr) * 10 + (l == 0.75lk) * 100 + (u == 0.75uk) * 1000;
}
int saturates(void) {
  _Sat short _Fract s = 0.75hr;
  s += 0.75hr;
  _Sat _Fract low = -1.0k;
  low = -low;
  _Sat unsigned _Accum u = 1.0uk;
  u -= 2.0uk;
  _Sat _Accum big = 1e30;
  return (s == __SACCUM_MAX__ - __SACCUM_MAX__ + 0.9921875k) + (low == 0.999969482421875r) * 10 + (u == 0) * 100 +
         (int)big / 1000 * 1000;
}
int saturating_shift(void) {
  _Sat _Accum a = 40000.0k;
  a <<= 3;
  return (int)a;
}
int compares_and_negates(void) {
  _Accum a = -1.25k;
  return (a < 0) + (-a > 1) * 10 + !a * 100 + (a ? 1000 : 0);
}
int increments(void) {
  _Accum a = 0.5k;
  a++;
  ++a;
  a--;
  return (int)(a * 10);
}
int wide_types(void) {
  long _Accum a = 3.0lk, b = 0.5lk;
  return (int)(a * b * 100) + (int)(a / b);
}

int overflows(void) {
  _Accum a = 60000.0k;
  return (int)(a + a);
}
int minimum_negated(void) {
  _Fract f = -0.5r - 0.5r;
  return -f < 0;
}
int divides_by_zero(void) {
  _Accum a = 1.0k, z = 0;
  return (int)(a / z);
}
int shifts_too_far(void) {
  _Accum a = 1.0k;
  int n = 32;
  return (int)(a >> n);
}
int out_of_range_float(void) {
  double d = 1e10;
  return (int)(_Accum)d;
}

// CHECK: @bits_of_literals: return i32 111
// CHECK-NEXT: @adds_and_subtracts: return i32 375075
// CHECK-NEXT: @product_rounds_down: return i32 11
// CHECK-NEXT: @quotient_rounds_down: return i32 -10923
// CHECK-NEXT: @shifts: return i32 15121
// CHECK-NEXT: @to_integer_truncates: return i32 11
// CHECK-NEXT: @from_floating_truncates: return i32 1
// CHECK-NEXT: @to_floating: return i32 280
// CHECK-NEXT: @converts_between_types: return i32 1111
// CHECK-NEXT: @saturates: return i32 65111
// CHECK-NEXT: @saturating_shift: return i32 65535
// CHECK-NEXT: @compares_and_negates: return i32 1011
// CHECK-NEXT: @increments: return i32 15
// CHECK-NEXT: @wide_types: return i32 156
// CHECK-NEXT: @overflows: ub fixed-point-overflow in add<fixed<i32, 15>> at line 71
// CHECK-NEXT: @minimum_negated: ub fixed-point-overflow in neg<fixed<i16, 15>> at line 75
// CHECK-NEXT: @divides_by_zero: ub division-by-zero in div<fixed<i32, 15>> at line 79
// CHECK-NEXT: @shifts_too_far: ub shift-amount in shr<fixed<i32, 15>> at line 84
// CHECK-NEXT: @out_of_range_float: ub fixed-point-overflow in float_to_fixed<fixed<i32, 15>> at line 88
