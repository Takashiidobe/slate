#include "empty.h"

static int seen;

int last(void) {
    return seen;
}

struct empty extended(long double x, int n) {
    seen = (int)(x * 2) + n;
    return (struct empty){};
}
