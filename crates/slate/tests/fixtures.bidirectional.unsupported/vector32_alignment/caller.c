#include <stdio.h>

#include "vector32_alignment.h"

int caller_main(void) {
    struct Gap items[2] = {{1, {1, 2, 3, 4}, 2}, {3, {5, 6, 7, 8}, 4}};
    printf("%d\n", (int)total(items));
    printf("%d %d\n", (int)sizeof(struct Gap), (int)((char *)&items[0].value - (char *)&items[0]));
    return 0;
}
