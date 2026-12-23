#include <stdarg.h>

#include "empty_record_return.h"

static int seen;

int last(void) {
    return seen;
}

struct empty plain(int x) {
    struct empty e = {};
    seen = x;
    return e;
}

union nested through_union(int x, double y) {
    union nested u = {};
    seen = x + (int)(y * 2);
    return u;
}

union zero_array through_array(struct empty e, int x) {
    union zero_array u;
    (void)e;
    seen = x;
    return u;
}

struct aligned_zero through_aligned(int x) {
    struct aligned_zero a;
    seen = x;
    return a;
}

struct empty falls_off(int x) {
    seen = x;
}

struct empty variadic(int count, ...) {
    va_list args;
    va_start(args, count);
    seen = 0;
    for (int i = 0; i < count; i++)
        seen += va_arg(args, int);
    va_end(args);
    return (struct empty){};
}

#define FINISH(value) return plain(value)

struct empty from_macro(int x) {
    FINISH(x + 1);
}

struct empty guarded(int x) {
    seen = x;
    if (x < 0)
        __builtin_unreachable();
    return (struct empty){};
}

struct empty forward(int x) {
    if (x > 10)
        return plain(x - 10);
    return plain(x);
}

int run(callback f, int x) {
    f(x);
    struct empty e = f(x + 1);
    (void)e;
    return x + 2;
}

static struct empty hidden(int x) {
    seen = -x;
    return (struct empty){};
}

callback pick(void) {
    return hidden;
}
