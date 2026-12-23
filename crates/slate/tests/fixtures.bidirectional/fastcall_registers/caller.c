#include <stdio.h>

#include "fastcall_registers.h"

static int FASTCALL local(long long a, int b, int c) {
    return (int)a + b * 10 + c * 100;
}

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
    printf("take_int_wide %d\n", take_int_wide(1, 0x700000002LL));
    printf("take_int_wide_int %d\n", take_int_wide_int(1, 0x700000002LL, 3));
    printf("take_wide_int_int %d\n", take_wide_int_int(0x700000001LL, 2, 3));
    printf("take_wide_wide_int %d\n", take_wide_wide_int(0x700000001LL, 0x700000002LL, 3));
    printf("take_one_int %d\n", take_one_int(one, 2));
    printf("take_one_int_int %d\n", take_one_int_int(one, 2, 3));
    printf("take_int_one_int %d\n", take_int_one_int(1, one, 3));
    printf("take_one_one_int %d\n", take_one_one_int(one, one, 3));
    printf("take_short_one %d\n", take_short_one(1, one));
    printf("take_pair_int %d\n", take_pair_int(pair, 2));
    printf("take_int_pair_int %d\n", take_int_pair_int(1, pair, 3));
    printf("take_int_pair_int_int %d\n", take_int_pair_int_int(1, pair, 3, 4));
    printf("take_wrapped_int %d\n", take_wrapped_int(wrapped, 2));
    printf("take_int_wrapped_int %d\n", take_int_wrapped_int(1, wrapped, 3));
    printf("take_wrapped_int_int %d\n", take_wrapped_int_int(wrapped, 2, 3));
    printf("take_double_int %d\n", take_double_int(1.0, 2));
    printf("take_double_int_int %d\n", take_double_int_int(1.0, 2, 3));
    printf("take_float_wide_int %d\n", take_float_wide_int(1.0f, 0x700000002LL, 3));
    printf("take_chars_int %d\n", take_chars_int(chars, 2));
    printf("take_chars_int_int %d\n", take_chars_int_int(chars, 2, 3));
    printf("take_triple_int %d\n", take_triple_int(triple, 2));
    printf("take_int_triple_int %d\n", take_int_triple_int(1, triple, 3));
    printf("take_mixed_int %d\n", take_mixed_int(mixed, 2));
    printf("take_mixed_int_int %d\n", take_mixed_int_int(mixed, 2, 3));
#ifndef _MSC_VER
    printf("take_complex_int %d\n", take_complex_int(2.0f + 3.0fi, 2));
    printf("take_complex_int_int %d\n", take_complex_int_int(2.0f + 3.0fi, 2, 3));
    printf("take_int_complex_int %d\n", take_int_complex_int(1, 2.0f + 3.0fi, 3));
#endif
#ifndef _MSC_VER
    struct triple made = make_triple(1, 2, 3);
    printf("make_triple %d %d %d\n", made.a, made.b, made.c);
    made = make_triple_wide(0x400000005LL, 6);
    printf("make_triple_wide %d %d %d\n", made.a, made.b, made.c);
#endif
    printf("apply %d\n", apply(local, 1));
    return 0;
}
