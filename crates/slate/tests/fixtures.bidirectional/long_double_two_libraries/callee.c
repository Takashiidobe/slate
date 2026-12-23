#include <math.h>
#include <stdio.h>

#include "long_double_two_libraries.h"

long double scale(long double value, int factor) {
    printf("callee scale %.3Lf %d\n", value, factor);
    return sqrtl(value * value) * factor + 0.5L;
}

_Complex long double rotate(_Complex long double value, int tail) {
    printf("callee rotate %.3Lf %.3Lf %d\n", __real__ value, __imag__ value, tail);
    return value + value;
}

long double apply(long double (*step)(long double, int), long double value) {
    return step(value, 3) - 1;
}
