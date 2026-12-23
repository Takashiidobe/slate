#include <stdio.h>

#include "arm_neon_records.h"

static float visited(float lead, two_quads value, float tail) {
    return lead + value.a[1] * 10 + value.b[2] * 100 + tail * 1000;
}

int caller_main(void) {
    two_quads quads = make_quads(1);
    three_pairs pairs = make_pairs(1);
    mixed both = {{1, 2, 3, 4}, 5};
    printf("%.0f\n", take_quads(1, quads, 2));
    printf("%.0f\n", take_pairs(1, pairs, 2));
    printf("%d\n", take_mixed(1, both, 2));
    printf("%.0f\n", exhausted(quads, quads, quads, 9));
    printf("%.0f\n", visit(visited, quads));
    return 0;
}
