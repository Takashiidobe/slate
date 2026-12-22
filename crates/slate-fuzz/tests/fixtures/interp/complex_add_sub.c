// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu

int complex_add(void) {
  _Complex double a = __builtin_complex(20.0, 4.0);
  _Complex double b = __builtin_complex(10.0, 8.0);
  _Complex double c = a + b;
  return (int)(__real__ c + __imag__ c);
}
int complex_sub_mixed(void) {
  _Complex double a = __builtin_complex(4.0, -10.0);
  _Complex double b = 36.0 - a;
  return (int)(__real__ b + __imag__ b);
}
int complex_integer(void) {
  _Complex int a = 12 + 20i;
  _Complex int b = 8 + 2i;
  _Complex int c = a + b;
  return __real__ c + __imag__ c;
}
// CHECK: @complex_add: return i32 42
// CHECK-NEXT: @complex_sub_mixed: return i32 42
// CHECK-NEXT: @complex_integer: return i32 42
