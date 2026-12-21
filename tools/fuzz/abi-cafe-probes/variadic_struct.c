#include <stdarg.h>

void probe(unsigned, unsigned, unsigned);

struct Pair {
    int a;
    double b;
};

struct Big {
    long long a;
    long long b;
    long long c;
};

struct Pair take_structs(int n, ...);
int take_mixed_overflow(int i0, int i1, int i2, int i3, int i4, int i5, ...);

#ifdef ABI_CALLEE
struct Pair take_structs(int n, ...) {
    va_list ap;
    va_start(ap, n);
    struct Pair p = va_arg(ap, struct Pair);
    struct Big b = va_arg(ap, struct Big);
    int tail = va_arg(ap, int);
    va_end(ap);
    probe(0, 0, n == 3);
    probe(0, 1, p.a == 21);
    probe(0, 2, p.b == 22.5);
    probe(0, 3, b.a == 31);
    probe(0, 4, b.b == 32);
    probe(0, 5, b.c == 33);
    probe(0, 6, tail == 99);
    struct Pair out = {.a = 41, .b = 42.25};
    return out;
}

int take_mixed_overflow(int i0, int i1, int i2, int i3, int i4, int i5, ...) {
    va_list ap;
    va_start(ap, i5);
    double f0 = va_arg(ap, double);
    struct Pair p = va_arg(ap, struct Pair);
    int tail = va_arg(ap, int);
    va_end(ap);
    probe(1, 0, i0 == 1 && i5 == 6);
    probe(1, 1, f0 == 3.5);
    probe(1, 2, p.a == 51 && p.b == 52.5);
    probe(1, 3, tail == 77);
    return 123;
}
#endif

#ifdef ABI_CALLER
void do_test(void) {
    struct Pair p = {.a = 21, .b = 22.5};
    struct Big b = {.a = 31, .b = 32, .c = 33};
    struct Pair out = take_structs(3, p, b, 99);
    probe(0, 7, out.a == 41);
    probe(0, 8, out.b == 42.25);

    struct Pair p2 = {.a = 51, .b = 52.5};
    probe(1, 4, take_mixed_overflow(1, 2, 3, 4, 5, 6, 3.5, p2, 77) == 123);
}
#endif
