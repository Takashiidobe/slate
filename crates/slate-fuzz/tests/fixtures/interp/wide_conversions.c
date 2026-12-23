// INTERP-ONLY
// INTERP-ARGS: --flavor=gcc -std=c23 -target x86_64-unknown-linux-gnu

typedef _BitInt(256) Wide;
typedef unsigned _BitInt(200) Unsigned;

static Wide shifted(int bits) { return (Wide)1 << bits; }

int exact(void) { return (double)shifted(200) == 0x1p200 && (float)-shifted(100) == -0x1p100f; }
int ties_to_even(void) {
  Wide even = shifted(200) + shifted(147);
  Wide above = even + 1;
  Wide odd = shifted(200) + 3 * shifted(147);
  return ((double)even == 0x1p200) * 100 + ((double)above == 0x1.0000000000001p200) * 10 +
         ((double)odd == 0x1.0000000000002p200);
}
int overflows_to_infinity(void) { return (float)shifted(200) == __builtin_inff(); }
int small_value(void) { return (int)(double)(Wide)-1234; }
int to_wide(void) {
  Wide a = (Wide)0x1.8p200;
  Wide b = (Wide)-1234.75;
  return (a == 3 * shifted(199)) * 10 + (b == -1234);
}
int from_long_double(void) { return (Unsigned)0x1.fffffffffffffffep199L == ((Unsigned)-1 >> 136) << 136; }
int unsigned_maximum(void) { return (double)(Unsigned)-1 == 0x1p200; }
int out_of_range(void) { return (int)(Unsigned)0x1p200; }
int not_a_number(void) { return (int)(Wide)__builtin_nan(""); }

// CHECK: @exact: return i32 1
// CHECK-NEXT: @ties_to_even: return i32 111
// CHECK-NEXT: @overflows_to_infinity: return i32 1
// CHECK-NEXT: @small_value: return i32 -1234
// CHECK-NEXT: @to_wide: return i32 11
// CHECK-NEXT: @from_long_double: return i32 1
// CHECK-NEXT: @unsigned_maximum: return i32 1
// CHECK-NEXT: @out_of_range: ub float-to-int-overflow in float_to_int<u200b> at line 26
// CHECK-NEXT: @not_a_number: ub float-to-int-overflow in float_to_int<i256b> at line 27
