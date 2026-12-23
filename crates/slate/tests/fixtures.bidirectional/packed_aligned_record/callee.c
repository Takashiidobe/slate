#include <stdio.h>

#include "packed_aligned_record.h"

struct packed2 echo(struct packed2 value, int tail) {
    printf("callee %d %d %d\n", value.a, value.b, tail);
    struct packed2 result = {41, 42};
    return result;
}

struct packed_raised echo_raised(struct packed_raised value, int tail) {
    printf("callee raised %d %d %d\n", value.a, value.b.x, tail);
    struct packed_raised result = {43, {44}};
    return result;
}

struct packed_float echo_float(struct packed_float value, int tail) {
    printf("callee float %g %g %d\n", value.a, value.b, tail);
    struct packed_float result = {4.5f, 4.25};
    return result;
}

struct packed_nested echo_nested(struct packed_nested value, int tail) {
    printf("callee nested %d %d %d %d\n", value.a, value.b.a, value.b.b, tail);
    struct packed_nested result = {47, {48, 49}};
    return result;
}

struct packed_natural echo_natural(struct packed_natural value, int tail) {
    printf("callee natural %g %g %d\n", value.a, value.b, tail);
    struct packed_natural result = {5.5f, 5.25f};
    return result;
}
