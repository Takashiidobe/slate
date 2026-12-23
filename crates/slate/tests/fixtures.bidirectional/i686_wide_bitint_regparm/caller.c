#include <stdio.h>

#include "i686_wide_bitint_regparm.h"

static int visited(int lead, wide value, int tail) { return lead + (int)value * 10 + tail * 1000; }

int caller_main(void) {
    wide value = 7;
    printf("%d\n", take_wide(value, 9));
    printf("%d\n", take_wide(-3, 9));
    printf("%d\n", take_mixed(1, (wider)5 << 190, 3, -4, 6));
    printf("%d\n", (int)(make_wide(3, (wide)1 << 60) >> 1));
    printf("%d %d\n", modify(value), (int)value);
    printf("%d\n", visit(visited, value));
    printf("%d\n", pick()(1, value, 2));
    for (int i = 0; i < 3; i++) {
        printf("%d\n", take_wide(value + i, take_wide(i, 1)));
    }
    return 0;
}
