#include <stdio.h>

#include "abi_cafe_fuzz_2_69.h"

int caller_main(void) {
    T x = {21, 22};
    T y = test0(x, 99);
    printf("caller y.a %lld\n", (long long)(y.a));
    printf("caller y.b %lld\n", (long long)(y.b));
    return 0;
}
