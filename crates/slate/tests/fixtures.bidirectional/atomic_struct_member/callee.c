#include "atomic_struct_member.h"

struct W3 roundtrip_w3(struct W3 x, int tail) {
    struct S3 s = atomic_load(&x.inner);
    struct S3 out_s = {
        (char)(s.a + x.tag),
        (char)(s.b + tail),
        (char)(s.c + 3),
    };
    struct W3 out = {.tag = (char)(x.tag + 2)};
    atomic_init(&out.inner, out_s);
    return out;
}

struct W8 roundtrip_w8(struct W8 x, int tail) {
    struct S8 s = atomic_load(&x.inner);
    struct S8 out_s = {
        s.a + x.tag,
        s.b + tail,
    };
    struct W8 out = {.tag = (char)(x.tag + 2)};
    atomic_init(&out.inner, out_s);
    return out;
}

struct S12 xchg_s12(_Atomic(struct S12) *p, struct S12 val) {
    struct S12 old = atomic_load(p);
    atomic_store(p, val);
    return old;
}
