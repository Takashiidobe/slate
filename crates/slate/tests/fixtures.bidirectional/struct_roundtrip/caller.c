#include <stdio.h>

#include "struct_roundtrip.h"

static struct hfa twice(struct hfa value) {
    struct hfa result = {value.a * 2, value.b * 2, value.c * 2};
    return result;
}

int caller_main(void) {
    struct mixed m = {1.5, 7};
    struct mixed scaled = scale(m, 1, 2, 3, 4, 5, 6, 99);
    printf("scaled %.1f %d\n", scaled.a, scaled.b);
    struct hfa h = {1, 2, 3};
    struct hfa applied = apply(twice, h);
    printf("applied %.1f %.1f %.1f\n", applied.a, applied.b, applied.c);
    return 0;
}
