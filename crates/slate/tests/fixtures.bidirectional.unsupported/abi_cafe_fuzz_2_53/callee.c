#include <stdio.h>

#include "abi_cafe_fuzz_2_53.h"

T test0(T x, int tail) {
    printf("callee x.a %.17g\n", (double)(x.a));
    printf("callee tail %lld\n", (long long)(tail));
    T result = {41};
    return result;
}
