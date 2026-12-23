// INTERP-ONLY
// INTERP-ARGS: --flavor=gcc -target x86_64-unknown-linux-gnu
#define BE __attribute__((scalar_storage_order("big-endian")))
typedef unsigned char u8;
enum color { RED = 1, BLUE = 0x1234 };
struct inner {
  int native;
};
struct BE wire {
  u8 tag;
  unsigned short port;
  int words[2][2];
  float ratio;
  double _Complex pair;
  enum color color;
  struct inner inner;
  int *pointer;
  unsigned long long big;
};
struct BE bits {
  unsigned version : 4;
  unsigned length : 12;
  int delta : 9;
  unsigned rest : 7;
};

static struct wire table = {7, 0x0102, {{1, 2}, {3, 0x11223344}}, 1.0f, 2.0, BLUE, {5}, 0, 0x0102030405060708};

static int byte(const void *p, int i) { return ((const u8 *)p)[i]; }
#define AT(s, m, i) byte(&s, __builtin_offsetof(struct wire, m) + (i))

int static_bytes(void) { return AT(table, port, 0) * 1000 + AT(table, words, 12) * 10 + AT(table, inner, 0); }
int static_values(void) {
  return table.port + table.words[1][1] + (int)table.ratio + (int)__real__ table.pair + table.color + table.inner.native;
}
int stores(void) {
  struct wire w;
  w.port = 0x0203;
  w.big = 0x0102030405060708;
  w.color = BLUE;
  w.inner.native = 9;
  return AT(w, port, 0) * 10000 + AT(w, big, 7) * 1000 + AT(w, color, 3) + AT(w, inner, 0) * 100;
}
int elements(void) {
  struct wire w = {0};
  for (int i = 0; i < 2; i++)
    for (int j = 0; j < 2; j++)
      w.words[i][j] = 10 * i + j;
  w.words[1][0] += 256;
  return w.words[1][0] * 100 + AT(w, words, 10) * 10 + AT(w, words, 7);
}
int complex_parts(void) {
  struct wire w;
  w.pair = 1.0;
  __imag__ w.pair = 2.0;
  w.pair *= 3;
  return (int)__real__ w.pair * 10 + (int)__imag__ w.pair + AT(w, pair, 0) * 100;
}
int floats(void) {
  struct wire w;
  w.ratio = 1.5f;
  w.ratio++;
  return (int)(w.ratio * 10) * 100 + AT(w, ratio, 0);
}
int updates(void) {
  struct wire w = {.port = 0xffff, .big = 41};
  int old = w.port++;
  ++w.big;
  return old + w.port + (int)w.big + AT(w, big, 7);
}
int pointers_keep_their_order(void) {
  int x = 6;
  struct wire w = {.pointer = &x};
  return *w.pointer;
}
int bit_fields(void) {
  struct bits b = {4, 0x123, -3, 5};
  b.length += 1;
  return byte(&b, 0) * 1000000 + byte(&b, 1) * 1000 + byte(&b, 2) + b.delta + b.rest;
}
int copies(void) {
  struct wire w = table, *p = &w;
  p->port++;
  return p->port * 10 + (p->words[1][1] == 0x11223344);
}
int volatile_bit_fields(void) {
  volatile struct bits b = {1, 2, 3, 4};
  return b.version * 1000 + b.length * 100 + b.delta * 10 + b.rest;
}

// CHECK: @static_bytes: return i32 1175
// CHECK-NEXT: @static_values: return i32 287458946
// CHECK-NEXT: @stores: return i32 28952
// CHECK-NEXT: @elements: return i32 26611
// CHECK-NEXT: @complex_parts: return i32 6436
// CHECK-NEXT: @floats: return i32 2564
// CHECK-NEXT: @updates: return i32 65619
// CHECK-NEXT: @pointers_keep_their_order: return i32 6
// CHECK-NEXT: @bit_fields: return i32 65036256
// CHECK-NEXT: @copies: return i32 2591
// CHECK-NEXT: @volatile_bit_fields: return i32 1234
