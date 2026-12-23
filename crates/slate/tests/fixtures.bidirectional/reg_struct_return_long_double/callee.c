#include <stdio.h>

#include "reg_struct_return_long_double.h"

struct one __attribute__((stdcall)) scale(struct one value, int by) {
    printf("callee scale %.2f %d\n", value.a, by);
    value.a = value.a * by + 0.5f;
    return value;
}

struct pair swap(struct pair value, int add) {
    struct pair swapped = {value.b + add, value.a};
    return swapped;
}

long double widen(int head, long double value, int tail) {
    printf("callee widen %d %.2Lf %d\n", head, value, tail);
    return value * head + tail;
}

long double apply(long double (*callback)(int, long double, int), long double value) {
    return callback(2, value, 3) + callback(4, value, 5);
}

int narrow(long double value, int a, int b, int c, int d) {
    return (int)value + a * 1000 + b * 100 + c * 10 + d;
}
