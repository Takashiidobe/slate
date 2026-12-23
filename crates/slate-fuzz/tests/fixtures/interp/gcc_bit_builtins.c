// INTERP-ONLY
// INTERP-ARGS: --flavor=gcc -std=gnu23 -target x86_64-unknown-linux-gnu

int leading(void) {
  unsigned char x = 0x1c;
  return __builtin_stdc_leading_zeros(x) * 1000 + __builtin_stdc_leading_ones((unsigned char)0xe0) * 100 +
         __builtin_stdc_first_leading_one(x) * 10 + __builtin_stdc_first_leading_zero(x);
}
int trailing(void) {
  unsigned char x = 0x1c;
  return __builtin_stdc_trailing_zeros(x) * 1000 + __builtin_stdc_trailing_ones((unsigned char)7) * 100 +
         __builtin_stdc_first_trailing_one(x) * 10 + __builtin_stdc_first_trailing_zero(x);
}
int none_found(void) {
  return __builtin_stdc_first_leading_one(0u) * 10 + __builtin_stdc_first_trailing_zero(0xffffffffu) +
         __builtin_stdc_leading_zeros(0u);
}
int counts(void) {
  return __builtin_stdc_count_ones(0xffu) * 100 + __builtin_stdc_count_zeros((unsigned char)3) * 10 +
         __builtin_stdc_has_single_bit(64u);
}
int powers(void) {
  return __builtin_stdc_bit_width(100u) * 10000 + __builtin_stdc_bit_floor(100u) * 100 + __builtin_stdc_bit_ceil(5u) +
         __builtin_stdc_bit_floor(0u) + __builtin_stdc_bit_ceil(0u);
}
int rotate(void) {
  return __builtin_stdc_rotate_left((unsigned char)0x81, 1) * 1000 + __builtin_stdc_rotate_right((unsigned char)0x81, 1);
}
int generic(void) { return __builtin_parityg(7ull) * 100 + __builtin_clrsbg(-1ll); }

// CHECK: @leading: return i32 3341
// CHECK-NEXT: @trailing: return i32 2331
// CHECK-NEXT: @none_found: return i32 32
// CHECK-NEXT: @counts: return i32 861
// CHECK-NEXT: @powers: return i32 76409
// CHECK-NEXT: @rotate: return i32 3192
// CHECK-NEXT: @generic: return i32 163
