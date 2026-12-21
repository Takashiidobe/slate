/* PR target/92904 */

#include <stdarg.h>

struct S {
  long long a, b;
};
struct __attribute__((aligned(16))) T {
  long long a, b;
};
struct U {
  double a, b, c, d;
};
struct __attribute__((aligned(32))) V {
  double a, b, c, d;
};
struct W {
  double    a;
  long long b;
};
struct __attribute__((aligned(16))) X {
  double    a;
  long long b;
};
#if __SIZEOF_INT128__ == 2 * __SIZEOF_LONG_LONG__
__int128 b;
#endif
struct S c;
struct T d;
struct U e;
struct V f;
struct W g;
struct X h;

#if __SIZEOF_INT128__ == 2 * __SIZEOF_LONG_LONG__
__attribute__((noipa)) __int128 f1(int x, ...) {
  __int128 r;
  va_list  ap;
  va_start(ap, x);
  while (x--)
    va_arg(ap, int);
  r = va_arg(ap, __int128);
  va_end(ap);
  return r;
}
#endif

__attribute__((noipa)) struct S f2(int x, ...) {
  struct S r;
  va_list  ap;
  va_start(ap, x);
  while (x--)
    va_arg(ap, int);
  r = va_arg(ap, struct S);
  va_end(ap);
  return r;
}

__attribute__((noipa)) struct T f3(int x, ...) {
  struct T r;
  va_list  ap;
  va_start(ap, x);
  while (x--)
    va_arg(ap, int);
  r = va_arg(ap, struct T);
  va_end(ap);
  return r;
}

#if __SIZEOF_INT128__ == 2 * __SIZEOF_LONG_LONG__
__attribute__((noipa)) void f4(int x, ...) {
  va_list ap;
  va_start(ap, x);
  while (x--)
    va_arg(ap, int);
  b = va_arg(ap, __int128);
  va_end(ap);
}
#endif

__attribute__((noipa)) void f5(int x, ...) {
  va_list ap;
  va_start(ap, x);
  while (x--)
    va_arg(ap, int);
  c = va_arg(ap, struct S);
  va_end(ap);
}

__attribute__((noipa)) void f6(int x, ...) {
  va_list ap;
  va_start(ap, x);
  while (x--)
    va_arg(ap, int);
  d = va_arg(ap, struct T);
  va_end(ap);
}

__attribute__((noipa)) struct U f7(int x, ...) {
  struct U r;
  va_list  ap;
  va_start(ap, x);
  while (x--)
    va_arg(ap, double);
  r = va_arg(ap, struct U);
  va_end(ap);
  return r;
}

__attribute__((noipa)) struct V f8(int x, ...) {
  struct V r;
  va_list  ap;
  va_start(ap, x);
  while (x--)
    va_arg(ap, double);
  r = va_arg(ap, struct V);
  va_end(ap);
  return r;
}

__attribute__((noipa)) void f9(int x, ...) {
  va_list ap;
  va_start(ap, x);
  while (x--)
    va_arg(ap, double);
  e = va_arg(ap, struct U);
  va_end(ap);
}

__attribute__((noipa)) void f10(int x, ...) {
  va_list ap;
  va_start(ap, x);
  while (x--)
    va_arg(ap, double);
  f = va_arg(ap, struct V);
  va_end(ap);
}

__attribute__((noipa)) struct W f11(int x, ...) {
  struct W r;
  va_list  ap;
  va_start(ap, x);
  while (x--) {
    va_arg(ap, int);
    va_arg(ap, double);
  }
  r = va_arg(ap, struct W);
  va_end(ap);
  return r;
}

__attribute__((noipa)) struct X f12(int x, ...) {
  struct X r;
  va_list  ap;
  va_start(ap, x);
  while (x--) {
    va_arg(ap, int);
    va_arg(ap, double);
  }
  r = va_arg(ap, struct X);
  va_end(ap);
  return r;
}

__attribute__((noipa)) void f13(int x, ...) {
  va_list ap;
  va_start(ap, x);
  while (x--) {
    va_arg(ap, int);
    va_arg(ap, double);
  }
  g = va_arg(ap, struct W);
  va_end(ap);
}

__attribute__((noipa)) void f14(int x, ...) {
  va_list ap;
  va_start(ap, x);
  while (x--) {
    va_arg(ap, int);
    va_arg(ap, double);
  }
  h = va_arg(ap, struct X);
  va_end(ap);
}

int main() {
  union Y {
#if __SIZEOF_INT128__ == 2 * __SIZEOF_LONG_LONG__
    __int128 b;
#endif
    struct S c;
    struct T d;
    struct U e;
    struct V f;
    struct W g;
    struct X h;
  } u, v;
  u.c.a = 0x5555555555555555ULL;
  u.c.b = 0xaaaaaaaaaaaaaaaaULL;
#define C(x)                                                                   \
  do {                                                                         \
    if (u.c.a != x.c.a || u.c.b != x.c.b)                                      \
      __builtin_abort();                                                       \
    u.c.a++;                                                                   \
    u.c.b--;                                                                   \
  } while (0)
#if __SIZEOF_INT128__ == 2 * __SIZEOF_LONG_LONG__
  v.b = f1(0, u.b);
  C(v);
  v.b = f1(1, 0, u.b);
  C(v);
  v.b = f1(2, 0, 0, u.b);
  C(v);
  v.b = f1(3, 0, 0, 0, u.b);
  C(v);
  v.b = f1(4, 0, 0, 0, 0, u.b);
  C(v);
  v.b = f1(5, 0, 0, 0, 0, 0, u.b);
  C(v);
  v.b = f1(6, 0, 0, 0, 0, 0, 0, u.b);
  C(v);
  v.b = f1(7, 0, 0, 0, 0, 0, 0, 0, u.b);
  C(v);
  v.b = f1(8, 0, 0, 0, 0, 0, 0, 0, 0, u.b);
  C(v);
  v.b = f1(9, 0, 0, 0, 0, 0, 0, 0, 0, 0, u.b);
  C(v);
#endif
  v.c = f2(0, u.c);
  C(v);
  v.c = f2(1, 0, u.c);
  C(v);
  v.c = f2(2, 0, 0, u.c);
  C(v);
  v.c = f2(3, 0, 0, 0, u.c);
  C(v);
  v.c = f2(4, 0, 0, 0, 0, u.c);
  C(v);
  v.c = f2(5, 0, 0, 0, 0, 0, u.c);
  C(v);
  v.c = f2(6, 0, 0, 0, 0, 0, 0, u.c);
  C(v);
  v.c = f2(7, 0, 0, 0, 0, 0, 0, 0, u.c);
  C(v);
  v.c = f2(8, 0, 0, 0, 0, 0, 0, 0, 0, u.c);
  C(v);
  v.c = f2(9, 0, 0, 0, 0, 0, 0, 0, 0, 0, u.c);
  C(v);
  v.d = f3(0, u.d);
  C(v);
  v.d = f3(1, 0, u.d);
  C(v);
  v.d = f3(2, 0, 0, u.d);
  C(v);
  v.d = f3(3, 0, 0, 0, u.d);
  C(v);
  v.d = f3(4, 0, 0, 0, 0, u.d);
  C(v);
  v.d = f3(5, 0, 0, 0, 0, 0, u.d);
  C(v);
  v.d = f3(6, 0, 0, 0, 0, 0, 0, u.d);
  C(v);
  v.d = f3(7, 0, 0, 0, 0, 0, 0, 0, u.d);
  C(v);
  v.d = f3(8, 0, 0, 0, 0, 0, 0, 0, 0, u.d);
  C(v);
  v.d = f3(9, 0, 0, 0, 0, 0, 0, 0, 0, 0, u.d);
  C(v);
#if __SIZEOF_INT128__ == 2 * __SIZEOF_LONG_LONG__
  f4(0, u.b);
  v.b = b;
  C(v);
  f4(1, 0, u.b);
  v.b = b;
  C(v);
  f4(2, 0, 0, u.b);
  v.b = b;
  C(v);
  f4(3, 0, 0, 0, u.b);
  v.b = b;
  C(v);
  f4(4, 0, 0, 0, 0, u.b);
  v.b = b;
  C(v);
  f4(5, 0, 0, 0, 0, 0, u.b);
  v.b = b;
  C(v);
  f4(6, 0, 0, 0, 0, 0, 0, u.b);
  v.b = b;
  C(v);
  f4(7, 0, 0, 0, 0, 0, 0, 0, u.b);
  v.b = b;
  C(v);
  f4(8, 0, 0, 0, 0, 0, 0, 0, 0, u.b);
  v.b = b;
  C(v);
  f4(9, 0, 0, 0, 0, 0, 0, 0, 0, 0, u.b);
  v.b = b;
  C(v);
#endif
  f5(0, u.c);
  v.c = c;
  C(v);
  f5(1, 0, u.c);
  v.c = c;
  C(v);
  f5(2, 0, 0, u.c);
  v.c = c;
  C(v);
  f5(3, 0, 0, 0, u.c);
  v.c = c;
  C(v);
  f5(4, 0, 0, 0, 0, u.c);
  v.c = c;
  C(v);
  f5(5, 0, 0, 0, 0, 0, u.c);
  v.c = c;
  C(v);
  f5(6, 0, 0, 0, 0, 0, 0, u.c);
  v.c = c;
  C(v);
  f5(7, 0, 0, 0, 0, 0, 0, 0, u.c);
  v.c = c;
  C(v);
  f5(8, 0, 0, 0, 0, 0, 0, 0, 0, u.c);
  v.c = c;
  C(v);
  f5(9, 0, 0, 0, 0, 0, 0, 0, 0, 0, u.c);
  v.c = c;
  C(v);
  f6(0, u.d);
  v.d = d;
  C(v);
  f6(1, 0, u.d);
  v.d = d;
  C(v);
  f6(2, 0, 0, u.d);
  v.d = d;
  C(v);
  f6(3, 0, 0, 0, u.d);
  v.d = d;
  C(v);
  f6(4, 0, 0, 0, 0, u.d);
  v.d = d;
  C(v);
  f6(5, 0, 0, 0, 0, 0, u.d);
  v.d = d;
  C(v);
  f6(6, 0, 0, 0, 0, 0, 0, u.d);
  v.d = d;
  C(v);
  f6(7, 0, 0, 0, 0, 0, 0, 0, u.d);
  v.d = d;
  C(v);
  f6(8, 0, 0, 0, 0, 0, 0, 0, 0, u.d);
  v.d = d;
  C(v);
  f6(9, 0, 0, 0, 0, 0, 0, 0, 0, 0, u.d);
  v.d = d;
  C(v);
  u.e.a = 1.25;
  u.e.b = 2.75;
  u.e.c = -3.5;
  u.e.d = -2.0;
#undef C
#define C(x)                                                                   \
  do {                                                                         \
    if (u.e.a != x.e.a || u.e.b != x.e.b || u.e.c != x.e.c || u.e.d != x.e.d)  \
      __builtin_abort();                                                       \
    u.e.a++;                                                                   \
    u.e.b--;                                                                   \
    u.e.c++;                                                                   \
    u.e.d--;                                                                   \
  } while (0)
  v.e = f7(0, u.e);
  C(v);
  v.e = f7(1, 0.0, u.e);
  C(v);
  v.e = f7(2, 0.0, 0.0, u.e);
  C(v);
  v.e = f7(3, 0.0, 0.0, 0.0, u.e);
  C(v);
  v.e = f7(4, 0.0, 0.0, 0.0, 0.0, u.e);
  C(v);
  v.e = f7(5, 0.0, 0.0, 0.0, 0.0, 0.0, u.e);
  C(v);
  v.e = f7(6, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.e);
  C(v);
  v.e = f7(7, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.e);
  C(v);
  v.e = f7(8, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.e);
  C(v);
  v.e = f7(9, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.e);
  C(v);
  v.f = f8(0, u.f);
  C(v);
  v.f = f8(1, 0.0, u.f);
  C(v);
  v.f = f8(2, 0.0, 0.0, u.f);
  C(v);
  v.f = f8(3, 0.0, 0.0, 0.0, u.f);
  C(v);
  v.f = f8(4, 0.0, 0.0, 0.0, 0.0, u.f);
  C(v);
  v.f = f8(5, 0.0, 0.0, 0.0, 0.0, 0.0, u.f);
  C(v);
  v.f = f8(6, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.f);
  C(v);
  v.f = f8(7, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.f);
  C(v);
  v.f = f8(8, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.f);
  C(v);
  v.f = f8(9, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.f);
  C(v);
  f9(0, u.e);
  v.e = e;
  C(v);
  f9(1, 0.0, u.e);
  v.e = e;
  C(v);
  f9(2, 0.0, 0.0, u.e);
  v.e = e;
  C(v);
  f9(3, 0.0, 0.0, 0.0, u.e);
  v.e = e;
  C(v);
  f9(4, 0.0, 0.0, 0.0, 0.0, u.e);
  v.e = e;
  C(v);
  f9(5, 0.0, 0.0, 0.0, 0.0, 0.0, u.e);
  v.e = e;
  C(v);
  f9(6, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.e);
  v.e = e;
  C(v);
  f9(7, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.e);
  v.e = e;
  C(v);
  f9(8, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.e);
  v.e = e;
  C(v);
  f9(9, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.e);
  v.e = e;
  C(v);
  f10(0, u.f);
  v.f = f;
  C(v);
  f10(1, 0.0, u.f);
  v.f = f;
  C(v);
  f10(2, 0.0, 0.0, u.f);
  v.f = f;
  C(v);
  f10(3, 0.0, 0.0, 0.0, u.f);
  v.f = f;
  C(v);
  f10(4, 0.0, 0.0, 0.0, 0.0, u.f);
  v.f = f;
  C(v);
  f10(5, 0.0, 0.0, 0.0, 0.0, 0.0, u.f);
  v.f = f;
  C(v);
  f10(6, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.f);
  v.f = f;
  C(v);
  f10(7, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.f);
  v.f = f;
  C(v);
  f10(8, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.f);
  v.f = f;
  C(v);
  f10(9, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, u.f);
  v.f = f;
  C(v);
  u.g.a = 9.5;
  u.g.b = 0x5555555555555555ULL;
#undef C
#define C(x)                                                                   \
  do {                                                                         \
    if (u.e.a != x.e.a || u.e.b != x.e.b)                                      \
      __builtin_abort();                                                       \
    u.e.a++;                                                                   \
    u.e.b--;                                                                   \
  } while (0)
  v.g = f11(0, u.g);
  C(v);
  v.g = f11(1, 0, 0.0, u.g);
  C(v);
  v.g = f11(2, 0, 0.0, 0, 0.0, u.g);
  C(v);
  v.g = f11(3, 0, 0.0, 0, 0.0, 0, 0.0, u.g);
  C(v);
  v.g = f11(4, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.g);
  C(v);
  v.g = f11(5, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.g);
  C(v);
  v.g = f11(6, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.g);
  C(v);
  v.g = f11(7, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.g);
  C(v);
  v.g = f11(8, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0,
            u.g);
  C(v);
  v.g = f11(9, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0,
            0, 0.0, u.g);
  C(v);
  v.h = f12(0, u.h);
  C(v);
  v.h = f12(1, 0, 0.0, u.h);
  C(v);
  v.h = f12(2, 0, 0.0, 0, 0.0, u.h);
  C(v);
  v.h = f12(3, 0, 0.0, 0, 0.0, 0, 0.0, u.h);
  C(v);
  v.h = f12(4, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.h);
  C(v);
  v.h = f12(5, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.h);
  C(v);
  v.h = f12(6, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.h);
  C(v);
  v.h = f12(7, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.h);
  C(v);
  v.h = f12(8, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0,
            u.h);
  C(v);
  v.h = f12(9, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0,
            0, 0.0, u.h);
  C(v);
  f13(0, u.g);
  v.g = g;
  C(v);
  f13(1, 0, 0.0, u.g);
  v.g = g;
  C(v);
  f13(2, 0, 0.0, 0, 0.0, u.g);
  v.g = g;
  C(v);
  f13(3, 0, 0.0, 0, 0.0, 0, 0.0, u.g);
  v.g = g;
  C(v);
  f13(4, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.g);
  v.g = g;
  C(v);
  f13(5, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.g);
  v.g = g;
  C(v);
  f13(6, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.g);
  v.g = g;
  C(v);
  f13(7, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.g);
  v.g = g;
  C(v);
  f13(8, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.g);
  v.g = g;
  C(v);
  f13(9, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0,
      u.g);
  v.g = g;
  C(v);
  f14(0, u.h);
  v.h = h;
  C(v);
  f14(1, 0, 0.0, u.h);
  v.h = h;
  C(v);
  f14(2, 0, 0.0, 0, 0.0, u.h);
  v.h = h;
  C(v);
  f14(3, 0, 0.0, 0, 0.0, 0, 0.0, u.h);
  v.h = h;
  C(v);
  f14(4, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.h);
  v.h = h;
  C(v);
  f14(5, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.h);
  v.h = h;
  C(v);
  f14(6, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.h);
  v.h = h;
  C(v);
  f14(7, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.h);
  v.h = h;
  C(v);
  f14(8, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, u.h);
  v.h = h;
  C(v);
  f14(9, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0, 0, 0.0,
      u.h);
  v.h = h;
  C(v);
  return 0;
}


// SLATE-FILECHECK-DEFINES DEFAULT

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: module {
// DEFAULT-NEXT:     target "x86_64-unknown-linux-gnu" {
// DEFAULT-NEXT:         endian = little;
// DEFAULT-NEXT:         pointer [size=8, align=8];
// DEFAULT-NEXT:         stack_alignment = 16;
// DEFAULT-NEXT:         long_double = f80;
// DEFAULT-NEXT:         storage bool [size=1, align=1];
// DEFAULT-NEXT:         storage i8, u8 [size=1, align=1];
// DEFAULT-NEXT:         storage i16, u16 [size=2, align=2];
// DEFAULT-NEXT:         storage i32, u32 [size=4, align=4];
// DEFAULT-NEXT:         storage i64, u64 [size=8, align=8];
// DEFAULT-NEXT:         storage i128, u128 [size=16, align=16];
// DEFAULT-NEXT:         storage bf16 [size=2, align=2];
// DEFAULT-NEXT:         storage f16 [size=2, align=2];
// DEFAULT-NEXT:         storage f32 [size=4, align=4];
// DEFAULT-NEXT:         storage f64 [size=8, align=8];
// DEFAULT-NEXT:         storage f80 [size=16, align=16];
// DEFAULT-NEXT:         storage f128 [size=16, align=16];
// DEFAULT-NEXT:         storage d32 [size=4, align=4];
// DEFAULT-NEXT:         storage d64 [size=8, align=8];
// DEFAULT-NEXT:         storage d128 [size=16, align=16];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     atomic_layout = unchanged;
// DEFAULT-NEXT:     alloca [padding=8, align=16];
// DEFAULT-NEXT:     type @type[[TYPE___gnuc_va_list:[0-9]+]] __gnuc_va_list = va_list;
// DEFAULT-NEXT:     type @type[[TYPE_va_list:[0-9]+]] va_list = va_list [c="__gnuc_va_list"];
// DEFAULT-NEXT:     type @type[[TYPE_S:[0-9]+]] S = struct {
// DEFAULT-NEXT:         field0 a: i64;
// DEFAULT-NEXT:         field1 b: i64;
// DEFAULT-NEXT:     } [size=16, align=8, offsets=[0, 8]];
// DEFAULT-NEXT:     type @type[[TYPE_T:[0-9]+]] T = struct {
// DEFAULT-NEXT:         field0 a: i64;
// DEFAULT-NEXT:         field1 b: i64;
// DEFAULT-NEXT:     } [size=16, align=16, offsets=[0, 8]];
// DEFAULT-NEXT:     type @type[[TYPE_U:[0-9]+]] U = struct {
// DEFAULT-NEXT:         field0 a: f64;
// DEFAULT-NEXT:         field1 b: f64;
// DEFAULT-NEXT:         field2 c: f64;
// DEFAULT-NEXT:         field3 d: f64;
// DEFAULT-NEXT:     } [size=32, align=8, offsets=[0, 8, 16, 24]];
// DEFAULT-NEXT:     type @type[[TYPE_V:[0-9]+]] V = struct {
// DEFAULT-NEXT:         field0 a: f64;
// DEFAULT-NEXT:         field1 b: f64;
// DEFAULT-NEXT:         field2 c: f64;
// DEFAULT-NEXT:         field3 d: f64;
// DEFAULT-NEXT:     } [size=32, align=32, offsets=[0, 8, 16, 24]];
// DEFAULT-NEXT:     type @type[[TYPE_W:[0-9]+]] W = struct {
// DEFAULT-NEXT:         field0 a: f64;
// DEFAULT-NEXT:         field1 b: i64;
// DEFAULT-NEXT:     } [size=16, align=8, offsets=[0, 8]];
// DEFAULT-NEXT:     type @type[[TYPE_X:[0-9]+]] X = struct {
// DEFAULT-NEXT:         field0 a: f64;
// DEFAULT-NEXT:         field1 b: i64;
// DEFAULT-NEXT:     } [size=16, align=16, offsets=[0, 8]];
// DEFAULT-NEXT:     type @type[[TYPE_Y:[0-9]+]] Y = union {
// DEFAULT-NEXT:         field0 b: i128;
// DEFAULT-NEXT:         field1 c: @type[[TYPE_S]];
// DEFAULT-NEXT:         field2 d: @type[[TYPE_T]];
// DEFAULT-NEXT:         field3 e: @type[[TYPE_U]];
// DEFAULT-NEXT:         field4 f: @type[[TYPE_V]];
// DEFAULT-NEXT:         field5 g: @type[[TYPE_W]];
// DEFAULT-NEXT:         field6 h: @type[[TYPE_X]];
// DEFAULT-NEXT:     } [size=32, align=32, offsets=[0, 0, 0, 0, 0, 0, 0]];
// DEFAULT-NEXT:     global %[[VALUE_b:[0-9]+]] b: i128 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_c:[0-9]+]] c: @type[[TYPE_S]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_d:[0-9]+]] d: @type[[TYPE_T]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_e:[0-9]+]] e: @type[[TYPE_U]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_f:[0-9]+]] f: @type[[TYPE_V]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_g:[0-9]+]] g: @type[[TYPE_W]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_h:[0-9]+]] h: @type[[TYPE_X]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_f1:[0-9]+]] @f1(%[[VALUE_x:[0-9]+]] x: i32, ...) -> i128 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r:[0-9]+]] r: i128 [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_ap:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap]]);
// DEFAULT-NEXT:         while %[[VALUE0:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE1:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x]]);
// DEFAULT-NEXT:             let %[[VALUE2:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE1]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x]], read<i32>(%[[VALUE2]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE1]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             va_arg<i32>(%[[VALUE_ap]]);
// DEFAULT-NEXT:         write<i128>(%[[VALUE_r]], va_arg<i128>(%[[VALUE_ap]]));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap]]);
// DEFAULT-NEXT:         return read<i128>(%[[VALUE_r]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f2:[0-9]+]] @f2(%[[VALUE_x_2:[0-9]+]] x: i32, ...) -> @type[[TYPE_S]] [linkage=external] [abi=sysv64(scalar) -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_2:[0-9]+]] r: @type[[TYPE_S]] [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_ap_2:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_2]]);
// DEFAULT-NEXT:         while %[[VALUE3:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE4:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_2]]);
// DEFAULT-NEXT:             let %[[VALUE5:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE4]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x_2]], read<i32>(%[[VALUE5]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE4]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             va_arg<i32>(%[[VALUE_ap_2]]);
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(%[[VALUE_r_2]], copy<@type[[TYPE_S]], reason=assign>(va_arg<@type[[TYPE_S]], regs=[int, int]>(%[[VALUE_ap_2]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_2]]);
// DEFAULT-NEXT:         return copy<@type[[TYPE_S]], reason=return>(read<@type[[TYPE_S]]>(%[[VALUE_r_2]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f3:[0-9]+]] @f3(%[[VALUE_x_3:[0-9]+]] x: i32, ...) -> @type[[TYPE_T]] [linkage=external] [abi=sysv64(scalar) -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_3:[0-9]+]] r: @type[[TYPE_T]] [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_ap_3:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_3]]);
// DEFAULT-NEXT:         while %[[VALUE6:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE7:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_3]]);
// DEFAULT-NEXT:             let %[[VALUE8:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE7]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x_3]], read<i32>(%[[VALUE8]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE7]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             va_arg<i32>(%[[VALUE_ap_3]]);
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(%[[VALUE_r_3]], copy<@type[[TYPE_T]], reason=assign>(va_arg<@type[[TYPE_T]], regs=[int, int]>(%[[VALUE_ap_3]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_3]]);
// DEFAULT-NEXT:         return copy<@type[[TYPE_T]], reason=return>(read<@type[[TYPE_T]]>(%[[VALUE_r_3]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f4:[0-9]+]] @f4(%[[VALUE_x_4:[0-9]+]] x: i32, ...) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_ap_4:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_4]]);
// DEFAULT-NEXT:         while %[[VALUE9:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE10:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_4]]);
// DEFAULT-NEXT:             let %[[VALUE11:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE10]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x_4]], read<i32>(%[[VALUE11]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE10]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             va_arg<i32>(%[[VALUE_ap_4]]);
// DEFAULT-NEXT:         write<i128>(%[[VALUE_b]], va_arg<i128>(%[[VALUE_ap_4]]));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_4]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f5:[0-9]+]] @f5(%[[VALUE_x_5:[0-9]+]] x: i32, ...) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_ap_5:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_5]]);
// DEFAULT-NEXT:         while %[[VALUE12:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE13:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_5]]);
// DEFAULT-NEXT:             let %[[VALUE14:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE13]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x_5]], read<i32>(%[[VALUE14]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE13]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             va_arg<i32>(%[[VALUE_ap_5]]);
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(%[[VALUE_c]], copy<@type[[TYPE_S]], reason=assign>(va_arg<@type[[TYPE_S]], regs=[int, int]>(%[[VALUE_ap_5]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_5]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f6:[0-9]+]] @f6(%[[VALUE_x_6:[0-9]+]] x: i32, ...) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_ap_6:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_6]]);
// DEFAULT-NEXT:         while %[[VALUE15:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE16:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_6]]);
// DEFAULT-NEXT:             let %[[VALUE17:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE16]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x_6]], read<i32>(%[[VALUE17]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE16]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             va_arg<i32>(%[[VALUE_ap_6]]);
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(%[[VALUE_d]], copy<@type[[TYPE_T]], reason=assign>(va_arg<@type[[TYPE_T]], regs=[int, int]>(%[[VALUE_ap_6]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_6]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f7:[0-9]+]] @f7(%[[VALUE_x_7:[0-9]+]] x: i32, ...) -> @type[[TYPE_U]] [linkage=external] [abi=sysv64(scalar) -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_4:[0-9]+]] r: @type[[TYPE_U]] [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_ap_7:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_7]]);
// DEFAULT-NEXT:         while %[[VALUE18:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE19:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_7]]);
// DEFAULT-NEXT:             let %[[VALUE20:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE19]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x_7]], read<i32>(%[[VALUE20]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE19]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             va_arg<f64>(%[[VALUE_ap_7]]);
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(%[[VALUE_r_4]], copy<@type[[TYPE_U]], reason=assign>(va_arg<@type[[TYPE_U]], memory>(%[[VALUE_ap_7]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_7]]);
// DEFAULT-NEXT:         return copy<@type[[TYPE_U]], reason=return>(read<@type[[TYPE_U]]>(%[[VALUE_r_4]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f8:[0-9]+]] @f8(%[[VALUE_x_8:[0-9]+]] x: i32, ...) -> @type[[TYPE_V]] [linkage=external] [abi=sysv64(scalar) -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_5:[0-9]+]] r: @type[[TYPE_V]] [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_ap_8:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_8]]);
// DEFAULT-NEXT:         while %[[VALUE21:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE22:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_8]]);
// DEFAULT-NEXT:             let %[[VALUE23:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE22]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x_8]], read<i32>(%[[VALUE23]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE22]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             va_arg<f64>(%[[VALUE_ap_8]]);
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(%[[VALUE_r_5]], copy<@type[[TYPE_V]], reason=assign>(va_arg<@type[[TYPE_V]], memory>(%[[VALUE_ap_8]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_8]]);
// DEFAULT-NEXT:         return copy<@type[[TYPE_V]], reason=return>(read<@type[[TYPE_V]]>(%[[VALUE_r_5]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f9:[0-9]+]] @f9(%[[VALUE_x_9:[0-9]+]] x: i32, ...) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_ap_9:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_9]]);
// DEFAULT-NEXT:         while %[[VALUE24:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE25:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_9]]);
// DEFAULT-NEXT:             let %[[VALUE26:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE25]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x_9]], read<i32>(%[[VALUE26]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE25]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             va_arg<f64>(%[[VALUE_ap_9]]);
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(%[[VALUE_e]], copy<@type[[TYPE_U]], reason=assign>(va_arg<@type[[TYPE_U]], memory>(%[[VALUE_ap_9]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_9]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f10:[0-9]+]] @f10(%[[VALUE_x_10:[0-9]+]] x: i32, ...) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_ap_10:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_10]]);
// DEFAULT-NEXT:         while %[[VALUE27:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE28:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_10]]);
// DEFAULT-NEXT:             let %[[VALUE29:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE28]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x_10]], read<i32>(%[[VALUE29]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE28]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             va_arg<f64>(%[[VALUE_ap_10]]);
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(%[[VALUE_f]], copy<@type[[TYPE_V]], reason=assign>(va_arg<@type[[TYPE_V]], memory>(%[[VALUE_ap_10]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_10]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f11:[0-9]+]] @f11(%[[VALUE_x_11:[0-9]+]] x: i32, ...) -> @type[[TYPE_W]] [linkage=external] [abi=sysv64(scalar) -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_6:[0-9]+]] r: @type[[TYPE_W]] [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_ap_11:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_11]]);
// DEFAULT-NEXT:         while %[[VALUE30:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE31:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_11]]);
// DEFAULT-NEXT:             let %[[VALUE32:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE31]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x_11]], read<i32>(%[[VALUE32]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE31]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 va_arg<i32>(%[[VALUE_ap_11]]);
// DEFAULT-NEXT:                 va_arg<f64>(%[[VALUE_ap_11]]);
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(%[[VALUE_r_6]], copy<@type[[TYPE_W]], reason=assign>(va_arg<@type[[TYPE_W]], regs=[sse, int]>(%[[VALUE_ap_11]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_11]]);
// DEFAULT-NEXT:         return copy<@type[[TYPE_W]], reason=return>(read<@type[[TYPE_W]]>(%[[VALUE_r_6]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f12:[0-9]+]] @f12(%[[VALUE_x_12:[0-9]+]] x: i32, ...) -> @type[[TYPE_X]] [linkage=external] [abi=sysv64(scalar) -> native_c] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_r_7:[0-9]+]] r: @type[[TYPE_X]] [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_ap_12:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_12]]);
// DEFAULT-NEXT:         while %[[VALUE33:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE34:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_12]]);
// DEFAULT-NEXT:             let %[[VALUE35:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE34]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x_12]], read<i32>(%[[VALUE35]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE34]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 va_arg<i32>(%[[VALUE_ap_12]]);
// DEFAULT-NEXT:                 va_arg<f64>(%[[VALUE_ap_12]]);
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(%[[VALUE_r_7]], copy<@type[[TYPE_X]], reason=assign>(va_arg<@type[[TYPE_X]], regs=[sse, int]>(%[[VALUE_ap_12]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_12]]);
// DEFAULT-NEXT:         return copy<@type[[TYPE_X]], reason=return>(read<@type[[TYPE_X]]>(%[[VALUE_r_7]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f13:[0-9]+]] @f13(%[[VALUE_x_13:[0-9]+]] x: i32, ...) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_ap_13:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_13]]);
// DEFAULT-NEXT:         while %[[VALUE36:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE37:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_13]]);
// DEFAULT-NEXT:             let %[[VALUE38:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE37]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x_13]], read<i32>(%[[VALUE38]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE37]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 va_arg<i32>(%[[VALUE_ap_13]]);
// DEFAULT-NEXT:                 va_arg<f64>(%[[VALUE_ap_13]]);
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(%[[VALUE_g]], copy<@type[[TYPE_W]], reason=assign>(va_arg<@type[[TYPE_W]], regs=[sse, int]>(%[[VALUE_ap_13]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_13]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f14:[0-9]+]] @f14(%[[VALUE_x_14:[0-9]+]] x: i32, ...) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_ap_14:[0-9]+]] ap: va_list [storage=automatic] [c="va_list"];
// DEFAULT-NEXT:         va_start(%[[VALUE_ap_14]]);
// DEFAULT-NEXT:         while %[[VALUE39:[0-9]+]] {
// DEFAULT-NEXT:             let %[[VALUE40:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_x_14]]);
// DEFAULT-NEXT:             let %[[VALUE41:[0-9]+]]: i32 [synthetic] = sub<i32, overflow=ub>(read<i32>(%[[VALUE40]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_x_14]], read<i32>(%[[VALUE41]]));
// DEFAULT-NEXT:             yield ne<i32>(read<i32>(%[[VALUE40]]), const<i32>(0));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 va_arg<i32>(%[[VALUE_ap_14]]);
// DEFAULT-NEXT:                 va_arg<f64>(%[[VALUE_ap_14]]);
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(%[[VALUE_h]], copy<@type[[TYPE_X]], reason=assign>(va_arg<@type[[TYPE_X]], regs=[sse, int]>(%[[VALUE_ap_14]])));
// DEFAULT-NEXT:         va_end(%[[VALUE_ap_14]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_u:[0-9]+]] u: @type[[TYPE_Y]] [storage=automatic];
// DEFAULT-NEXT:         let %[[VALUE_v:[0-9]+]] v: @type[[TYPE_Y]] [storage=automatic];
// DEFAULT-NEXT:         write<i64>(field0(field1(%[[VALUE_u]])), reinterpret<i64, reason=assign, fits=always>(const<u64>(6148914691236517205)));
// DEFAULT-NEXT:         write<i64>(field1(field1(%[[VALUE_u]])), reinterpret<i64, reason=assign, fits=unknown>(const<u64>(12297829382473034410)));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), call<i128, signature=fn(i32, ...) -> i128>(%[[VALUE_f1]], const<i32>(0), read<i128>(field0(%[[VALUE_u]]))));
// DEFAULT-NEXT:         do %[[VALUE42:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), call<i128, signature=fn(i32, ...) -> i128>(%[[VALUE_f1]], const<i32>(1), const<i32>(0), read<i128>(field0(%[[VALUE_u]]))));
// DEFAULT-NEXT:         do %[[VALUE43:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), call<i128, signature=fn(i32, ...) -> i128>(%[[VALUE_f1]], const<i32>(2), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]]))));
// DEFAULT-NEXT:         do %[[VALUE44:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), call<i128, signature=fn(i32, ...) -> i128>(%[[VALUE_f1]], const<i32>(3), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]]))));
// DEFAULT-NEXT:         do %[[VALUE45:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), call<i128, signature=fn(i32, ...) -> i128>(%[[VALUE_f1]], const<i32>(4), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]]))));
// DEFAULT-NEXT:         do %[[VALUE46:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), call<i128, signature=fn(i32, ...) -> i128>(%[[VALUE_f1]], const<i32>(5), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]]))));
// DEFAULT-NEXT:         do %[[VALUE47:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), call<i128, signature=fn(i32, ...) -> i128>(%[[VALUE_f1]], const<i32>(6), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]]))));
// DEFAULT-NEXT:         do %[[VALUE48:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), call<i128, signature=fn(i32, ...) -> i128>(%[[VALUE_f1]], const<i32>(7), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]]))));
// DEFAULT-NEXT:         do %[[VALUE49:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), call<i128, signature=fn(i32, ...) -> i128>(%[[VALUE_f1]], const<i32>(8), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]]))));
// DEFAULT-NEXT:         do %[[VALUE50:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), call<i128, signature=fn(i32, ...) -> i128>(%[[VALUE_f1]], const<i32>(9), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]]))));
// DEFAULT-NEXT:         do %[[VALUE51:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(call<@type[[TYPE_S]], signature=fn(i32, ...) -> @type[[TYPE_S]], abi=sysv64(scalar, native_c) -> native_c>(%[[VALUE_f2]], const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE52:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(call<@type[[TYPE_S]], signature=fn(i32, ...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, native_c) -> native_c>(%[[VALUE_f2]], const<i32>(1), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE53:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(call<@type[[TYPE_S]], signature=fn(i32, ...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f2]], const<i32>(2), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE54:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(call<@type[[TYPE_S]], signature=fn(i32, ...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f2]], const<i32>(3), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE55:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(call<@type[[TYPE_S]], signature=fn(i32, ...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f2]], const<i32>(4), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE56:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(call<@type[[TYPE_S]], signature=fn(i32, ...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f2]], const<i32>(5), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE57:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(call<@type[[TYPE_S]], signature=fn(i32, ...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f2]], const<i32>(6), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE58:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(call<@type[[TYPE_S]], signature=fn(i32, ...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f2]], const<i32>(7), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE59:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(call<@type[[TYPE_S]], signature=fn(i32, ...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f2]], const<i32>(8), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE60:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(call<@type[[TYPE_S]], signature=fn(i32, ...) -> @type[[TYPE_S]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f2]], const<i32>(9), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE61:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(call<@type[[TYPE_T]], signature=fn(i32, ...) -> @type[[TYPE_T]], abi=sysv64(scalar, native_c) -> native_c>(%[[VALUE_f3]], const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE62:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(call<@type[[TYPE_T]], signature=fn(i32, ...) -> @type[[TYPE_T]], abi=sysv64(scalar, scalar, native_c) -> native_c>(%[[VALUE_f3]], const<i32>(1), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE63:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(call<@type[[TYPE_T]], signature=fn(i32, ...) -> @type[[TYPE_T]], abi=sysv64(scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f3]], const<i32>(2), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE64:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(call<@type[[TYPE_T]], signature=fn(i32, ...) -> @type[[TYPE_T]], abi=sysv64(scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f3]], const<i32>(3), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE65:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(call<@type[[TYPE_T]], signature=fn(i32, ...) -> @type[[TYPE_T]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f3]], const<i32>(4), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE66:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(call<@type[[TYPE_T]], signature=fn(i32, ...) -> @type[[TYPE_T]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f3]], const<i32>(5), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE67:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(call<@type[[TYPE_T]], signature=fn(i32, ...) -> @type[[TYPE_T]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f3]], const<i32>(6), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE68:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(call<@type[[TYPE_T]], signature=fn(i32, ...) -> @type[[TYPE_T]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f3]], const<i32>(7), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE69:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(call<@type[[TYPE_T]], signature=fn(i32, ...) -> @type[[TYPE_T]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f3]], const<i32>(8), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE70:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(call<@type[[TYPE_T]], signature=fn(i32, ...) -> @type[[TYPE_T]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f3]], const<i32>(9), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE71:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void>(%[[VALUE_f4]], const<i32>(0), read<i128>(field0(%[[VALUE_u]])));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), read<i128>(%[[VALUE_b]]));
// DEFAULT-NEXT:         do %[[VALUE72:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void>(%[[VALUE_f4]], const<i32>(1), const<i32>(0), read<i128>(field0(%[[VALUE_u]])));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), read<i128>(%[[VALUE_b]]));
// DEFAULT-NEXT:         do %[[VALUE73:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void>(%[[VALUE_f4]], const<i32>(2), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]])));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), read<i128>(%[[VALUE_b]]));
// DEFAULT-NEXT:         do %[[VALUE74:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void>(%[[VALUE_f4]], const<i32>(3), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]])));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), read<i128>(%[[VALUE_b]]));
// DEFAULT-NEXT:         do %[[VALUE75:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void>(%[[VALUE_f4]], const<i32>(4), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]])));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), read<i128>(%[[VALUE_b]]));
// DEFAULT-NEXT:         do %[[VALUE76:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void>(%[[VALUE_f4]], const<i32>(5), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]])));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), read<i128>(%[[VALUE_b]]));
// DEFAULT-NEXT:         do %[[VALUE77:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void>(%[[VALUE_f4]], const<i32>(6), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]])));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), read<i128>(%[[VALUE_b]]));
// DEFAULT-NEXT:         do %[[VALUE78:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void>(%[[VALUE_f4]], const<i32>(7), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]])));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), read<i128>(%[[VALUE_b]]));
// DEFAULT-NEXT:         do %[[VALUE79:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void>(%[[VALUE_f4]], const<i32>(8), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]])));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), read<i128>(%[[VALUE_b]]));
// DEFAULT-NEXT:         do %[[VALUE80:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void>(%[[VALUE_f4]], const<i32>(9), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), read<i128>(field0(%[[VALUE_u]])));
// DEFAULT-NEXT:         write<i128>(field0(%[[VALUE_v]]), read<i128>(%[[VALUE_b]]));
// DEFAULT-NEXT:         do %[[VALUE81:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, native_c) -> void>(%[[VALUE_f5]], const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(read<@type[[TYPE_S]]>(%[[VALUE_c]])));
// DEFAULT-NEXT:         do %[[VALUE82:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, native_c) -> void>(%[[VALUE_f5]], const<i32>(1), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(read<@type[[TYPE_S]]>(%[[VALUE_c]])));
// DEFAULT-NEXT:         do %[[VALUE83:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f5]], const<i32>(2), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(read<@type[[TYPE_S]]>(%[[VALUE_c]])));
// DEFAULT-NEXT:         do %[[VALUE84:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f5]], const<i32>(3), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(read<@type[[TYPE_S]]>(%[[VALUE_c]])));
// DEFAULT-NEXT:         do %[[VALUE85:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f5]], const<i32>(4), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(read<@type[[TYPE_S]]>(%[[VALUE_c]])));
// DEFAULT-NEXT:         do %[[VALUE86:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f5]], const<i32>(5), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(read<@type[[TYPE_S]]>(%[[VALUE_c]])));
// DEFAULT-NEXT:         do %[[VALUE87:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f5]], const<i32>(6), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(read<@type[[TYPE_S]]>(%[[VALUE_c]])));
// DEFAULT-NEXT:         do %[[VALUE88:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f5]], const<i32>(7), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(read<@type[[TYPE_S]]>(%[[VALUE_c]])));
// DEFAULT-NEXT:         do %[[VALUE89:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f5]], const<i32>(8), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(read<@type[[TYPE_S]]>(%[[VALUE_c]])));
// DEFAULT-NEXT:         do %[[VALUE90:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f5]], const<i32>(9), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_S]], reason=vararg>(read<@type[[TYPE_S]]>(field1(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_S]]>(field1(%[[VALUE_v]]), copy<@type[[TYPE_S]], reason=assign>(read<@type[[TYPE_S]]>(%[[VALUE_c]])));
// DEFAULT-NEXT:         do %[[VALUE91:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, native_c) -> void>(%[[VALUE_f6]], const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(read<@type[[TYPE_T]]>(%[[VALUE_d]])));
// DEFAULT-NEXT:         do %[[VALUE92:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, native_c) -> void>(%[[VALUE_f6]], const<i32>(1), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(read<@type[[TYPE_T]]>(%[[VALUE_d]])));
// DEFAULT-NEXT:         do %[[VALUE93:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f6]], const<i32>(2), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(read<@type[[TYPE_T]]>(%[[VALUE_d]])));
// DEFAULT-NEXT:         do %[[VALUE94:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f6]], const<i32>(3), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(read<@type[[TYPE_T]]>(%[[VALUE_d]])));
// DEFAULT-NEXT:         do %[[VALUE95:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f6]], const<i32>(4), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(read<@type[[TYPE_T]]>(%[[VALUE_d]])));
// DEFAULT-NEXT:         do %[[VALUE96:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f6]], const<i32>(5), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(read<@type[[TYPE_T]]>(%[[VALUE_d]])));
// DEFAULT-NEXT:         do %[[VALUE97:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f6]], const<i32>(6), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(read<@type[[TYPE_T]]>(%[[VALUE_d]])));
// DEFAULT-NEXT:         do %[[VALUE98:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f6]], const<i32>(7), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(read<@type[[TYPE_T]]>(%[[VALUE_d]])));
// DEFAULT-NEXT:         do %[[VALUE99:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f6]], const<i32>(8), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(read<@type[[TYPE_T]]>(%[[VALUE_d]])));
// DEFAULT-NEXT:         do %[[VALUE100:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f6]], const<i32>(9), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), const<i32>(0), copy<@type[[TYPE_T]], reason=vararg>(read<@type[[TYPE_T]]>(field2(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_T]]>(field2(%[[VALUE_v]]), copy<@type[[TYPE_T]], reason=assign>(read<@type[[TYPE_T]]>(%[[VALUE_d]])));
// DEFAULT-NEXT:         do %[[VALUE101:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<i64>(read<i64>(field0(field1(%[[VALUE_u]]))), read<i64>(field0(field1(%[[VALUE_v]])))), ne<i64>(read<i64>(field1(field1(%[[VALUE_u]]))), read<i64>(field1(field1(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<i64, result=new>(field0(field1(%[[VALUE_u]])), add<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:                 update<i64, result=new>(field1(field1(%[[VALUE_u]])), sub<i64, overflow=ub>(old<i64>, widen<i64, reason=usual_arith>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<f64>(field0(field3(%[[VALUE_u]])), const<f64>(1.25));
// DEFAULT-NEXT:         write<f64>(field1(field3(%[[VALUE_u]])), const<f64>(2.75));
// DEFAULT-NEXT:         write<f64>(field2(field3(%[[VALUE_u]])), neg<f64>(const<f64>(3.5)));
// DEFAULT-NEXT:         write<f64>(field3(field3(%[[VALUE_u]])), neg<f64>(const<f64>(2.0)));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(call<@type[[TYPE_U]], signature=fn(i32, ...) -> @type[[TYPE_U]], abi=sysv64(scalar, native_c) -> native_c>(%[[VALUE_f7]], const<i32>(0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE102:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(call<@type[[TYPE_U]], signature=fn(i32, ...) -> @type[[TYPE_U]], abi=sysv64(scalar, scalar, native_c) -> native_c>(%[[VALUE_f7]], const<i32>(1), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE103:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(call<@type[[TYPE_U]], signature=fn(i32, ...) -> @type[[TYPE_U]], abi=sysv64(scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f7]], const<i32>(2), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE104:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(call<@type[[TYPE_U]], signature=fn(i32, ...) -> @type[[TYPE_U]], abi=sysv64(scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f7]], const<i32>(3), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE105:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(call<@type[[TYPE_U]], signature=fn(i32, ...) -> @type[[TYPE_U]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f7]], const<i32>(4), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE106:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(call<@type[[TYPE_U]], signature=fn(i32, ...) -> @type[[TYPE_U]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f7]], const<i32>(5), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE107:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(call<@type[[TYPE_U]], signature=fn(i32, ...) -> @type[[TYPE_U]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f7]], const<i32>(6), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE108:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(call<@type[[TYPE_U]], signature=fn(i32, ...) -> @type[[TYPE_U]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f7]], const<i32>(7), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE109:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(call<@type[[TYPE_U]], signature=fn(i32, ...) -> @type[[TYPE_U]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f7]], const<i32>(8), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE110:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(call<@type[[TYPE_U]], signature=fn(i32, ...) -> @type[[TYPE_U]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f7]], const<i32>(9), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE111:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(call<@type[[TYPE_V]], signature=fn(i32, ...) -> @type[[TYPE_V]], abi=sysv64(scalar, native_c) -> native_c>(%[[VALUE_f8]], const<i32>(0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE112:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(call<@type[[TYPE_V]], signature=fn(i32, ...) -> @type[[TYPE_V]], abi=sysv64(scalar, scalar, native_c) -> native_c>(%[[VALUE_f8]], const<i32>(1), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE113:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(call<@type[[TYPE_V]], signature=fn(i32, ...) -> @type[[TYPE_V]], abi=sysv64(scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f8]], const<i32>(2), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE114:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(call<@type[[TYPE_V]], signature=fn(i32, ...) -> @type[[TYPE_V]], abi=sysv64(scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f8]], const<i32>(3), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE115:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(call<@type[[TYPE_V]], signature=fn(i32, ...) -> @type[[TYPE_V]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f8]], const<i32>(4), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE116:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(call<@type[[TYPE_V]], signature=fn(i32, ...) -> @type[[TYPE_V]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f8]], const<i32>(5), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE117:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(call<@type[[TYPE_V]], signature=fn(i32, ...) -> @type[[TYPE_V]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f8]], const<i32>(6), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE118:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(call<@type[[TYPE_V]], signature=fn(i32, ...) -> @type[[TYPE_V]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f8]], const<i32>(7), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE119:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(call<@type[[TYPE_V]], signature=fn(i32, ...) -> @type[[TYPE_V]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f8]], const<i32>(8), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE120:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(call<@type[[TYPE_V]], signature=fn(i32, ...) -> @type[[TYPE_V]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f8]], const<i32>(9), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE121:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, native_c) -> void>(%[[VALUE_f9]], const<i32>(0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(read<@type[[TYPE_U]]>(%[[VALUE_e]])));
// DEFAULT-NEXT:         do %[[VALUE122:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, native_c) -> void>(%[[VALUE_f9]], const<i32>(1), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(read<@type[[TYPE_U]]>(%[[VALUE_e]])));
// DEFAULT-NEXT:         do %[[VALUE123:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f9]], const<i32>(2), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(read<@type[[TYPE_U]]>(%[[VALUE_e]])));
// DEFAULT-NEXT:         do %[[VALUE124:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f9]], const<i32>(3), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(read<@type[[TYPE_U]]>(%[[VALUE_e]])));
// DEFAULT-NEXT:         do %[[VALUE125:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f9]], const<i32>(4), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(read<@type[[TYPE_U]]>(%[[VALUE_e]])));
// DEFAULT-NEXT:         do %[[VALUE126:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f9]], const<i32>(5), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(read<@type[[TYPE_U]]>(%[[VALUE_e]])));
// DEFAULT-NEXT:         do %[[VALUE127:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f9]], const<i32>(6), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(read<@type[[TYPE_U]]>(%[[VALUE_e]])));
// DEFAULT-NEXT:         do %[[VALUE128:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f9]], const<i32>(7), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(read<@type[[TYPE_U]]>(%[[VALUE_e]])));
// DEFAULT-NEXT:         do %[[VALUE129:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f9]], const<i32>(8), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(read<@type[[TYPE_U]]>(%[[VALUE_e]])));
// DEFAULT-NEXT:         do %[[VALUE130:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f9]], const<i32>(9), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_U]], reason=vararg>(read<@type[[TYPE_U]]>(field3(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_U]]>(field3(%[[VALUE_v]]), copy<@type[[TYPE_U]], reason=assign>(read<@type[[TYPE_U]]>(%[[VALUE_e]])));
// DEFAULT-NEXT:         do %[[VALUE131:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, native_c) -> void>(%[[VALUE_f10]], const<i32>(0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(read<@type[[TYPE_V]]>(%[[VALUE_f]])));
// DEFAULT-NEXT:         do %[[VALUE132:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, native_c) -> void>(%[[VALUE_f10]], const<i32>(1), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(read<@type[[TYPE_V]]>(%[[VALUE_f]])));
// DEFAULT-NEXT:         do %[[VALUE133:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f10]], const<i32>(2), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(read<@type[[TYPE_V]]>(%[[VALUE_f]])));
// DEFAULT-NEXT:         do %[[VALUE134:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f10]], const<i32>(3), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(read<@type[[TYPE_V]]>(%[[VALUE_f]])));
// DEFAULT-NEXT:         do %[[VALUE135:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f10]], const<i32>(4), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(read<@type[[TYPE_V]]>(%[[VALUE_f]])));
// DEFAULT-NEXT:         do %[[VALUE136:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f10]], const<i32>(5), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(read<@type[[TYPE_V]]>(%[[VALUE_f]])));
// DEFAULT-NEXT:         do %[[VALUE137:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f10]], const<i32>(6), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(read<@type[[TYPE_V]]>(%[[VALUE_f]])));
// DEFAULT-NEXT:         do %[[VALUE138:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f10]], const<i32>(7), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(read<@type[[TYPE_V]]>(%[[VALUE_f]])));
// DEFAULT-NEXT:         do %[[VALUE139:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f10]], const<i32>(8), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(read<@type[[TYPE_V]]>(%[[VALUE_f]])));
// DEFAULT-NEXT:         do %[[VALUE140:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f10]], const<i32>(9), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), const<f64>(0.0), copy<@type[[TYPE_V]], reason=vararg>(read<@type[[TYPE_V]]>(field4(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_V]]>(field4(%[[VALUE_v]]), copy<@type[[TYPE_V]], reason=assign>(read<@type[[TYPE_V]]>(%[[VALUE_f]])));
// DEFAULT-NEXT:         do %[[VALUE141:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(logical_or<bool>(logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field2(field3(%[[VALUE_u]]))), read<f64>(field2(field3(%[[VALUE_v]]))))), ne<f64, exceptions=observable>(read<f64>(field3(field3(%[[VALUE_u]]))), read<f64>(field3(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field2(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field3(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<f64>(field0(field5(%[[VALUE_u]])), const<f64>(9.5));
// DEFAULT-NEXT:         write<i64>(field1(field5(%[[VALUE_u]])), reinterpret<i64, reason=assign, fits=always>(const<u64>(6148914691236517205)));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(call<@type[[TYPE_W]], signature=fn(i32, ...) -> @type[[TYPE_W]], abi=sysv64(scalar, native_c) -> native_c>(%[[VALUE_f11]], const<i32>(0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE142:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(call<@type[[TYPE_W]], signature=fn(i32, ...) -> @type[[TYPE_W]], abi=sysv64(scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f11]], const<i32>(1), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE143:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(call<@type[[TYPE_W]], signature=fn(i32, ...) -> @type[[TYPE_W]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f11]], const<i32>(2), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE144:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(call<@type[[TYPE_W]], signature=fn(i32, ...) -> @type[[TYPE_W]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f11]], const<i32>(3), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE145:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(call<@type[[TYPE_W]], signature=fn(i32, ...) -> @type[[TYPE_W]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f11]], const<i32>(4), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE146:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(call<@type[[TYPE_W]], signature=fn(i32, ...) -> @type[[TYPE_W]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f11]], const<i32>(5), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE147:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(call<@type[[TYPE_W]], signature=fn(i32, ...) -> @type[[TYPE_W]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f11]], const<i32>(6), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE148:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(call<@type[[TYPE_W]], signature=fn(i32, ...) -> @type[[TYPE_W]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f11]], const<i32>(7), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE149:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(call<@type[[TYPE_W]], signature=fn(i32, ...) -> @type[[TYPE_W]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f11]], const<i32>(8), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE150:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(call<@type[[TYPE_W]], signature=fn(i32, ...) -> @type[[TYPE_W]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f11]], const<i32>(9), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE151:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(call<@type[[TYPE_X]], signature=fn(i32, ...) -> @type[[TYPE_X]], abi=sysv64(scalar, native_c) -> native_c>(%[[VALUE_f12]], const<i32>(0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE152:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(call<@type[[TYPE_X]], signature=fn(i32, ...) -> @type[[TYPE_X]], abi=sysv64(scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f12]], const<i32>(1), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE153:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(call<@type[[TYPE_X]], signature=fn(i32, ...) -> @type[[TYPE_X]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f12]], const<i32>(2), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE154:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(call<@type[[TYPE_X]], signature=fn(i32, ...) -> @type[[TYPE_X]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f12]], const<i32>(3), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE155:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(call<@type[[TYPE_X]], signature=fn(i32, ...) -> @type[[TYPE_X]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f12]], const<i32>(4), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE156:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(call<@type[[TYPE_X]], signature=fn(i32, ...) -> @type[[TYPE_X]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f12]], const<i32>(5), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE157:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(call<@type[[TYPE_X]], signature=fn(i32, ...) -> @type[[TYPE_X]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f12]], const<i32>(6), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE158:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(call<@type[[TYPE_X]], signature=fn(i32, ...) -> @type[[TYPE_X]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f12]], const<i32>(7), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE159:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(call<@type[[TYPE_X]], signature=fn(i32, ...) -> @type[[TYPE_X]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f12]], const<i32>(8), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE160:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(call<@type[[TYPE_X]], signature=fn(i32, ...) -> @type[[TYPE_X]], abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> native_c>(%[[VALUE_f12]], const<i32>(9), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))))));
// DEFAULT-NEXT:         do %[[VALUE161:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, native_c) -> void>(%[[VALUE_f13]], const<i32>(0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(read<@type[[TYPE_W]]>(%[[VALUE_g]])));
// DEFAULT-NEXT:         do %[[VALUE162:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f13]], const<i32>(1), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(read<@type[[TYPE_W]]>(%[[VALUE_g]])));
// DEFAULT-NEXT:         do %[[VALUE163:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f13]], const<i32>(2), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(read<@type[[TYPE_W]]>(%[[VALUE_g]])));
// DEFAULT-NEXT:         do %[[VALUE164:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f13]], const<i32>(3), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(read<@type[[TYPE_W]]>(%[[VALUE_g]])));
// DEFAULT-NEXT:         do %[[VALUE165:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f13]], const<i32>(4), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(read<@type[[TYPE_W]]>(%[[VALUE_g]])));
// DEFAULT-NEXT:         do %[[VALUE166:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f13]], const<i32>(5), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(read<@type[[TYPE_W]]>(%[[VALUE_g]])));
// DEFAULT-NEXT:         do %[[VALUE167:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f13]], const<i32>(6), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(read<@type[[TYPE_W]]>(%[[VALUE_g]])));
// DEFAULT-NEXT:         do %[[VALUE168:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f13]], const<i32>(7), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(read<@type[[TYPE_W]]>(%[[VALUE_g]])));
// DEFAULT-NEXT:         do %[[VALUE169:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f13]], const<i32>(8), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(read<@type[[TYPE_W]]>(%[[VALUE_g]])));
// DEFAULT-NEXT:         do %[[VALUE170:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f13]], const<i32>(9), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_W]], reason=vararg>(read<@type[[TYPE_W]]>(field5(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_W]]>(field5(%[[VALUE_v]]), copy<@type[[TYPE_W]], reason=assign>(read<@type[[TYPE_W]]>(%[[VALUE_g]])));
// DEFAULT-NEXT:         do %[[VALUE171:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, native_c) -> void>(%[[VALUE_f14]], const<i32>(0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(read<@type[[TYPE_X]]>(%[[VALUE_h]])));
// DEFAULT-NEXT:         do %[[VALUE172:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f14]], const<i32>(1), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(read<@type[[TYPE_X]]>(%[[VALUE_h]])));
// DEFAULT-NEXT:         do %[[VALUE173:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f14]], const<i32>(2), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(read<@type[[TYPE_X]]>(%[[VALUE_h]])));
// DEFAULT-NEXT:         do %[[VALUE174:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f14]], const<i32>(3), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(read<@type[[TYPE_X]]>(%[[VALUE_h]])));
// DEFAULT-NEXT:         do %[[VALUE175:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f14]], const<i32>(4), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(read<@type[[TYPE_X]]>(%[[VALUE_h]])));
// DEFAULT-NEXT:         do %[[VALUE176:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f14]], const<i32>(5), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(read<@type[[TYPE_X]]>(%[[VALUE_h]])));
// DEFAULT-NEXT:         do %[[VALUE177:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f14]], const<i32>(6), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(read<@type[[TYPE_X]]>(%[[VALUE_h]])));
// DEFAULT-NEXT:         do %[[VALUE178:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f14]], const<i32>(7), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(read<@type[[TYPE_X]]>(%[[VALUE_h]])));
// DEFAULT-NEXT:         do %[[VALUE179:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f14]], const<i32>(8), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(read<@type[[TYPE_X]]>(%[[VALUE_h]])));
// DEFAULT-NEXT:         do %[[VALUE180:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         call<void, signature=fn(i32, ...) -> void, abi=sysv64(scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, scalar, native_c) -> void>(%[[VALUE_f14]], const<i32>(9), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), const<i32>(0), const<f64>(0.0), copy<@type[[TYPE_X]], reason=vararg>(read<@type[[TYPE_X]]>(field6(%[[VALUE_u]]))));
// DEFAULT-NEXT:         write<@type[[TYPE_X]]>(field6(%[[VALUE_v]]), copy<@type[[TYPE_X]], reason=assign>(read<@type[[TYPE_X]]>(%[[VALUE_h]])));
// DEFAULT-NEXT:         do %[[VALUE181:[0-9]+]]
// DEFAULT-NEXT:             {
// DEFAULT-NEXT:                 if logical_or<bool>(ne<f64, exceptions=observable>(read<f64>(field0(field3(%[[VALUE_u]]))), read<f64>(field0(field3(%[[VALUE_v]])))), ne<f64, exceptions=observable>(read<f64>(field1(field3(%[[VALUE_u]]))), read<f64>(field1(field3(%[[VALUE_v]])))))
// DEFAULT-NEXT:                     call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:                 update<f64, result=new>(field0(field3(%[[VALUE_u]])), add<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:                 update<f64, result=new>(field1(field3(%[[VALUE_u]])), sub<f64, rounding=nearest_even, exceptions=observable, contract=fast>(old<f64>, int_to_float<f64, reason=usual_arith, exact=true, rounding=nearest_even, exceptions=observable>(const<i32>(1))));
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:         while ne<i32>(const<i32>(0), const<i32>(0));
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
