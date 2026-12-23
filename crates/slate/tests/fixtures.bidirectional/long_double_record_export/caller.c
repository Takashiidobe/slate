#include <stdio.h>

#include "long_double_record_export.h"

int caller_main(void) {
    struct single single = echo_single(1, (struct single){2.5L}, 3);
    printf("caller single %.3Lf\n", single.a);

    struct pair (*volatile indirect)(int, struct pair, int) = echo_pair;
    struct pair pair = indirect(4, (struct pair){5.5L, 6}, 7);
    printf("caller pair %.3Lf %d\n", pair.a, pair.b);

    struct small small = echo_small(8.5L, (struct small){9, 10}, 11);
    printf("caller small %d %d\n", small.a, small.b);

    struct empty (*volatile empty_pointer)(long double, struct empty, int) = echo_empty;
    for (int i = 0; i < 3; i++) {
        empty_pointer(12.5L, echo_empty(13.5L, (struct empty){}, i), i);
    }

    struct single total = sum((struct single){1.0L}, 2, 2.5L, 3.5L);
    printf("caller sum %.3Lf\n", total.a);
    return 0;
}
