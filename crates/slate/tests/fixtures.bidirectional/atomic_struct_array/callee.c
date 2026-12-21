#include "atomic_struct_array.h"

_Atomic(struct S3) ga[2];

long step_s3(_Atomic(struct S3) *p, _Atomic(struct S3) *base) {
    _Atomic(struct S3) *next = p + 1;
    long bytes = (char *)next - (char *)base;
    long elems = next - base;
    return bytes * 100 + elems;
}

long elements_offsets(struct Elements *e) {
    long d1 = (char *)&e->values[1] - (char *)&e->values[0];
    long d2 = (char *)&e->values[2] - (char *)&e->values[0];
    return d1 * 100 + d2;
}

void store_s3_at(_Atomic(struct S3) *base, int index, struct S3 v) {
    atomic_store(base + index, v);
}

struct S3 load_s3_at(_Atomic(struct S3) *base, int index) {
    return atomic_load(base + index);
}
