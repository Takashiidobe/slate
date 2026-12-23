#include <stdio.h>

#include "ms_abi_empty_record.h"

static int seen;

static MS struct empty record(long first, struct empty value, int tail) {
    seen += (int)first * 3 + tail;
    return value;
}

int caller_main(void) {
    struct empty value;
    struct no_elements elements;
    union nothing nothing;
    for (int i = 0; i < 100; i++) {
        value = plain(i, value, 2);
        elements = array(3, elements, 4.5);
        nothing = none(5, nothing, i, 7, 8);
    }
    printf("total %d\n", total());
    step volatile indirect = plain;
    indirect(9, value, 10);
    printf("indirect %d\n", total());
    printf("drive %d\n", drive(record));
    printf("seen %d\n", seen);
    return 0;
}
