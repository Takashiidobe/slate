#include <stdio.h>

#include "stderr_interleave.h"

static char buffer[512];

void buffer_stderr(void) {
    setvbuf(stderr, buffer, _IOFBF, sizeof buffer);
}

int report(int value) {
    fprintf(stderr, "callee %d\n", value);
    return value + 1;
}
