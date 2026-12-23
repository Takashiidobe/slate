#include <stdio.h>

#include "packed_aligned_record.h"

int caller_main(void) {
    struct packed2 value = {21, 22};
    struct packed2 result = echo(value, 99);
    printf("caller %d %d\n", result.a, result.b);

    struct packed_raised raised = {23, {24}};
    raised = echo_raised(raised, 98);
    printf("caller raised %d %d\n", raised.a, raised.b.x);

    struct packed_float floats = {2.5f, 2.25};
    struct packed_float (*volatile indirect)(struct packed_float, int) = echo_float;
    floats = indirect(floats, 97);
    printf("caller float %g %g\n", floats.a, floats.b);

    struct packed_nested nested = {27, {28, 29}};
    nested = echo_nested(nested, 96);
    printf("caller nested %d %d %d\n", nested.a, nested.b.a, nested.b.b);

    struct packed_natural natural = {3.5f, 3.25f};
    natural = echo_natural(natural, 95);
    printf("caller natural %g %g\n", natural.a, natural.b);
    return 0;
}
