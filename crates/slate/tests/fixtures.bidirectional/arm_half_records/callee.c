#include "half.h"

#define DEFINE(n) \
    struct half##n shift##n(struct half##n x, int delta) { \
        for (int i = 0; i < n; ++i) x.a[i] += delta; \
        return x; \
    }
HALF_RECORDS(DEFINE)

struct pair swap(struct pair x) {
    return (struct pair){x.b, x.a};
}
