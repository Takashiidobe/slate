// INTERP-ONLY
int fshl_u32(void) {
  unsigned a = 0x12345678u;
  unsigned b = 0x9abcdef0u;
  return (int)__builtin_elementwise_fshl(a, b, 8u);
}

int fshr_u32(void) {
  unsigned a = 0x12345678u;
  unsigned b = 0x9abcdef0u;
  return (int)__builtin_elementwise_fshr(a, b, 8u);
}

int funnel_shift_edge(void) {
  unsigned a = 0x12345678u;
  unsigned b = 0x9abcdef0u;
  unsigned z = __builtin_elementwise_fshl(a, b, 0u);
  unsigned z2 = __builtin_elementwise_fshr(a, b, 32u);
  unsigned rot = __builtin_elementwise_fshl(0x80000001u, 0x80000001u, 1u);
  return (z == a) * 100 + (z2 == b) * 10 + (rot == 3u);
}

int funnel_shift_bitint(void) {
  unsigned _BitInt(12) hi = 0xabcu;
  unsigned _BitInt(12) lo = 0x123u;
  unsigned _BitInt(12) l = __builtin_elementwise_fshl(hi, lo, (unsigned _BitInt(12))4);
  unsigned _BitInt(12) r = __builtin_elementwise_fshr(hi, lo, (unsigned _BitInt(12))4);
  return (int)l * 4096 + (int)r;
}

int funnel_shift_negative_amount(void) {
  int a = 0x12345678;
  int b = (int)0x9abcdef0u;
  unsigned r = (unsigned)__builtin_elementwise_fshl(a, b, -1);
  unsigned e = __builtin_elementwise_fshl((unsigned)a, (unsigned)b, 31u);
  return r == e;
}

int smax_smin(void) {
  int a = __builtin_elementwise_max(-5, 3);
  int b = __builtin_elementwise_min(-5, 3);
  return a * 100 + b;
}

int umax_umin(void) {
  unsigned a = __builtin_elementwise_max(0xfffffff0u, 7u);
  unsigned b = __builtin_elementwise_min(0xfffffff0u, 7u);
  return (a == 0xfffffff0u) * 10 + (b == 7u);
}

struct Padded {
  char a;
  int b;
  char c;
};

int clear_padding_struct(void) {
  struct Padded s;
  s.a = 11;
  s.b = 22;
  s.c = 33;
  __builtin_clear_padding(&s);
  unsigned char *p = (unsigned char *)&s;
  return s.a * 1000 + s.b * 10 + s.c + p[1] + p[2] + p[3] + p[9] + p[10] + p[11];
}

int padding_uninit_before_clear_ub(void) {
  struct Padded s;
  s.a = 11;
  s.b = 22;
  s.c = 33;
  unsigned char *p = (unsigned char *)&s;
  return p[1];
}

struct BitPadded {
  unsigned a : 3;
  unsigned : 5;
  unsigned b : 4;
};

int clear_padding_bitfield(void) {
  struct BitPadded bf;
  bf.a = 5;
  bf.b = 9;
  __builtin_clear_padding(&bf);
  unsigned char *p = (unsigned char *)&bf;
  return (int)bf.a * 1000 + (int)bf.b * 10 + p[0] + p[1] + p[2] + p[3];
}

struct WithPtr {
  char tag;
  int *ptr;
};

int clear_padding_preserves_ptr(void) {
  int v = 42;
  struct WithPtr w;
  w.tag = 7;
  w.ptr = &v;
  __builtin_clear_padding(&w);
  unsigned char *p = (unsigned char *)&w;
  return w.tag * 100 + *w.ptr + p[1] + p[2] + p[3];
}

int clear_padding_keeps_data_uninit_ub(void) {
  struct Padded s;
  s.a = 1;
  __builtin_clear_padding(&s);
  return s.b;
}

int clear_padding_readonly_ub(void) {
  static const struct Padded s = {1, 2, 3};
  __builtin_clear_padding((struct Padded *)&s);
  return 0;
}

int clear_padding_null_ub(void) {
  __builtin_clear_padding((struct Padded *)0);
  return 0;
}

// CHECK: @fshl_u32: return i32 878082202
// CHECK-NEXT: @fshr_u32: return i32 2023406814
// CHECK-NEXT: @funnel_shift_edge: return i32 111
// CHECK-NEXT: @funnel_shift_bitint: return i32 12327954
// CHECK-NEXT: @funnel_shift_negative_amount: return i32 1
// CHECK-NEXT: @smax_smin: return i32 295
// CHECK-NEXT: @umax_umin: return i32 11
// CHECK-NEXT: @clear_padding_struct: return i32 11253
// CHECK-NEXT: @padding_uninit_before_clear_ub: ub uninitialized-read in read<u8> at line 73
// CHECK-NEXT: @clear_padding_bitfield: return i32 5104
// CHECK-NEXT: @clear_padding_preserves_ptr: return i32 742
// CHECK-NEXT: @clear_padding_keeps_data_uninit_ub: ub uninitialized-read in read<i32> at line 110
// CHECK-NEXT: @clear_padding_readonly_ub: ub readonly-write in clear_padding<ptr<@type0>> at line 115
// CHECK-NEXT: @clear_padding_null_ub: ub null-deref in clear_padding<ptr<@type0>> at line 120
