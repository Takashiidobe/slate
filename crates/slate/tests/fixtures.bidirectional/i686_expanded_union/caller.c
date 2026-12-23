#include <stdio.h>

#include "i686_expanded_union.h"

static union wide local(int head, union wide value, int tail) {
    value.a = value.a * head + tail;
    return value;
}

int caller_main(void) {
    union wide wide = echo_wide(1, (union wide){2.5}, 3);
    printf("caller wide %.2f\n", wide.a);
    step volatile indirect = echo_wide;
    printf("caller indirect %.2f\n", indirect(4, wide, 5).a);
    printf("caller apply %d %d\n", apply(local, 6), apply(echo_wide, 7));

    union narrow narrow = echo_narrow((union narrow){8}, 9);
    printf("caller narrow %ld\n", narrow.a);

    union paired paired;
    __real__ paired.b = 1.25f;
    __imag__ paired.b = 2.25f;
    paired = echo_paired(paired, 10);
    printf("caller paired %.2f %.2f\n", __real__ paired.b, __imag__ paired.b);

    union plain plain = {.b = 3.5f};
    printf("caller plain %.2f\n", echo_plain(plain, 11).b);

    _Complex float cf;
    __real__ cf = 1.5f;
    __imag__ cf = 2.5f;
    _Complex float (*volatile through)(_Complex float, int) = complex_float;
    cf = through(complex_float(cf, 1), 2);
    printf("caller float %.2f %.2f\n", __real__ cf, __imag__ cf);

    _Complex int ci;
    __real__ ci = 3;
    __imag__ ci = 4;
    ci = complex_int(ci, 3);
    printf("caller int %d %d\n", __real__ ci, __imag__ ci);

    _Complex short cs;
    __real__ cs = 5;
    __imag__ cs = 6;
    cs = complex_short(cs, 4);
    printf("caller short %d %d\n", __real__ cs, __imag__ cs);

    _Complex char cc;
    __real__ cc = 7;
    __imag__ cc = 8;
    cc = complex_char(cc, 5);
    printf("caller char %d %d\n", __real__ cc, __imag__ cc);

    _Complex double cd;
    __real__ cd = 9.5;
    __imag__ cd = 10.5;
    cd = complex_double(cd, 6);
    printf("caller double %.2f %.2f\n", __real__ cd, __imag__ cd);
    return 0;
}
