#include <stdio.h>

#include "long_double_layout_flag.h"

int caller_main(void) {
    struct tagged values[3] = {{1, 1.5L}, {2, 2.5L}, {3, 3.5L}};
    printf("%d %d\n", is_one(1), is_one(2));
    printf("%.3f\n", halve(3));
    printf("%.2Lf\n", scale(3, 1.25L));
    printf("%.2Lf\n", sum(values, 3));
    printf("%d\n", (int)sizeof(struct tagged));
    return 0;
}
