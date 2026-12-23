#include "fastcall_registers.h"

int FASTCALL take_int_int(int a0, int a1) {
    return (a0) + (a1) * 10;
}

int FASTCALL take_int_int_int(int a0, int a1, int a2) {
    return (a0) + (a1) * 10 + (a2) * 100;
}

int FASTCALL take_wide_int(long long a0, int a1) {
    return ((int)(a0 >> 32) + (int)a0) + (a1) * 10;
}

int FASTCALL take_int_wide(int a0, long long a1) {
    return (a0) + ((int)(a1 >> 32) + (int)a1) * 10;
}

int FASTCALL take_int_wide_int(int a0, long long a1, int a2) {
    return (a0) + ((int)(a1 >> 32) + (int)a1) * 10 + (a2) * 100;
}

int FASTCALL take_wide_int_int(long long a0, int a1, int a2) {
    return ((int)(a0 >> 32) + (int)a0) + (a1) * 10 + (a2) * 100;
}

int FASTCALL take_wide_wide_int(long long a0, long long a1, int a2) {
    return ((int)(a0 >> 32) + (int)a0) + ((int)(a1 >> 32) + (int)a1) * 10 + (a2) * 100;
}

int FASTCALL take_one_int(struct one a0, int a1) {
    return (a0.a) + (a1) * 10;
}

int FASTCALL take_one_int_int(struct one a0, int a1, int a2) {
    return (a0.a) + (a1) * 10 + (a2) * 100;
}

int FASTCALL take_int_one_int(int a0, struct one a1, int a2) {
    return (a0) + (a1.a) * 10 + (a2) * 100;
}

int FASTCALL take_one_one_int(struct one a0, struct one a1, int a2) {
    return (a0.a) + (a1.a) * 10 + (a2) * 100;
}

int FASTCALL take_short_one(short a0, struct one a1) {
    return (a0) + (a1.a) * 10;
}

int FASTCALL take_pair_int(struct pair a0, int a1) {
    return (a0.a + a0.b) + (a1) * 10;
}

int FASTCALL take_int_pair_int(int a0, struct pair a1, int a2) {
    return (a0) + (a1.a + a1.b) * 10 + (a2) * 100;
}

int FASTCALL take_int_pair_int_int(int a0, struct pair a1, int a2, int a3) {
    return (a0) + (a1.a + a1.b) * 10 + (a2) * 100 + (a3) * 1000;
}

int FASTCALL take_wrapped_int(struct wrapped a0, int a1) {
    return ((int)a0.a) + (a1) * 10;
}

int FASTCALL take_int_wrapped_int(int a0, struct wrapped a1, int a2) {
    return (a0) + ((int)a1.a) * 10 + (a2) * 100;
}

int FASTCALL take_wrapped_int_int(struct wrapped a0, int a1, int a2) {
    return ((int)a0.a) + (a1) * 10 + (a2) * 100;
}

int FASTCALL take_double_int(double a0, int a1) {
    return ((int)a0) + (a1) * 10;
}

int FASTCALL take_double_int_int(double a0, int a1, int a2) {
    return ((int)a0) + (a1) * 10 + (a2) * 100;
}

int FASTCALL take_float_wide_int(float a0, long long a1, int a2) {
    return ((int)a0) + ((int)(a1 >> 32) + (int)a1) * 10 + (a2) * 100;
}

int FASTCALL take_chars_int(struct chars a0, int a1) {
    return (a0.a[0] + a0.a[2]) + (a1) * 10;
}

int FASTCALL take_chars_int_int(struct chars a0, int a1, int a2) {
    return (a0.a[0] + a0.a[2]) + (a1) * 10 + (a2) * 100;
}

int FASTCALL take_triple_int(struct triple a0, int a1) {
    return (a0.a + a0.b + a0.c) + (a1) * 10;
}

int FASTCALL take_int_triple_int(int a0, struct triple a1, int a2) {
    return (a0) + (a1.a + a1.b + a1.c) * 10 + (a2) * 100;
}

int FASTCALL take_mixed_int(struct mixed a0, int a1) {
    return (a0.a + a0.b) + (a1) * 10;
}

int FASTCALL take_mixed_int_int(struct mixed a0, int a1, int a2) {
    return (a0.a + a0.b) + (a1) * 10 + (a2) * 100;
}

#ifndef _MSC_VER
int FASTCALL take_complex_int(_Complex float a0, int a1) {
    return ((int)__real__ a0 + (int)__imag__ a0) + (a1) * 10;
}

int FASTCALL take_complex_int_int(_Complex float a0, int a1, int a2) {
    return ((int)__real__ a0 + (int)__imag__ a0) + (a1) * 10 + (a2) * 100;
}

int FASTCALL take_int_complex_int(int a0, _Complex float a1, int a2) {
    return (a0) + ((int)__real__ a1 + (int)__imag__ a1) * 10 + (a2) * 100;
}
#endif

#ifndef _MSC_VER
struct triple FASTCALL make_triple(int a, int b, int c) {
    struct triple result = {a, b, c};
    return result;
}

struct triple FASTCALL make_triple_wide(long long a, int b) {
    struct triple result = {(int)(a >> 32), (int)a, b};
    return result;
}
#endif

int FASTCALL apply(int (FASTCALL *callback)(long long, int, int), int a) {
    return callback(a, a + 1, a + 2);
}
