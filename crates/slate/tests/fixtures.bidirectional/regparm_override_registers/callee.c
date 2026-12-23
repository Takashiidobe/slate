#include "regparm_override_registers.h"

int REGPARM0 take_int_int_regparm0(int a0, int a1) {
    return (a0) + (a1) * 10;
}

int REGPARM0 take_int_int_int_int_regparm0(int a0, int a1, int a2, int a3) {
    return (a0) + (a1) * 10 + (a2) * 100 + (a3) * 1000;
}

int REGPARM0 take_wide_int_regparm0(long long a0, int a1) {
    return ((int)(a0 >> 32) + (int)a0) + (a1) * 10;
}

int REGPARM0 take_int_wide_int_regparm0(int a0, long long a1, int a2) {
    return (a0) + ((int)(a1 >> 32) + (int)a1) * 10 + (a2) * 100;
}

int REGPARM0 take_one_int_regparm0(struct one a0, int a1) {
    return (a0.a) + (a1) * 10;
}

int REGPARM0 take_int_pair_int_regparm0(int a0, struct pair a1, int a2) {
    return (a0) + (a1.a + a1.b) * 10 + (a2) * 100;
}

int REGPARM0 take_int_pair_int_int_regparm0(int a0, struct pair a1, int a2, int a3) {
    return (a0) + (a1.a + a1.b) * 10 + (a2) * 100 + (a3) * 1000;
}

int REGPARM0 take_pair_int_regparm0(struct pair a0, int a1) {
    return (a0.a + a0.b) + (a1) * 10;
}

int REGPARM0 take_double_int_regparm0(double a0, int a1) {
    return ((int)a0) + (a1) * 10;
}

int REGPARM0 take_wrapped_int_int_regparm0(struct wrapped a0, int a1, int a2) {
    return ((int)a0.a) + (a1) * 10 + (a2) * 100;
}

int REGPARM0 take_triple_int_regparm0(struct triple a0, int a1) {
    return (a0.a + a0.b + a0.c) + (a1) * 10;
}

int REGPARM0 take_int_triple_int_regparm0(int a0, struct triple a1, int a2) {
    return (a0) + (a1.a + a1.b + a1.c) * 10 + (a2) * 100;
}

int REGPARM1 take_int_int_regparm1(int a0, int a1) {
    return (a0) + (a1) * 10;
}

int REGPARM1 take_int_int_int_int_regparm1(int a0, int a1, int a2, int a3) {
    return (a0) + (a1) * 10 + (a2) * 100 + (a3) * 1000;
}

int REGPARM1 take_wide_int_regparm1(long long a0, int a1) {
    return ((int)(a0 >> 32) + (int)a0) + (a1) * 10;
}

int REGPARM1 take_int_wide_int_regparm1(int a0, long long a1, int a2) {
    return (a0) + ((int)(a1 >> 32) + (int)a1) * 10 + (a2) * 100;
}

int REGPARM1 take_one_int_regparm1(struct one a0, int a1) {
    return (a0.a) + (a1) * 10;
}

int REGPARM1 take_int_pair_int_regparm1(int a0, struct pair a1, int a2) {
    return (a0) + (a1.a + a1.b) * 10 + (a2) * 100;
}

int REGPARM1 take_int_pair_int_int_regparm1(int a0, struct pair a1, int a2, int a3) {
    return (a0) + (a1.a + a1.b) * 10 + (a2) * 100 + (a3) * 1000;
}

int REGPARM1 take_pair_int_regparm1(struct pair a0, int a1) {
    return (a0.a + a0.b) + (a1) * 10;
}

int REGPARM1 take_double_int_regparm1(double a0, int a1) {
    return ((int)a0) + (a1) * 10;
}

int REGPARM1 take_wrapped_int_int_regparm1(struct wrapped a0, int a1, int a2) {
    return ((int)a0.a) + (a1) * 10 + (a2) * 100;
}

int REGPARM1 take_triple_int_regparm1(struct triple a0, int a1) {
    return (a0.a + a0.b + a0.c) + (a1) * 10;
}

int REGPARM1 take_int_triple_int_regparm1(int a0, struct triple a1, int a2) {
    return (a0) + (a1.a + a1.b + a1.c) * 10 + (a2) * 100;
}

int REGPARM2 take_int_int_regparm2(int a0, int a1) {
    return (a0) + (a1) * 10;
}

int REGPARM2 take_int_int_int_int_regparm2(int a0, int a1, int a2, int a3) {
    return (a0) + (a1) * 10 + (a2) * 100 + (a3) * 1000;
}

int REGPARM2 take_wide_int_regparm2(long long a0, int a1) {
    return ((int)(a0 >> 32) + (int)a0) + (a1) * 10;
}

int REGPARM2 take_int_wide_int_regparm2(int a0, long long a1, int a2) {
    return (a0) + ((int)(a1 >> 32) + (int)a1) * 10 + (a2) * 100;
}

int REGPARM2 take_one_int_regparm2(struct one a0, int a1) {
    return (a0.a) + (a1) * 10;
}

int REGPARM2 take_int_pair_int_regparm2(int a0, struct pair a1, int a2) {
    return (a0) + (a1.a + a1.b) * 10 + (a2) * 100;
}

int REGPARM2 take_int_pair_int_int_regparm2(int a0, struct pair a1, int a2, int a3) {
    return (a0) + (a1.a + a1.b) * 10 + (a2) * 100 + (a3) * 1000;
}

int REGPARM2 take_pair_int_regparm2(struct pair a0, int a1) {
    return (a0.a + a0.b) + (a1) * 10;
}

int REGPARM2 take_double_int_regparm2(double a0, int a1) {
    return ((int)a0) + (a1) * 10;
}

int REGPARM2 take_wrapped_int_int_regparm2(struct wrapped a0, int a1, int a2) {
    return ((int)a0.a) + (a1) * 10 + (a2) * 100;
}

int REGPARM2 take_triple_int_regparm2(struct triple a0, int a1) {
    return (a0.a + a0.b + a0.c) + (a1) * 10;
}

int REGPARM2 take_int_triple_int_regparm2(int a0, struct triple a1, int a2) {
    return (a0) + (a1.a + a1.b + a1.c) * 10 + (a2) * 100;
}

int STDCALL1 take_int_int_stdcall1(int a0, int a1) {
    return (a0) + (a1) * 10;
}

int STDCALL1 take_int_int_int_int_stdcall1(int a0, int a1, int a2, int a3) {
    return (a0) + (a1) * 10 + (a2) * 100 + (a3) * 1000;
}

int STDCALL1 take_wide_int_stdcall1(long long a0, int a1) {
    return ((int)(a0 >> 32) + (int)a0) + (a1) * 10;
}

int STDCALL1 take_int_wide_int_stdcall1(int a0, long long a1, int a2) {
    return (a0) + ((int)(a1 >> 32) + (int)a1) * 10 + (a2) * 100;
}

int STDCALL1 take_one_int_stdcall1(struct one a0, int a1) {
    return (a0.a) + (a1) * 10;
}

int STDCALL1 take_int_pair_int_stdcall1(int a0, struct pair a1, int a2) {
    return (a0) + (a1.a + a1.b) * 10 + (a2) * 100;
}

int STDCALL1 take_int_pair_int_int_stdcall1(int a0, struct pair a1, int a2, int a3) {
    return (a0) + (a1.a + a1.b) * 10 + (a2) * 100 + (a3) * 1000;
}

int STDCALL1 take_pair_int_stdcall1(struct pair a0, int a1) {
    return (a0.a + a0.b) + (a1) * 10;
}

int STDCALL1 take_double_int_stdcall1(double a0, int a1) {
    return ((int)a0) + (a1) * 10;
}

int STDCALL1 take_wrapped_int_int_stdcall1(struct wrapped a0, int a1, int a2) {
    return ((int)a0.a) + (a1) * 10 + (a2) * 100;
}

int STDCALL1 take_triple_int_stdcall1(struct triple a0, int a1) {
    return (a0.a + a0.b + a0.c) + (a1) * 10;
}

int STDCALL1 take_int_triple_int_stdcall1(int a0, struct triple a1, int a2) {
    return (a0) + (a1.a + a1.b + a1.c) * 10 + (a2) * 100;
}

int REGPARM0 take_complex_int_regparm0(_Complex float a0, int a1) {
    return ((int)__real__ a0 + (int)__imag__ a0) + (a1) * 10;
}

int REGPARM1 take_complex_int_regparm1(_Complex float a0, int a1) {
    return ((int)__real__ a0 + (int)__imag__ a0) + (a1) * 10;
}

int REGPARM2 take_complex_int_regparm2(_Complex float a0, int a1) {
    return ((int)__real__ a0 + (int)__imag__ a0) + (a1) * 10;
}

int STDCALL1 take_complex_int_stdcall1(_Complex float a0, int a1) {
    return ((int)__real__ a0 + (int)__imag__ a0) + (a1) * 10;
}

struct triple REGPARM1 make_triple(int a, int b, int c) {
    struct triple result = {a, b, c};
    return result;
}

struct triple REGPARM1 make_triple_wide(long long a, int b) {
    struct triple result = {(int)(a >> 32), (int)a, b};
    return result;
}

int REGPARM1 apply(int (REGPARM1 *callback)(long long, int, int), int a) {
    return callback(a, a + 1, a + 2);
}
