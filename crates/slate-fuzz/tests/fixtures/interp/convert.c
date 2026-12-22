int char_truncate(void) {
  signed char c = -3;
  c += 200;
  unsigned char u = 300;
  return c * 1000 + u;
}

int short_sign_extend(void) {
  short s = (short)0xFFFE;
  unsigned short us = (unsigned short)s;
  return s + us;
}

long long widen_unsigned(void) {
  int i = -1;
  unsigned long long a = (unsigned)i;
  unsigned long long b = i;
  return (long long)(a + (b >> 32));
}

int int128(void) {
  long long ll = 1LL << 40;
  unsigned __int128 w = (unsigned __int128)ll * ll;
  return (int)(w >> 70);
}

int bool_conversions(void) {
  _Bool t = 3;
  _Bool f = 0;
  return t * 10 + f + (_Bool)-1;
}

_Bool bool_result(void) {
  int x = 7;
  return x;
}

enum Color { Red = 1, Green = 5, Blue = -2 };

int enum_round_trip(void) {
  enum Color c = Green;
  enum Color d = (enum Color)(c + Blue);
  return d * 10 + Red;
}

int bit_precise(void) {
  unsigned _BitInt(7) a = 100;
  a += 50;
  _BitInt(12) b = -2048;
  return a + (b >> 3);
}

// CHECK: @char_truncate: return i32 -58956
// CHECK-NEXT: @short_sign_extend: return i32 65532
// CHECK-NEXT: @widen_unsigned: return i64 8589934590
// CHECK-NEXT: @int128: return i32 1024
// CHECK-NEXT: @bool_conversions: return i32 11
// CHECK-NEXT: @bool_result: return bool 1
// CHECK-NEXT: @enum_round_trip: return i32 31
// CHECK-NEXT: @bit_precise: return i32 -234
