#include <stdatomic.h>

struct S3 {
    char a, b, c;
};

struct S12 {
    int a, b, c;
};

struct Elements {
    _Atomic(struct S3) values[3];
};

extern _Atomic(struct S3) ga[2];

long step_s3(_Atomic(struct S3) *p, _Atomic(struct S3) *base);
long elements_offsets(struct Elements *e);
void store_s3_at(_Atomic(struct S3) *base, int index, struct S3 v);
struct S3 load_s3_at(_Atomic(struct S3) *base, int index);
