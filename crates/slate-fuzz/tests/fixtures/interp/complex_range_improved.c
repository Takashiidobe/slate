// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu -fcomplex-arithmetic=improved

static _Complex double divide(_Complex double a, _Complex double b) { return a / b; }
static _Complex double multiply(_Complex double a, _Complex double b) { return a * b; }

int large_division(void) {
  _Complex double z = divide(__builtin_complex(1e200, 1e200), __builtin_complex(1e200, 1e200));
  return __builtin_isnan(__real__ z) ? 2 : (__real__ z == 1.0);
}
int infinite_product(void) {
  double inf = __builtin_inf();
  _Complex double z = multiply(__builtin_complex(inf, inf), __builtin_complex(0.0, 1.0));
  return __builtin_isnan(__real__ z) ? 2 : (__real__ z == -inf);
}
// CHECK: @large_division: return i32 1
// CHECK-NEXT: @infinite_product: return i32 2
