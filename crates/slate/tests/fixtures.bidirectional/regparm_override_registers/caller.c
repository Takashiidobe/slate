#include <stdio.h>

#include "regparm_override_registers.h"

static int REGPARM1 local(long long a, int b, int c) {
    return (int)a + b * 10 + c * 100;
}

int caller_main(void) {
    struct one one = {7};
    struct pair pair = {8, 9};
    struct chars chars = {{1, 2, 3}};
    struct wrapped wrapped = {4.0f};
    struct triple triple = {5, 6, 7};
    struct mixed mixed = {3, 4};
    printf("take_int_int_regparm0 %d\n", take_int_int_regparm0(1, 2));
    printf("take_int_int_int_int_regparm0 %d\n", take_int_int_int_int_regparm0(1, 2, 3, 4));
    printf("take_wide_int_regparm0 %d\n", take_wide_int_regparm0(0x700000001LL, 2));
    printf("take_int_wide_int_regparm0 %d\n", take_int_wide_int_regparm0(1, 0x700000002LL, 3));
    printf("take_one_int_regparm0 %d\n", take_one_int_regparm0(one, 2));
    printf("take_int_pair_int_regparm0 %d\n", take_int_pair_int_regparm0(1, pair, 3));
    printf("take_int_pair_int_int_regparm0 %d\n", take_int_pair_int_int_regparm0(1, pair, 3, 4));
    printf("take_pair_int_regparm0 %d\n", take_pair_int_regparm0(pair, 2));
    printf("take_double_int_regparm0 %d\n", take_double_int_regparm0(1.0, 2));
    printf("take_wrapped_int_int_regparm0 %d\n", take_wrapped_int_int_regparm0(wrapped, 2, 3));
    printf("take_triple_int_regparm0 %d\n", take_triple_int_regparm0(triple, 2));
    printf("take_int_triple_int_regparm0 %d\n", take_int_triple_int_regparm0(1, triple, 3));
    printf("take_int_int_regparm1 %d\n", take_int_int_regparm1(1, 2));
    printf("take_int_int_int_int_regparm1 %d\n", take_int_int_int_int_regparm1(1, 2, 3, 4));
    printf("take_wide_int_regparm1 %d\n", take_wide_int_regparm1(0x700000001LL, 2));
    printf("take_int_wide_int_regparm1 %d\n", take_int_wide_int_regparm1(1, 0x700000002LL, 3));
    printf("take_one_int_regparm1 %d\n", take_one_int_regparm1(one, 2));
    printf("take_int_pair_int_regparm1 %d\n", take_int_pair_int_regparm1(1, pair, 3));
    printf("take_int_pair_int_int_regparm1 %d\n", take_int_pair_int_int_regparm1(1, pair, 3, 4));
    printf("take_pair_int_regparm1 %d\n", take_pair_int_regparm1(pair, 2));
    printf("take_double_int_regparm1 %d\n", take_double_int_regparm1(1.0, 2));
    printf("take_wrapped_int_int_regparm1 %d\n", take_wrapped_int_int_regparm1(wrapped, 2, 3));
    printf("take_triple_int_regparm1 %d\n", take_triple_int_regparm1(triple, 2));
    printf("take_int_triple_int_regparm1 %d\n", take_int_triple_int_regparm1(1, triple, 3));
    printf("take_int_int_regparm2 %d\n", take_int_int_regparm2(1, 2));
    printf("take_int_int_int_int_regparm2 %d\n", take_int_int_int_int_regparm2(1, 2, 3, 4));
    printf("take_wide_int_regparm2 %d\n", take_wide_int_regparm2(0x700000001LL, 2));
    printf("take_int_wide_int_regparm2 %d\n", take_int_wide_int_regparm2(1, 0x700000002LL, 3));
    printf("take_one_int_regparm2 %d\n", take_one_int_regparm2(one, 2));
    printf("take_int_pair_int_regparm2 %d\n", take_int_pair_int_regparm2(1, pair, 3));
    printf("take_int_pair_int_int_regparm2 %d\n", take_int_pair_int_int_regparm2(1, pair, 3, 4));
    printf("take_pair_int_regparm2 %d\n", take_pair_int_regparm2(pair, 2));
    printf("take_double_int_regparm2 %d\n", take_double_int_regparm2(1.0, 2));
    printf("take_wrapped_int_int_regparm2 %d\n", take_wrapped_int_int_regparm2(wrapped, 2, 3));
    printf("take_triple_int_regparm2 %d\n", take_triple_int_regparm2(triple, 2));
    printf("take_int_triple_int_regparm2 %d\n", take_int_triple_int_regparm2(1, triple, 3));
    printf("take_int_int_stdcall1 %d\n", take_int_int_stdcall1(1, 2));
    printf("take_int_int_int_int_stdcall1 %d\n", take_int_int_int_int_stdcall1(1, 2, 3, 4));
    printf("take_wide_int_stdcall1 %d\n", take_wide_int_stdcall1(0x700000001LL, 2));
    printf("take_int_wide_int_stdcall1 %d\n", take_int_wide_int_stdcall1(1, 0x700000002LL, 3));
    printf("take_one_int_stdcall1 %d\n", take_one_int_stdcall1(one, 2));
    printf("take_int_pair_int_stdcall1 %d\n", take_int_pair_int_stdcall1(1, pair, 3));
    printf("take_int_pair_int_int_stdcall1 %d\n", take_int_pair_int_int_stdcall1(1, pair, 3, 4));
    printf("take_pair_int_stdcall1 %d\n", take_pair_int_stdcall1(pair, 2));
    printf("take_double_int_stdcall1 %d\n", take_double_int_stdcall1(1.0, 2));
    printf("take_wrapped_int_int_stdcall1 %d\n", take_wrapped_int_int_stdcall1(wrapped, 2, 3));
    printf("take_triple_int_stdcall1 %d\n", take_triple_int_stdcall1(triple, 2));
    printf("take_int_triple_int_stdcall1 %d\n", take_int_triple_int_stdcall1(1, triple, 3));
    printf("take_complex_int_regparm0 %d\n", take_complex_int_regparm0(2.0f + 3.0fi, 2));
    printf("take_complex_int_regparm1 %d\n", take_complex_int_regparm1(2.0f + 3.0fi, 2));
    printf("take_complex_int_regparm2 %d\n", take_complex_int_regparm2(2.0f + 3.0fi, 2));
    printf("take_complex_int_stdcall1 %d\n", take_complex_int_stdcall1(2.0f + 3.0fi, 2));
    struct triple made = make_triple(1, 2, 3);
    printf("make_triple %d %d %d\n", made.a, made.b, made.c);
    made = make_triple_wide(0x400000005LL, 6);
    printf("make_triple_wide %d %d %d\n", made.a, made.b, made.c);
    printf("apply %d\n", apply(local, 1));
    return 0;
}
