#include <stdio.h>

#include "i686_expanded_union.h"

union wide echo_wide(int head, union wide value, int tail) {
    printf("callee wide %d %.2f %d\n", head, value.a, tail);
    value.a += tail;
    return value;
}

union narrow __attribute__((stdcall)) echo_narrow(union narrow value, int tail) {
    printf("callee narrow %ld %d\n", value.a, tail);
    value.a += tail;
    return value;
}

union paired echo_paired(union paired value, int tail) {
    printf("callee paired %.2f %.2f %d\n", __real__ value.b, __imag__ value.b, tail);
    __real__ value.b += tail;
    return value;
}

union plain echo_plain(union plain value, int tail) {
    printf("callee plain %.2f %d\n", value.b, tail);
    value.b += tail;
    return value;
}

int apply(step callback, int tail) {
    union wide value = {3.75};
    return (int)callback(5, value, tail).a;
}

_Complex float complex_float(_Complex float value, int tail) {
    return value + tail;
}

_Complex int complex_int(_Complex int value, int tail) {
    return value + tail;
}

_Complex short complex_short(_Complex short value, int tail) {
    return value + (short)tail;
}

_Complex char complex_char(_Complex char value, int tail) {
    return value + (char)tail;
}

_Complex double complex_double(_Complex double value, int tail) {
    return value + tail;
}
