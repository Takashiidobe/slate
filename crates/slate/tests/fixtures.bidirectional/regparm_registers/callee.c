#include "regparm_registers.h"

struct pair result_pointer(int a, int b, int c) {
    return (struct pair){a * 10 + b, c};
}

int straddles(int a, int b, struct pair c, int d) {
    return a + b * 10 + c.a * 100 + c.b * 1000 + d * 10000;
}

int wide(long long a, int b, int c) {
    return (int)(a >> 32) + (int)a * 10 + b * 100 + c * 1000;
}

int wide_straddles(int a, int b, long long c, int d) {
    return a + b * 10 + (int)(c >> 32) * 100 + (int)c * 1000 + d * 10000;
}

int small(struct three a, long long b, int c) {
    return a.a[0] + a.a[1] * 10 + a.a[2] * 100 + (int)(b >> 32) * 1000 + (int)b * 10000 + c * 100000;
}

int all_registers(struct triple a, int b) {
    return a.a + a.b * 10 + a.c * 100 + b * 1000;
}

int on_stack(struct four a, int b) {
    return a.a[0] + a.a[1] * 10 + a.a[2] * 100 + a.a[3] * 1000 + b * 10000;
}

int float_record(struct wrapped a, int b, int c, int d) {
    return (int)(a.a * 2) + b * 10 + c * 100 + d * 1000;
}

int padded_record(struct padded a, int b, int c) {
    return (int)(a.a * 2) + b * 10 + c * 100;
}

int union_argument(union either a, double b, struct pair c, int d) {
    return a.a + (int)(b * 2) * 10 + c.a * 100 + c.b * 1000 + d * 10000;
}

int complex_argument(_Complex float a, int b, int c) {
    return (int)__real__ a + (int)__imag__ a * 10 + b * 100 + c * 1000;
}

int __attribute__((stdcall)) stdcall_pair(struct pair a, int b, int c) {
    return a.a + a.b * 10 + b * 100 + c * 1000;
}

int apply(int (*callback)(int, struct pair, int), int a) {
    return callback(a, (struct pair){a + 1, a + 2}, a + 3);
}
