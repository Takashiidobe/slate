#include <stdio.h>
#include "half.h"

int caller_main(void) {
    Pair p = {8, 9};
    Triple t = {{10, 11, 12}};
    Four v = {{1, 2, 3, 4}};
    Pair r = reverse(p);
    Triple s = three();
    Four q = four();
    printf("%d %d %d %d %d %d %d %d %d\n", (int)r.x, (int)r.y,
           (int)s.a[0], (int)s.a[1], (int)s.a[2],
           (int)q.a[0], (int)q.a[1], (int)q.a[2], (int)q.a[3]);
    printf("%d %d\n", spill(v, v, v, v, v, t, p), partial(v, v, v, p, v, p));
    int (*fp)(Four, Four, Four, Pair, Four, Pair) = partial;
    Pair (*swap)(Pair) = reverse;
    Pair indirect = swap(p);
    printf("%d %d %d\n", fp(v, v, v, p, v, p),
           (int)indirect.x, (int)indirect.y);
    return 0;
}
