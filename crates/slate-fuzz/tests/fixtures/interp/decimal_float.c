// INTERP-ONLY
// INTERP-ARGS: --flavor=gcc -target x86_64-unknown-linux-gnu
typedef unsigned long long u64;

static u64 bits64(_Decimal64 x) {
  u64 b;
  __builtin_memcpy(&b, &x, sizeof b);
  return b;
}
static unsigned bits32(_Decimal32 x) {
  unsigned b;
  __builtin_memcpy(&b, &x, sizeof b);
  return b;
}
static u64 mixed128(_Decimal128 x) {
  u64 b[2];
  __builtin_memcpy(b, &x, sizeof b);
  return b[0] * 3 + b[1];
}

int exact_tenths(void) { return (0.1dd + 0.2dd == 0.3dd) * 10 + (0.1 + 0.2 == 0.3); }
u64 sum_keeps_trailing_zeros(void) { return bits64(1.10dd + 2.2dd); }
u64 product(void) { return bits64(-1.25dd * 4.00dd); }
u64 quotient_is_rounded(void) { return bits64(2.dd / 3.dd); }
u64 exact_quotient_drops_zeros(void) { return bits64(10.dd / 4.dd); }
unsigned tie_rounds_to_even(void) { return bits32((_Decimal32)1.0000005dd) + bits32((_Decimal32)1.0000015dd); }
unsigned large_coefficient(void) { return bits32(9999999.df); }
u64 decimal128_quotient(void) { return mixed128(1.dl / 7.dl); }
unsigned overflow_and_underflow(void) { return bits32(9e96df * 10.df) ^ bits32(1e-101df / 3.df); }
u64 from_double(void) { return bits64((_Decimal64)0.1); }
int to_double(void) { return (double)0.1dd == 0.1; }
int integers(void) { return (int)((_Decimal64)-7 / 2.dd) * -10 + (int)123.99df; }
u64 zero_keeps_its_exponent(void) { return bits64(0.00dd) ^ bits64(-0.dd); }
int increments(void) {
  _Decimal32 d = 1.5df;
  d++;
  d *= 2;
  return (int)d;
}
int classification(void) {
  volatile _Decimal64 inf = __builtin_infd64(), nan = __builtin_nand64(""), tiny = 1e-398dd, minus = -0.dd;
  return !!__builtin_isinf(inf) + !!__builtin_isnan(nan) * 10 + !!__builtin_isnormal(tiny) * 100 + !!__builtin_signbit(minus) * 1000 +
         !!__builtin_isfinite(tiny) * 10000 + !minus * 100000;
}
int unordered(void) {
  volatile _Decimal64 nan = __builtin_nand64("");
  return (nan == nan) + (nan != nan) * 10 + (nan < 1.dd) * 100 + (nan >= 1.dd) * 1000;
}
u64 invalid_operations(void) {
  volatile _Decimal64 inf = __builtin_infd64(), zero = 0.dd;
  return bits64(inf - inf) + bits64(1.dd / zero) + bits64(__builtin_fabsd64(-3.dd));
}

_Decimal64 prints_the_value(void) { return -12.50dd; }
int out_of_range(void) { return (int)1e10dd; }

// CHECK: @exact_tenths: return i32 10
// CHECK-NEXT: @sum_keeps_trailing_zeros: return u64 3566850904877433162
// CHECK-NEXT: @product: return u64 12772208543222776656
// CHECK-NEXT: @quotient_is_rounded: return u64 3447416781977725611
// CHECK-NEXT: @exact_quotient_drops_zeros: return u64 3575858104132173849
// CHECK-NEXT: @tie_rounds_to_even: return u32 1595835522
// CHECK-NEXT: @large_coefficient: return u32 1824036479
// CHECK-NEXT: @decimal128_quotient: return u64 13079040175923017720
// CHECK-NEXT: @overflow_and_underflow: return u32 2013265920
// CHECK-NEXT: @from_double: return u64 3441750115311058944
// CHECK-NEXT: @to_double: return i32 1
// CHECK-NEXT: @integers: return i32 153
// CHECK-NEXT: @zero_keeps_its_exponent: return u64 9241386435364257792
// CHECK-NEXT: @increments: return i32 5
// CHECK-NEXT: @classification: return i32 111011
// CHECK-NEXT: @unordered: return i32 10
// CHECK-NEXT: @invalid_operations: return u64 2720174174931779587
// CHECK-NEXT: @prints_the_value: return d64 -1250e-2
// CHECK-NEXT: @out_of_range: ub float-to-int-overflow in float_to_int<i32> at line 55
