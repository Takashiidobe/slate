// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu

static _Complex double multiply(_Complex double a, _Complex double b) { return a * b; }
static _Complex double divide(_Complex double a, _Complex double b) { return a / b; }
static _Complex int imul(_Complex int a, _Complex int b) { return a * b; }
static _Complex int idiv(_Complex int a, _Complex int b) { return a / b; }

int multiply_complex(void) {
  _Complex double z = multiply(__builtin_complex(4.0, 2.0), __builtin_complex(6.0, 3.0));
  return (int)(__real__ z + __imag__ z);
}
int divide_complex(void) {
  _Complex double z = divide(__builtin_complex(120.0, 54.0), __builtin_complex(3.0, 0.0));
  return (int)(__real__ z + __imag__ z) - 16;
}
int multiply_mixed(void) {
  _Complex double z = __builtin_complex(10.0, 11.0);
  z = 2.0 * z;
  return (int)(__real__ z + __imag__ z);
}
int divide_mixed(void) {
  _Complex double z = __builtin_complex(40.0, 44.0);
  z = z / 2.0;
  return (int)(__real__ z + __imag__ z);
}
int scalar_divide_complex(void) {
  _Complex double z = __builtin_complex(2.0, 2.0);
  z = 168.0 / z;
  return (int)__real__ z;
}
int integer_multiply(void) {
  _Complex int z = imul(4 + 2i, 6 + 3i);
  return __real__ z + __imag__ z;
}
int integer_divide(void) {
  _Complex int z = idiv(120 + 54i, 3 + 0i);
  return __real__ z + __imag__ z - 16;
}
int integer_divide_zero(void) {
  _Complex int z = idiv(1 + 2i, 0 + 0i);
  return __real__ z;
}
int full_divide_large(void) {
  _Complex double z = divide(__builtin_complex(1e200, 1e200), __builtin_complex(1e200, 1e200));
  return (__real__ z == 1.0) && (__imag__ z == 0.0);
}
int full_multiply_infinity(void) {
  double inf = __builtin_inf();
  _Complex double z = multiply(__builtin_complex(inf, inf), __builtin_complex(0.0, 1.0));
  return (__real__ z == -inf) && (__imag__ z == inf);
}
int full_divide_zero(void) {
  double inf = __builtin_inf();
  _Complex double z = divide(__builtin_complex(1.0, -2.0), __builtin_complex(0.0, 0.0));
  return (__real__ z == inf) && (__imag__ z == -inf);
}
int full_divide_infinity(void) {
  double inf = __builtin_inf();
  _Complex double z = divide(__builtin_complex(1.0, -2.0), __builtin_complex(inf, inf));
  return (__real__ z == 0.0) && (__imag__ z == 0.0) &&
         __builtin_signbit(__real__ z) && __builtin_signbit(__imag__ z);
}
int full_divide_infinite_numerator(void) {
  double inf = __builtin_inf();
  double nan = __builtin_nan("");
  _Complex double z = divide(__builtin_complex(inf, nan), __builtin_complex(1.0, 1.0));
  return (__real__ z == inf) && (__imag__ z == -inf);
}
int mixed_signed_zero(void) {
  _Complex double z = __builtin_complex(1.0, -0.0);
  z = z + 1.0;
  return __builtin_signbit(__imag__ z);
}
int full_nan(void) {
  double nan = __builtin_nan("");
  _Complex double z = multiply(__builtin_complex(nan, 1.0), __builtin_complex(1.0, 1.0));
  return __builtin_isnan(__real__ z) && __builtin_isnan(__imag__ z);
}
int single_precision(void) {
  _Complex float a = __builtin_complex(4.0f, 2.0f);
  _Complex float b = __builtin_complex(6.0f, 3.0f);
  _Complex float z = a * b;
  return (int)(__real__ z + __imag__ z);
}
int extended_precision(void) {
  _Complex long double a = __builtin_complex(4.0L, 2.0L);
  _Complex long double b = __builtin_complex(6.0L, 3.0L);
  _Complex long double z = a * b;
  return (int)(__real__ z + __imag__ z);
}
int integer_overflow(void) {
  _Complex int a = 2147483647 + 0i;
  _Complex int z = imul(a, 2 + 0i);
  return __real__ z;
}
int integer_mixed(void) {
  _Complex int z = 14 + 7i;
  z = 4 * z / 2;
  return __real__ z + __imag__ z;
}
int integer_divide_overflow(void) {
  _Complex int z = (-2147483647 - 1) + 0i;
  z = z / -1;
  return __real__ z;
}
int single_division(void) {
  _Complex float a = __builtin_complex(120.0f, 54.0f);
  _Complex float b = __builtin_complex(3.0f, 0.0f);
  _Complex float z = a / b;
  return (int)(__real__ z + __imag__ z) - 16;
}
int extended_division(void) {
  _Complex long double a = __builtin_complex(120.0L, 54.0L);
  _Complex long double b = __builtin_complex(3.0L, 0.0L);
  _Complex long double z = a / b;
  return (int)(__real__ z + __imag__ z) - 16;
}

// CHECK: @multiply_complex: return i32 42
// CHECK-NEXT: @divide_complex: return i32 42
// CHECK-NEXT: @multiply_mixed: return i32 42
// CHECK-NEXT: @divide_mixed: return i32 42
// CHECK-NEXT: @scalar_divide_complex: return i32 42
// CHECK-NEXT: @integer_multiply: return i32 42
// CHECK-NEXT: @integer_divide: return i32 42
// CHECK-NEXT: @integer_divide_zero: ub division-by-zero in div<complex<i32>> at line 7
// CHECK-NEXT: @full_divide_large: return i32 1
// CHECK-NEXT: @full_multiply_infinity: return i32 1
// CHECK-NEXT: @full_divide_zero: return i32 1
// CHECK-NEXT: @full_divide_infinity: return i32 1
// CHECK-NEXT: @full_divide_infinite_numerator: return i32 1
// CHECK-NEXT: @mixed_signed_zero: return i32 1
// CHECK-NEXT: @full_nan: return i32 1
// CHECK-NEXT: @single_precision: return i32 42
// CHECK-NEXT: @extended_precision: return i32 42
// CHECK-NEXT: @integer_overflow: ub signed-overflow in mul<complex<i32>> at line 6
// CHECK-NEXT: @integer_mixed: return i32 42
// CHECK-NEXT: @integer_divide_overflow: ub division-overflow in div<complex<i32>> at line {{[0-9]+}}
// CHECK-NEXT: @single_division: return i32 42
// CHECK-NEXT: @extended_division: return i32 42
