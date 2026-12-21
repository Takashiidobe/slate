#include "values.h"

float single(void) {
    return 2.5f;
}

double scale(double x, int n) {
    return x * n;
}

struct values make_values(void) {
    struct values v = {{1, 2, 3, 4}};
    return v;
}
