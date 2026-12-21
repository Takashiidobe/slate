#include <stdio.h>
#include "half.h"

int caller_main(void) {
    struct pair p = swap((struct pair){1, 2});
    printf("%d %d\n", (int)p.a, (int)p.b);
#define CHECK(n) do { \
    struct half##n x; \
    for (int i = 0; i < n; ++i) x.a[i] = i + 1; \
    struct half##n y = shift##n(x, 7); \
    for (int i = 0; i < n; ++i) \
        if (y.a[i] != i + 8) return n; \
} while (0);
    HALF_RECORDS(CHECK)
    return 0;
}
