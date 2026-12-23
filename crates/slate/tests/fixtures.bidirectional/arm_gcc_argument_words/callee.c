#include "arm_gcc_argument_words.h"

static int sum_nine(nine v) {
    return v.a + (int)v.b * 2 + v.c * 3 + v.d * 4;
}

int after_two(int a, int b, nine v, int tail) {
    return a + b * 10 + sum_nine(v) * 100 + tail;
}

int after_one(int a, one v, one w, int tail) {
    return a + v.b * 10 + w.b * 1000 + tail * 100000;
}

int on_stack(int a, int b, int c, int d, int e, nine v, one w, int tail) {
    return a + b + c + d + e + sum_nine(v) * 10 + w.b * 10000 + tail * 1000000;
}

int behind_floats(doubles a, doubles b, float c, int d, nine v, int tail) {
    return (int)(a.a[3] + b.a[3] + c) + d * 100 + sum_nine(v) * 1000 + tail;
}

int stacked_doubles(doubles a, doubles b, float c, packed_doubles v, float tail) {
    return (int)(a.a[0] + b.a[1] + c + v.a[0] * 10 + v.a[3] * 100 + tail * 1000);
}

int complex_argument(int a, complex_record v, int tail) {
    return a + (int)(__real__ v.a * 10 + __imag__ v.a * 100) + tail * 1000;
}

complex_record complex_result(one v, int b) {
    complex_record result;
    __real__ result.a = v.b;
    __imag__ result.a = b;
    return result;
}
