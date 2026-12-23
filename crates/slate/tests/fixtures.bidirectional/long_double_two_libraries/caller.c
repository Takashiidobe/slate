#include <math.h>
#include <stdio.h>

#include "long_double_two_libraries.h"

static long double twice(long double value, int extra) {
    return sqrtl(value * value) * 2 + extra;
}

int caller_main(void) {
    long double scaled = scale(1.25L, 4) / 2;
    printf("caller scale %.3Lf\n", scaled);
    _Complex long double value;
    __real__ value = 1.5L;
    __imag__ value = scaled;
    value = rotate(value, 7);
    printf("caller rotate %.3Lf %.3Lf\n", __real__ value, __imag__ value);
    long double (*step)(long double, int) = twice;
    printf("caller apply %.3Lf %.3Lf\n", apply(step, 2.5L), step(1.0L, 1));
    return 0;
}
