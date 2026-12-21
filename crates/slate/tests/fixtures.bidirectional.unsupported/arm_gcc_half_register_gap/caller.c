#include <stdio.h>
#include "half.h"

int caller_main(void) {
    Doubles b = {{1, 2, 3, 4}};
    Triple t = {{10, 11, 12}};
    Four v = {{1, 2, 3, 4}};
    printf("%d\n", holes(1, b, t, v));
    return 0;
}
