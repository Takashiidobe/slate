#include <stdio.h>

#include "i686_vectorcall_registers.h"

int caller_main(void) {
    struct one one = {7};
    struct pair pair = {8, 9};
    struct chars chars = {{1, 2, 3}};
    struct wrapped wrapped = {4.0f};
    struct triple triple = {5, 6, 7};
    struct mixed mixed = {3, 4};
    printf("take_int_int %d\n", take_int_int(1, 2));
    printf("take_int_int_int %d\n", take_int_int_int(1, 2, 3));
    printf("take_wide_int %d\n", take_wide_int(0x700000001LL, 2));
    printf("take_int_wide_int %d\n", take_int_wide_int(1, 0x700000002LL, 3));
    printf("take_wide_int_int %d\n", take_wide_int_int(0x700000001LL, 2, 3));
    printf("take_wide_wide_int %d\n", take_wide_wide_int(0x700000001LL, 0x700000002LL, 3));
    printf("take_chars_int %d\n", take_chars_int(chars, 2));
    printf("take_int_chars %d\n", take_int_chars(1, chars));
    printf("take_int_pair %d\n", take_int_pair(1, pair));
    printf("take_int_int_pair %d\n", take_int_int_pair(1, 2, pair));
    printf("take_double_int %d\n", take_double_int(1.0, 2));
    printf("take_wide_double_int %d\n", take_wide_double_int(0x700000001LL, 2.0, 3));
    printf("take_double_int_int %d\n", take_double_int_int(1.0, 2, 3));
    printf("take_one_int %d\n", take_one_int(one, 2));
    printf("take_one_int_int %d\n", take_one_int_int(one, 2, 3));
    printf("take_one_wide %d\n", take_one_wide(one, 0x700000002LL));
    return 0;
}
