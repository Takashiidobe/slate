#include <stdio.h>

#include "i686_vectorcall_register_pads.h"

int caller_main(void) {
    struct one one = {7};
    struct pair pair = {8, 9};
    struct chars chars = {{1, 2, 3}};
    struct wrapped wrapped = {4.0f};
    struct triple triple = {5, 6, 7};
    struct mixed mixed = {3, 4};
    printf("take_int_pair_int %d\n", take_int_pair_int(1, pair, 3));
    printf("take_chars_int_int %d\n", take_chars_int_int(chars, 2, 3));
    printf("take_mixed_int %d\n", take_mixed_int(mixed, 2));
    printf("take_one_pair_int %d\n", take_one_pair_int(one, pair, 3));
    printf("take_int_one_int %d\n", take_int_one_int(1, one, 3));
    return 0;
}
