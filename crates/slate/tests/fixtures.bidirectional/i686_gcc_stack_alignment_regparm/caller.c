#include <stdio.h>

#include "i686_gcc_stack_alignment_regparm.h"

int caller_main(void) {
    quad_record quad = {3, 4};
    vector_record vector = {{1, 2, 3, 4}};
    aligned_int aligned = {5};
    quad_complex complex;
    __real__ complex = 6;
    __imag__ complex = 7;
    printf("%d\n", quad_argument(1, quad, 9));
    printf("%d\n", vector_argument(1, vector, 9));
    printf("%d\n", complex_argument(1, complex, 9));
    printf("%d\n", aligned_argument(1, aligned, 9));
    printf("%d\n", mixed(1, vector, 2, quad, 3, 4));
    quad = quad_result(2, quad);
    printf("%d %d\n", (int)quad.value, quad.tag);
    printf("%d\n", (int)scalar_result(3, 7));
    __float128 values[3] = {10, 11, 12};
    for (int i = 0; i < 3; i++) {
        printf("%d\n", popped(i, values[i], 5));
        printf("%d\n", popped_record(i, vector, 5));
        printf("%d\n", (int)popped_result(i, values[i]));
    }
    printf("%d\n", vector_argument(2, vector, 8));
    return 0;
}
