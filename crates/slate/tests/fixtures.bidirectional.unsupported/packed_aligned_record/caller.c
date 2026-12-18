#include <stdio.h>

#include "packed_aligned_record.h"

int caller_main(void) {
    struct packed2 value = {21, 22};
    struct packed2 result = echo(value, 99);
    printf("caller %d %d\n", result.a, result.b);
    return 0;
}
