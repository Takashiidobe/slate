#include <stdio.h>

#include "arm_gcc_argument_words.h"

int caller_main(void) {
    nine v = {1, 2, 3, 4};
    one w = {.b = 5};
    one x = {.b = 6};
    doubles d = {{1, 2, 3, 4}};
    packed_doubles p = {{5, 6, 7, 8}};
    complex_record c;
    __real__ c.a = 3;
    __imag__ c.a = 4;
    printf("%d\n", after_two(1, 2, v, 9));
    printf("%d\n", after_one(1, w, x, 9));
    printf("%d\n", on_stack(1, 2, 3, 4, 5, v, w, 9));
    printf("%d\n", behind_floats(d, d, 1.0f, 2, v, 9));
    printf("%d\n", stacked_doubles(d, d, 1.0f, p, 9.0f));
    printf("%d\n", complex_argument(1, c, 9));
    c = complex_result(w, 7);
    printf("%d %d\n", (int)__real__ c.a, (int)__imag__ c.a);
    return 0;
}
