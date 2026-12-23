#include "i686_vectorcall_registers.h"

int VECTORCALL take_int_int(int a0, int a1) {
    return (a0) + (a1) * 10;
}

int VECTORCALL take_int_int_int(int a0, int a1, int a2) {
    return (a0) + (a1) * 10 + (a2) * 100;
}

int VECTORCALL take_wide_int(long long a0, int a1) {
    return ((int)(a0 >> 32) + (int)a0) + (a1) * 10;
}

int VECTORCALL take_int_wide_int(int a0, long long a1, int a2) {
    return (a0) + ((int)(a1 >> 32) + (int)a1) * 10 + (a2) * 100;
}

int VECTORCALL take_wide_int_int(long long a0, int a1, int a2) {
    return ((int)(a0 >> 32) + (int)a0) + (a1) * 10 + (a2) * 100;
}

int VECTORCALL take_wide_wide_int(long long a0, long long a1, int a2) {
    return ((int)(a0 >> 32) + (int)a0) + ((int)(a1 >> 32) + (int)a1) * 10 + (a2) * 100;
}

int VECTORCALL take_chars_int(struct chars a0, int a1) {
    return (a0.a[0] + a0.a[2]) + (a1) * 10;
}

int VECTORCALL take_int_chars(int a0, struct chars a1) {
    return (a0) + (a1.a[0] + a1.a[2]) * 10;
}

int VECTORCALL take_int_pair(int a0, struct pair a1) {
    return (a0) + (a1.a + a1.b) * 10;
}

int VECTORCALL take_int_int_pair(int a0, int a1, struct pair a2) {
    return (a0) + (a1) * 10 + (a2.a + a2.b) * 100;
}

int VECTORCALL take_double_int(double a0, int a1) {
    return ((int)a0) + (a1) * 10;
}

int VECTORCALL take_wide_double_int(long long a0, double a1, int a2) {
    return ((int)(a0 >> 32) + (int)a0) + ((int)a1) * 10 + (a2) * 100;
}

int VECTORCALL take_double_int_int(double a0, int a1, int a2) {
    return ((int)a0) + (a1) * 10 + (a2) * 100;
}

int VECTORCALL take_one_int(struct one a0, int a1) {
    return (a0.a) + (a1) * 10;
}

int VECTORCALL take_one_int_int(struct one a0, int a1, int a2) {
    return (a0.a) + (a1) * 10 + (a2) * 100;
}

int VECTORCALL take_one_wide(struct one a0, long long a1) {
    return (a0.a) + ((int)(a1 >> 32) + (int)a1) * 10;
}
