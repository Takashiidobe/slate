#include <stdio.h>

#include "stdout_interleave.h"

int announced;

int announce(int value) {
    announced++;
    printf("callee %d\n", value);
    return value;
}

int announce_if(int value) {
    if (printf("callee partial %d", value) > 0) {
        printf("\n");
    }
    return value;
}
