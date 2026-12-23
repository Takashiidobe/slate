#include <stdio.h>

#include "empty_record_return.h"

static int local_sum;

static struct empty local(int x) {
    local_sum += x;
    return (struct empty){};
}

int caller_main(void) {
    int guard[4] = {1, 2, 3, 4};
    struct empty e = {};
    int sum = 0;
    for (int i = 0; i < 100; i++) {
        callback f = i % 3 ? plain : pick();
        f(i);
        sum += last();
    }
    printf("sum %d\n", sum);
    e = plain(1);
    printf("plain %d\n", last());
    through_union(2, 2.5);
    printf("union %d\n", last());
    through_array(e, 3);
    printf("array %d\n", last());
    through_aligned(4);
    printf("aligned %d\n", last());
    falls_off(5);
    printf("falls_off %d\n", last());
    variadic(3, 1, 2, 3);
    printf("variadic %d\n", last());
    from_macro(10);
    printf("macro %d\n", last());
    guarded(12);
    printf("guarded %d\n", last());
    forward(17);
    printf("forward %d\n", last());
    printf("run %d\n", run(local, 8));
    printf("local %d\n", local_sum);
    printf("run %d\n", run(plain, 20));
    printf("last %d\n", last());
    printf("guard %d %d %d %d\n", guard[0], guard[1], guard[2], guard[3]);
    return 0;
}
