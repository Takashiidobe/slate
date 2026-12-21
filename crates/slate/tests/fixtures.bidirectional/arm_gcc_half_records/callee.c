#include "half.h"

Pair reverse(Pair x) { return (Pair){x.y, x.x}; }
Triple three(void) { return (Triple){{1, 2, 3}}; }
Four four(void) { return (Four){{4, 5, 6, 7}}; }

int spill(Four a, Four b, Four c, Four d, Four e, Triple f, Pair g) {
    return d.a[3] + e.a[1] + e.a[3] + f.a[1] + f.a[2] + g.x + g.y;
}

int partial(Four a, Four b, Four c, Pair d, Four e, Pair f) {
    return d.y + e.a[1] + e.a[3] + f.x + f.y;
}
