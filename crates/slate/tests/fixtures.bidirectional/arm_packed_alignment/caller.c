#include <stdio.h>

#include "arm_packed_alignment.h"

int caller_main(void) {
    printf("%d\n", (int)take_empty_float(1, 2, (empty_float){.value = 7}, 9).value);
    printf("%d\n", one_empty_float(1, (empty_float){.value = 7}, 9));
    printf("%d\n", (int)take_empty_float_soft(1, 2, (empty_float){.value = 7}, 9).value);
    printf("%d\n", one_empty_float_soft(1, (empty_float){.value = 7}, 9));
    printf("%d\n", (int)take_raised(1, 2, (raised){.value = 7}, 9).value);
    printf("%d\n", one_raised(1, (raised){.value = 7}, 9));
    printf("%d\n", (int)take_raised_soft(1, 2, (raised){.value = 7}, 9).value);
    printf("%d\n", one_raised_soft(1, (raised){.value = 7}, 9));
    printf("%d\n", (int)take_plain(1, 2, (plain){.value = 7}, 9).value);
    printf("%d\n", one_plain(1, (plain){.value = 7}, 9));
    printf("%d\n", (int)take_plain_soft(1, 2, (plain){.value = 7}, 9).value);
    printf("%d\n", one_plain_soft(1, (plain){.value = 7}, 9));
    printf("%d\n", (int)take_wide(1, 2, (wide){.value = 7}, 9).value);
    printf("%d\n", one_wide(1, (wide){.value = 7}, 9));
    printf("%d\n", (int)take_wide_soft(1, 2, (wide){.value = 7}, 9).value);
    printf("%d\n", one_wide_soft(1, (wide){.value = 7}, 9));
    return 0;
}
