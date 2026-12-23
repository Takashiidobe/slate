#include "sysv_half_records.h"

int read_half1(int lead, half1 v, double tail) {
    return lead * 100000 + (int)tail * 10000 + (int)v.a * 1;
}

int spill_half1(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half1 v, half1 w, int tail) {
    return read_half1(1, v, 1) + read_half1(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

half1 next_half1(half1 v) {
    v.a += 1;
    return v;
}

int read_half3(int lead, half3 v, double tail) {
    return lead * 100000 + (int)tail * 10000 + (int)v.a[0] * 1
           + (int)v.a[1] * 2
           + (int)v.a[2] * 3;
}

int spill_half3(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half3 v, half3 w, int tail) {
    return read_half3(1, v, 1) + read_half3(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

half3 next_half3(half3 v) {
    v.a[0] += 1;
    v.a[1] += 1;
    v.a[2] += 1;
    return v;
}

int read_half4(int lead, half4 v, double tail) {
    return lead * 100000 + (int)tail * 10000 + (int)v.a[0] * 1
           + (int)v.a[1] * 2
           + (int)v.a[2] * 3
           + (int)v.a[3] * 4;
}

int spill_half4(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half4 v, half4 w, int tail) {
    return read_half4(1, v, 1) + read_half4(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

half4 next_half4(half4 v) {
    v.a[0] += 1;
    v.a[1] += 1;
    v.a[2] += 1;
    v.a[3] += 1;
    return v;
}

int read_half5(int lead, half5 v, double tail) {
    return lead * 100000 + (int)tail * 10000 + (int)v.a[0] * 1
           + (int)v.a[1] * 2
           + (int)v.a[2] * 3
           + (int)v.a[3] * 4
           + (int)v.a[4] * 5;
}

int spill_half5(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half5 v, half5 w, int tail) {
    return read_half5(1, v, 1) + read_half5(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

half5 next_half5(half5 v) {
    v.a[0] += 1;
    v.a[1] += 1;
    v.a[2] += 1;
    v.a[3] += 1;
    v.a[4] += 1;
    return v;
}

int read_half8(int lead, half8 v, double tail) {
    return lead * 100000 + (int)tail * 10000 + (int)v.a[0] * 1
           + (int)v.a[1] * 2
           + (int)v.a[2] * 3
           + (int)v.a[3] * 4
           + (int)v.a[4] * 5
           + (int)v.a[5] * 6
           + (int)v.a[6] * 7
           + (int)v.a[7] * 8;
}

int spill_half8(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half8 v, half8 w, int tail) {
    return read_half8(1, v, 1) + read_half8(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

half8 next_half8(half8 v) {
    v.a[0] += 1;
    v.a[1] += 1;
    v.a[2] += 1;
    v.a[3] += 1;
    v.a[4] += 1;
    v.a[5] += 1;
    v.a[6] += 1;
    v.a[7] += 1;
    return v;
}

int read_half_float(int lead, half_float v, double tail) {
    return lead * 100000 + (int)tail * 10000 + (int)v.a * 1
           + (int)v.b * 2;
}

int spill_half_float(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half_float v, half_float w, int tail) {
    return read_half_float(1, v, 1) + read_half_float(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

half_float next_half_float(half_float v) {
    v.a += 1;
    v.b += 1;
    return v;
}

int read_long_half(int lead, long_half v, double tail) {
    return lead * 100000 + (int)tail * 10000 + (int)v.a * 1
           + (int)v.b * 2;
}

int spill_long_half(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, long_half v, long_half w, int tail) {
    return read_long_half(1, v, 1) + read_long_half(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

long_half next_long_half(long_half v) {
    v.a += 1;
    v.b += 1;
    return v;
}

int read_half_long(int lead, half_long v, double tail) {
    return lead * 100000 + (int)tail * 10000 + (int)v.a * 1
           + (int)v.b * 2;
}

int spill_half_long(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half_long v, half_long w, int tail) {
    return read_half_long(1, v, 1) + read_half_long(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

half_long next_half_long(half_long v) {
    v.a += 1;
    v.b += 1;
    return v;
}

int read_half_short(int lead, half_short v, double tail) {
    return lead * 100000 + (int)tail * 10000 + (int)v.a * 1
           + (int)v.b * 2;
}

int spill_half_short(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half_short v, half_short w, int tail) {
    return read_half_short(1, v, 1) + read_half_short(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

half_short next_half_short(half_short v) {
    v.a += 1;
    v.b += 1;
    return v;
}

int read_quad(int lead, quad v, double tail) {
    return lead * 100000 + (int)tail * 10000 + (int)v.a * 1;
}

int spill_quad(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, quad v, quad w, int tail) {
    return read_quad(1, v, 1) + read_quad(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

quad next_quad(quad v) {
    v.a += 1;
    return v;
}

int read_brain1(int lead, brain1 v, double tail) {
    return lead * 100000 + (int)tail * 10000 + brain(&v.a) * 1;
}

int spill_brain1(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, brain1 v, brain1 w, int tail) {
    return read_brain1(1, v, 1) + read_brain1(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

brain1 next_brain1(brain1 v) {
    set_brain(&v.a, brain(&v.a) + 1);
    return v;
}

int read_brain3(int lead, brain3 v, double tail) {
    return lead * 100000 + (int)tail * 10000 + brain(&v.a[0]) * 1
           + brain(&v.a[1]) * 2
           + brain(&v.a[2]) * 3;
}

int spill_brain3(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, brain3 v, brain3 w, int tail) {
    return read_brain3(1, v, 1) + read_brain3(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

brain3 next_brain3(brain3 v) {
    set_brain(&v.a[0], brain(&v.a[0]) + 1);
    set_brain(&v.a[1], brain(&v.a[1]) + 1);
    set_brain(&v.a[2], brain(&v.a[2]) + 1);
    return v;
}

int read_brain_long(int lead, brain_long v, double tail) {
    return lead * 100000 + (int)tail * 10000 + brain(&v.a) * 1
           + (int)v.b * 2;
}

int spill_brain_long(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, brain_long v, brain_long w, int tail) {
    return read_brain_long(1, v, 1) + read_brain_long(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

brain_long next_brain_long(brain_long v) {
    set_brain(&v.a, brain(&v.a) + 1);
    v.b += 1;
    return v;
}

int read_long_brain(int lead, long_brain v, double tail) {
    return lead * 100000 + (int)tail * 10000 + (int)v.a * 1
           + brain(&v.b[0]) * 2
           + brain(&v.b[1]) * 3;
}

int spill_long_brain(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, long_brain v, long_brain w, int tail) {
    return read_long_brain(1, v, 1) + read_long_brain(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

long_brain next_long_brain(long_brain v) {
    v.a += 1;
    set_brain(&v.b[0], brain(&v.b[0]) + 1);
    set_brain(&v.b[1], brain(&v.b[1]) + 1);
    return v;
}

int read_brain_double(int lead, brain_double v, double tail) {
    return lead * 100000 + (int)tail * 10000 + brain(&v.a[0]) * 1
           + brain(&v.a[1]) * 2
           + (int)v.b * 3;
}

int spill_brain_double(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, brain_double v, brain_double w, int tail) {
    return read_brain_double(1, v, 1) + read_brain_double(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

brain_double next_brain_double(brain_double v) {
    set_brain(&v.a[0], brain(&v.a[0]) + 1);
    set_brain(&v.a[1], brain(&v.a[1]) + 1);
    v.b += 1;
    return v;
}

int read_brain7(int lead, brain7 v, double tail) {
    return lead * 100000 + (int)tail * 10000 + brain(&v.a[0]) * 1
           + brain(&v.a[1]) * 2
           + brain(&v.a[2]) * 3
           + brain(&v.a[3]) * 4
           + brain(&v.a[4]) * 5
           + brain(&v.a[5]) * 6
           + brain(&v.a[6]) * 7;
}

int spill_brain7(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, brain7 v, brain7 w, int tail) {
    return read_brain7(1, v, 1) + read_brain7(2, w, 2) + (int)(a + b + c + d + e + f + g + h + i + j + k + l) + tail;
}

brain7 next_brain7(brain7 v) {
    set_brain(&v.a[0], brain(&v.a[0]) + 1);
    set_brain(&v.a[1], brain(&v.a[1]) + 1);
    set_brain(&v.a[2], brain(&v.a[2]) + 1);
    set_brain(&v.a[3], brain(&v.a[3]) + 1);
    set_brain(&v.a[4], brain(&v.a[4]) + 1);
    set_brain(&v.a[5], brain(&v.a[5]) + 1);
    set_brain(&v.a[6], brain(&v.a[6]) + 1);
    return v;
}
