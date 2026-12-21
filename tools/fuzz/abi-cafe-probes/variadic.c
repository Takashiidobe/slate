#include <stdarg.h>
#include <stdint.h>

void probe(unsigned, unsigned, unsigned);

int sum_scalars(int n, ...);
double sum_floats(int n, ...);
int sum_overflow(int n, ...);

#ifdef ABI_CALLEE
int sum_scalars(int n, ...) {
    va_list ap;
    va_start(ap, n);
    int c = va_arg(ap, int);
    int s = va_arg(ap, int);
    int i = va_arg(ap, int);
    long long ll = va_arg(ap, long long);
    double f = va_arg(ap, double);
    double d = va_arg(ap, double);
    void *p = va_arg(ap, void *);
    va_end(ap);
    probe(0, 0, n == 7);
    probe(0, 1, c == 11);
    probe(0, 2, s == -22);
    probe(0, 3, i == 33);
    probe(0, 4, ll == 0x1122334455LL);
    probe(0, 5, f == 1.5);
    probe(0, 6, d == 2.25);
    probe(0, 7, (uintptr_t)p == 0x1234U);
    return 77;
}

double sum_floats(int n, ...) {
    va_list ap;
    va_start(ap, n);
    for (int i = 0; i < n; ++i) {
        double v = va_arg(ap, double);
        probe(1, (unsigned)i, v == (double)(i + 1) * 0.5);
    }
    va_end(ap);
    return 9.25;
}

int sum_overflow(int n, ...) {
    va_list ap;
    va_start(ap, n);
    probe(2, 0, n == 18);
    for (int i = 0; i < 8; ++i) {
        long v = va_arg(ap, long);
        probe(2, (unsigned)(1 + i), v == 100L + i);
    }
    for (int i = 0; i < 10; ++i) {
        double v = va_arg(ap, double);
        probe(2, (unsigned)(9 + i), v == 20.0 + (double)i);
    }
    int tail = va_arg(ap, int);
    va_end(ap);
    probe(2, 19, tail == 999);
    return 88;
}
#endif

#ifdef ABI_CALLER
void do_test(void) {
    char c = 11;
    short s = -22;
    float f = 1.5f;
    void *p = (void *)(uintptr_t)0x1234U;
    probe(0, 8, sum_scalars(7, c, s, 33, 0x1122334455LL, f, 2.25, p) == 77);
    probe(
        1,
        10,
        sum_floats(10, 0.5f, 1.0, 1.5f, 2.0, 2.5f, 3.0, 3.5f, 4.0, 4.5f, 5.0) == 9.25
    );
    probe(
        2,
        20,
        sum_overflow(
            18,
            100L,
            101L,
            102L,
            103L,
            104L,
            105L,
            106L,
            107L,
            20.0,
            21.0,
            22.0,
            23.0,
            24.0,
            25.0,
            26.0,
            27.0,
            28.0,
            29.0,
            999
        ) == 88
    );
}
#endif
