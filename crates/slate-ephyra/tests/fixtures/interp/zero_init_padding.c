// INTERP-ONLY
// INTERP-ARGS: --flavor=gcc -fzero-init-padding-bits=all
struct Padded {
  char a;
  int b;
  char c;
};

int copy_zeroes_padding(void) {
  struct Padded src;
  src.a = 5;
  src.b = 12;
  src.c = 3;
  struct Padded dst = src;
  unsigned char *p = (unsigned char *)&dst;
  return dst.a * 1000 + dst.b * 10 + dst.c + p[1] + p[2] + p[3] + p[9] + p[10] + p[11];
}

// CHECK: @copy_zeroes_padding: return i32 5123
