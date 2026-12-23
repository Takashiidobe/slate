#include <stdio.h>

#include "reg_struct_return_long_double.h"

static long double local(int head, long double value, int tail) {
    return value / head - tail;
}

int caller_main(void) {
    struct one one = scale((struct one){1.25f}, 3);
    printf("caller scale %.2f\n", one.a);
    struct pair pair = swap((struct pair){4, 5}, 6);
    printf("caller swap %d %d\n", pair.a, pair.b);
    printf("caller widen %.2Lf\n", widen(7, 8.5L, 9));
    printf("caller apply %.2Lf %.2Lf\n", apply(local, 10.5L), apply(widen, 11.5L));
    printf("caller narrow %d\n", narrow(12.5L, 1, 2, 3, 4));
    return 0;
}
