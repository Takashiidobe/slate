#include <stdio.h>

#include "struct_roundtrip.h"

struct mixed scale(struct mixed value, long a, long b, long c, long d, long e, long f, int tail) {
    printf("scale %.1f %d %ld %ld %ld %ld %ld %ld %d\n", value.a, value.b, a, b, c, d, e, f, tail);
    struct mixed result = {value.a * 2, value.b * 2};
    return result;
}

struct hfa apply(transform callback, struct hfa value) {
    struct hfa result = callback(value);
    printf("apply %.1f %.1f %.1f\n", result.a, result.b, result.c);
    return result;
}
