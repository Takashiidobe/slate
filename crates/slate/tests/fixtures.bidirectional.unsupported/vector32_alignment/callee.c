#include "vector32_alignment.h"

double total(const struct Gap *items) {
    double sum = 0;
    for (int i = 0; i < 2; ++i) {
        Vec value = items[i].value;
        for (int lane = 0; lane < 4; ++lane)
            sum += value[lane] * (i + 1) + items[i].end;
    }
    return sum;
}
