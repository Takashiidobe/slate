// PASSES-ARGS: --passes storage-order --flavor=gcc -target x86_64-unknown-linux-gnu

struct __attribute__((scalar_storage_order("big-endian"))) wire {
  short port;
  int words[2];
  double _Complex pair;
  unsigned version : 4;
  unsigned length : 12;
};

int members(short port, int word) {
  struct wire w = {.port = port, .words = {word, 7}};
  w.words[1] += w.port;
  return w.words[0] ^ w.words[1];
}
int bytes(short port) {
  struct wire w = {.port = port, .pair = 1.0};
  w.length = 0x123;
  const unsigned char *p = (const unsigned char *)&w;
  return p[0] * 256 + p[1] + p[__builtin_offsetof(struct wire, pair)] + w.length;
}

// CHECK: storage-order [before] (changed):
// CHECK-NEXT:   @members: refines ({{.*}})
// CHECK-NEXT:   @bytes: refines ({{.*}})
