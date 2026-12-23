// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu
#include <complex.h>
#include <ctype.h>
#include <fenv.h>
#include <math.h>
#include <stdlib.h>

int absolute(void) { return abs(-5) * 100 + (int)llabs(-7ll) * 10 + (int)fabs(-2.5) + (fabsf(-0.0f) == 0); }
int signs(void) { return (int)copysign(3.0, -1.0) * -10 + (copysignl(1.0L, -0.0L) < 0); }
int rounding(void) {
  return (int)floor(-1.5) * -100000 + (int)ceil(1.2) * 10000 + (int)trunc(-1.7) * -1000 + (int)round(2.5) * 100 + (int)rint(2.5) * 10 +
         (int)lround(-0.5) * -1;
}
int extremes(void) { return (int)fmin(1.0, NAN) * 100 + (int)fmax(3.0, 2.0) * 10 + (int)fdim(5.0, 3.0) + (int)fdim(3.0, 5.0); }
int remainders(void) { return (int)(fmod(-7.5, 2.0) * -100) + (int)(remainder(7.0, 4.0) * -1); }
int scaling(void) { return (int)ldexp(0.75, 4) * 10 + (scalbn(1.0, 5000) == INFINITY) + (ldexp(1.0, -1074) > 0); }
int roots(void) { return (sqrt(2.0) == 0x1.6a09e667f3bcdp+0) * 10 + (fma(0x1p-30 + 1, 0x1p-30 + 1, -1.0) == 0x1p-29 + 0x1p-60); }
int complex_parts(void) {
  double complex z = 3.0 + 4.0 * I;
  return (int)creal(z) * 10 + (int)cimag(z) + (int)cimag(conj(z));
}
int rounding_modes(void) {
  int before = fegetround() == FE_TONEAREST;
  fesetround(FE_UPWARD);
  int up = (int)rint(1.25);
  fesetround(FE_TOWARDZERO);
  int zero = (int)rint(1.75);
  return before * 1000 + up * 100 + zero * 10 + (fesetround(-1) != 0);
}
int rounding_mode_is_reset(void) { return (int)rint(1.25); }

int abs_overflows(void) { return abs(-2147483647 - 1); }

// CHECK: @absolute: return i32 573
// CHECK-NEXT: @signs: return i32 31
// CHECK-NEXT: @rounding: return i32 221321
// CHECK-NEXT: @extremes: return i32 132
// CHECK-NEXT: @remainders: return i32 151
// CHECK-NEXT: @scaling: return i32 122
// CHECK-NEXT: @roots: return i32 11
// CHECK-NEXT: @complex_parts: return i32 30
// CHECK-NEXT: @rounding_modes: return i32 1211
// CHECK-NEXT: @rounding_mode_is_reset: return i32 1
// CHECK-NEXT: @abs_overflows: ub signed-overflow in abs<i32> at line 33
