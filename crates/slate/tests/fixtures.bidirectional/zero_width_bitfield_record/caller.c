#include <stdio.h>

#include "zero_width_bitfield_record.h"

int caller_main(void) {
    struct Outer items[2] = {0};
    struct Plain plain = swap((struct Plain){1, 2});
    items[1] = (struct Outer){1, {2, 3}, plain, {.a = 4}, 5};
    printf("%d %d\n", plain.a, plain.b);
    printf("%d\n", sum(items[1]));
    printf("%d %d\n", outer_size(), (int)((char *)&items[1] - (char *)&items[0]));
    printf("%d %d %d\n", (int)sizeof(struct Packed), (int)sizeof(struct Plain),
           (int)sizeof(union Tail));
    return 0;
}
