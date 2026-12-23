#include <stdio.h>

#include "empty.h"

int caller_main(void) {
    int sum = 0;
    for (int i = 0; i < 1000; i++) {
        extended(1.5L, i);
        sum += last();
    }
    printf("sum %d\n", sum);
    return 0;
}
