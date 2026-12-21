#include <stdio.h>

#include "atomic_struct_array.h"

int caller_main(void) {
    _Atomic(struct S3) a[2];
    _Atomic(struct S12) b[2];
    struct Elements e;
    struct {
        char pad;
        _Atomic(struct S3) item;
    } gap3;
    struct {
        char pad;
        _Atomic(struct S12) item;
    } gap12;

    long s3_stride = (char *)&a[1] - (char *)&a[0];
    long s12_stride = (char *)&b[1] - (char *)&b[0];
    long g3_stride = (char *)&ga[1] - (char *)&ga[0];
    long p3 = (char *)&gap3.item - (char *)&gap3;
    long p12 = (char *)&gap12.item - (char *)&gap12;

    printf("local %ld %ld %ld %ld %ld\n", s3_stride, s12_stride, g3_stride, p3, p12);
    printf("step %ld\n", step_s3(a, a));
    printf("elem %ld\n", elements_offsets(&e));

    struct S3 v0 = {1, 2, 3};
    struct S3 v1 = {4, 5, 6};
    store_s3_at(a, 0, v0);
    store_s3_at(a, 1, v1);
    struct S3 r0 = load_s3_at(a, 0);
    struct S3 r1 = load_s3_at(a, 1);
    printf("vals %d %d %d / %d %d %d\n", r0.a, r0.b, r0.c, r1.a, r1.b, r1.c);
    return 0;
}
