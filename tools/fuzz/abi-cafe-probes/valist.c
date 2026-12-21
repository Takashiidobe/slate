#include <stdarg.h>

void probe(unsigned, unsigned, unsigned);

struct Pair {
    int a;
    double b;
};

int vforward(int tag, va_list ap);
int vforward_copy(int tag, va_list ap);

#ifdef ABI_CALLEE
int vforward(int tag, va_list ap) {
    int i = va_arg(ap, int);
    double d = va_arg(ap, double);
    struct Pair p = va_arg(ap, struct Pair);
    int tail = va_arg(ap, int);
    probe(0, 0, tag == 1);
    probe(0, 1, i == 21);
    probe(0, 2, d == 2.5);
    probe(0, 3, p.a == 31 && p.b == 32.5);
    probe(0, 4, tail == 99);
    return 55;
}

int vforward_copy(int tag, va_list ap) {
    va_list copy;
    va_copy(copy, ap);
    int i1 = va_arg(ap, int);
    double d1 = va_arg(ap, double);
    int i2 = va_arg(copy, int);
    double d2 = va_arg(copy, double);
    va_end(copy);
    probe(1, 0, tag == 2);
    probe(1, 1, i1 == 10 && i2 == 10);
    probe(1, 2, d1 == 4.25 && d2 == 4.25);
    return 66;
}
#endif

#ifdef ABI_CALLER
static int call_forward(int tag, ...) {
    va_list ap;
    va_start(ap, tag);
    int r = vforward(tag, ap);
    va_end(ap);
    return r;
}

static int call_copy(int tag, ...) {
    va_list ap;
    va_start(ap, tag);
    int r = vforward_copy(tag, ap);
    va_end(ap);
    return r;
}

void do_test(void) {
    struct Pair p = {.a = 31, .b = 32.5};
    probe(0, 5, call_forward(1, 21, 2.5, p, 99) == 55);
    probe(1, 3, call_copy(2, 10, 4.25) == 66);
}
#endif
