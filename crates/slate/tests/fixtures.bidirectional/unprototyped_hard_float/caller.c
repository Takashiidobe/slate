#include <stdio.h>
#include "values.h"

float single();
double scale();
struct values make_values();

int caller_main(void) {
    struct values v = make_values();
    printf("%.1f %.1f %.1f %.1f %.1f %.1f\n", single(), scale(1.5f, (short)3),
           v.data[0], v.data[1], v.data[2], v.data[3]);
    return 0;
}
