#include <stdio.h>

#include "i686_wide_vector.h"

int caller_main(void) {
    printf("%.1f\n", last((wide){1, 2, 3, 4}, 5));
    return 0;
}
