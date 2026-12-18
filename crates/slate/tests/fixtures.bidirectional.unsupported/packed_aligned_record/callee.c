#include <stdio.h>

#include "packed_aligned_record.h"

struct packed2 echo(struct packed2 value, int tail) {
    printf("callee %d %d %d\n", value.a, value.b, tail);
    struct packed2 result = {41, 42};
    return result;
}
