#include <stdio.h>

#include "atomic_struct_member.h"

int caller_main(void) {
    struct S3 s3 = {1, 2, 3};
    struct W3 w3 = {.tag = 7};
    atomic_init(&w3.inner, s3);
    struct W3 r3 = roundtrip_w3(w3, 5);
    struct S3 rs3 = atomic_load(&r3.inner);
    printf("w3 %d %d %d %d\n", r3.tag, rs3.a, rs3.b, rs3.c);

    struct S8 s8 = {11, 22};
    struct W8 w8 = {.tag = 8};
    atomic_init(&w8.inner, s8);
    struct W8 r8 = roundtrip_w8(w8, 88);
    struct S8 rs8 = atomic_load(&r8.inner);
    printf("w8 %d %d %d\n", r8.tag, rs8.a, rs8.b);

    _Atomic(struct S12) a12;
    struct S12 init12 = {10, 20, 30};
    struct S12 next12 = {40, 50, 60};
    atomic_init(&a12, init12);
    struct S12 old12 = xchg_s12(&a12, next12);
    struct S12 cur12 = atomic_load(&a12);
    printf("s12 %d %d %d / %d %d %d\n",
           old12.a, old12.b, old12.c, cur12.a, cur12.b, cur12.c);

    return 0;
}
