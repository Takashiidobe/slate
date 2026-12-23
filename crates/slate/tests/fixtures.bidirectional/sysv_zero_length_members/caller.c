#include <stdio.h>

#include "sysv_zero_length_members.h"

int caller_main(void) {
    printf("int_between %d\n", take_int_between(1, make_int_between(2), 4, 5));
    printf("int_after %d\n", take_int_after(1, make_int_after(2), 4, 5));
    printf("mixed_words %d\n", take_mixed_words(1, make_mixed_words(2), 4, 5));
    printf("wide_rows %d\n", take_wide_rows(1, make_wide_rows(2), 4, 5));
    printf("nested %d\n", take_nested(1, make_nested(2), 4, 5));
    printf("same_class %d\n", take_same_class(1, make_same_class(2), 4, 5));
    printf("packed_float %d\n", take_packed_float(1, make_packed_float(2), 4, 5));
    printf("packed_long %d\n", take_packed_long(1, make_packed_long(2), 4, 5));
    return 0;
}
