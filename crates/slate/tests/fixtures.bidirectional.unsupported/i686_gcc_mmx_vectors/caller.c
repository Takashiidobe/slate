#include <stdio.h>

#include "i686_gcc_mmx_vectors.h"

int caller_main(void) {
    pair result = scale((pair){1.5f, 2.5f}, 2);
    float values[2] = {result[0], result[1]};
    __builtin_ia32_emms();
    printf("%.1f %.1f\n", values[0], values[1]);
    return 0;
}
