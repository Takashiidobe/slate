#include <stdarg.h>
#include <stdio.h>

#include "long_double_record_export.h"

struct single echo_single(int head, struct single value, int tail) {
    printf("callee single %d %.3Lf %d\n", head, value.a, tail);
    return (struct single){value.a + tail};
}

struct pair echo_pair(int head, struct pair value, int tail) {
    printf("callee pair %d %.3Lf %d %d\n", head, value.a, value.b, tail);
    return (struct pair){value.a + tail, value.b + head};
}

struct small echo_small(long double head, struct small value, int tail) {
    printf("callee small %.3Lf %d %d %d\n", head, value.a, value.b, tail);
    return (struct small){value.a + tail, value.b + (int)head};
}

struct empty echo_empty(long double head, struct empty value, int tail) {
    printf("callee empty %.3Lf %d\n", head, tail);
    return value;
}

struct single sum(struct single first, int count, ...) {
    va_list args;
    va_start(args, count);
    for (int i = 0; i < count; i++) {
        first.a += va_arg(args, long double);
    }
    va_end(args);
    return first;
}
