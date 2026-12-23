#include <stdio.h>

#include "stdout_interleave.h"

int caller_main(void) {
    int value = announce(1);
    printf("caller %d\n", value);
    if (announce(2)) {
        printf("condition\n");
    }
    printf("argument %d\n", announce(3) + 1);
    int (*volatile indirect)(int) = announce_if;
    indirect(4);
    printf("indirect");
    announce(5);
    printf("last %d\n", announced);
    return 0;
}
