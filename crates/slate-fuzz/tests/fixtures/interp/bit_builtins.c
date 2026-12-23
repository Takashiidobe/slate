// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu

int count_zeros(void) {
  return __builtin_clz(1u) * 100 + __builtin_ctzll(1ull << 40) + __builtin_clzll(1);
}
int count_zeros_generic(void) {
  unsigned _BitInt(12) x = 0x30;
  return __builtin_clzg(x) * 100 + __builtin_ctzg(x) * 10 + __builtin_clzg((unsigned)0, 7);
}
int population(void) {
  return __builtin_popcount(0xff0f) * 100 + __builtin_parity(7) * 10 + __builtin_popcountg((unsigned char)255);
}
int find_first(void) { return __builtin_ffs(0) * 100 + __builtin_ffs(8) * 10 + __builtin_ffsll(1ll << 32); }
int redundant_sign_bits(void) { return __builtin_clrsb(0) * 10000 + __builtin_clrsb(-1) * 100 + __builtin_clrsb(-256); }
int byte_swaps(void) {
  return (__builtin_bswap16(0x1234) == 0x3412) + (__builtin_bswap32(0x12345678) == 0x78563412) * 10 +
         (__builtin_bswap64(0x0102030405060708) == 0x0807060504030201) * 100;
}
int bit_reversal(void) { return __builtin_bitreverse8(0x13) * 1000 + (__builtin_bitreverse32(1) == 0x80000000u); }
int rotations(void) {
  return (__builtin_rotateleft32(0x80000001u, 33) == 3) * 100 + (__builtin_rotateright8(1, 1) == 0x80) * 10 +
         (__builtin_rotateleft64(5, 0) == 5);
}
int carry_chain(void) {
  unsigned c1, c2, b;
  unsigned low = __builtin_addc(0xffffffffu, 1u, 1u, &c1);
  unsigned high = __builtin_addc(5u, 0u, c1, &c2);
  unsigned diff = __builtin_subc(0u, 0u, 1u, &b);
  return low * 1000 + high * 100 + c1 * 10 + c2 + b * 10000 + (diff == 0xffffffffu) * 100000;
}

typedef int V4 __attribute__((vector_size(16)));
typedef float F4 __attribute__((vector_size(16)));
int elementwise_integers(void) {
  V4 a = __builtin_elementwise_abs((V4){-3, 4, -2147483647 - 1, 0});
  V4 s = __builtin_elementwise_add_sat((V4){2147483647, -2147483647, 1, 5}, (V4){1, -5, 1, -7});
  unsigned char u = __builtin_elementwise_sub_sat((unsigned char)3, (unsigned char)9);
  return (a[0] * 10 + a[1]) * 100 + (a[2] < 0) + (s[0] == 2147483647) * 10 + (s[1] == -2147483647 - 1) * 1000 + s[2] + s[3] + u;
}
int elementwise_floats(void) {
  F4 v = {1.5f, -1.5f, 2.5f, -0.4f};
  F4 f = __builtin_elementwise_floor(v), c = __builtin_elementwise_ceil(v), t = __builtin_elementwise_trunc(v);
  F4 r = __builtin_elementwise_round(v), e = __builtin_elementwise_roundeven(v), a = __builtin_elementwise_abs(v);
  return (int)(f[1] * -1 + c[0] * 10 + t[1] * -100 + r[2] * 1000 + e[2] * 10000 + (a[1] == 1.5f) * 100000);
}

int zero_has_no_leading_bit(void) { return __builtin_clz(0); }

// CHECK: @count_zeros: return i32 3203
// CHECK-NEXT: @count_zeros_generic: return i32 647
// CHECK-NEXT: @population: return i32 1218
// CHECK-NEXT: @find_first: return i32 73
// CHECK-NEXT: @redundant_sign_bits: return i32 313123
// CHECK-NEXT: @byte_swaps: return i32 111
// CHECK-NEXT: @bit_reversal: return i32 200001
// CHECK-NEXT: @rotations: return i32 111
// CHECK-NEXT: @carry_chain: return i32 111610
// CHECK-NEXT: @elementwise_integers: return i32 4411
// CHECK-NEXT: @elementwise_floats: return i32 123122
// CHECK-NEXT: @zero_has_no_leading_bit: ub builtin-argument in __builtin_clz<i32> at line 48
