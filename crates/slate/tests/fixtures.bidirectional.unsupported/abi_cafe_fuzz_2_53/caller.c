#include <stdio.h>

#include "abi_cafe_fuzz_2_53.h"

int caller_main(void) {
    T x = {21};
    T y = test0(x, 99);
    printf("caller y.a %.17g\n", (double)(y.a));
    return 0;
}
