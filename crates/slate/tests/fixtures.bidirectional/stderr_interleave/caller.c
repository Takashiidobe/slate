#include <stdio.h>

#include "stderr_interleave.h"

int caller_main(void) {
    fprintf(stderr, "caller %d\n", 0);
    buffer_stderr();
    report(1);
    fprintf(stderr, "caller %d\n", 2);
    report(3);
    fprintf(stderr, "caller %d after callee\n", report(4));
    fputs("caller done\n", stderr);
    printf("done %d\n", 5);
    return 0;
}
