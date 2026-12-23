#include "long_double_layout_flag.h"

int is_one(double value) {
    return value == 1;
}

float halve(float value) {
    return value / 2 + 0.25f;
}

long double scale(int by, long double value) {
    return value * by;
}

long double sum(struct tagged *values, int count) {
    long double total = 0;
    for (int i = 0; i < count; i++) {
        total += values[i].value * values[i].tag;
    }
    return total;
}
