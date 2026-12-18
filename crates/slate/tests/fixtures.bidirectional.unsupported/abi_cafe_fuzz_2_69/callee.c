#include <stdio.h>

#include "abi_cafe_fuzz_2_69.h"

T test0(T x, int tail) {
    printf("callee x.a %lld\n", (long long)(x.a));
    printf("callee x.b %lld\n", (long long)(x.b));
    printf("callee tail %lld\n", (long long)(tail));
    T result = {41, 42};
    return result;
}
