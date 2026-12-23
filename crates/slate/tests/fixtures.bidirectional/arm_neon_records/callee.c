#include "arm_neon_records.h"

float take_quads(float lead, two_quads value, float tail) {
    return lead + value.a[0] * 10 + value.b[3] * 100 + tail * 1000;
}

float take_pairs(float lead, three_pairs value, float tail) {
    return lead + value.a[1] * 10 + value.c[0] * 100 + tail * 1000;
}

int take_mixed(int lead, mixed value, int tail) {
    return lead + (int)value.a[2] * 10 + value.b * 100 + tail * 1000;
}

float exhausted(two_quads a, two_quads b, two_quads c, float tail) {
    return a.a[0] + b.b[1] * 10 + c.b[2] * 100 + tail * 1000;
}

two_quads make_quads(float lead) {
    two_quads value = {{lead, 2, 3, 4}, {5, 6, 7, 8}};
    return value;
}

three_pairs make_pairs(float lead) {
    three_pairs value = {{lead, 2}, {3, 4}, {5, 6}};
    return value;
}

float visit(float (*function)(float, two_quads, float), two_quads value) {
    return function(1, value, 3);
}
