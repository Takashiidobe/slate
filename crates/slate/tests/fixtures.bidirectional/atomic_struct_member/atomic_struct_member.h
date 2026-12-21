#pragma once

#include <stdatomic.h>

struct S3 {
    char a, b, c;
};

struct S8 {
    int a, b;
};

struct S12 {
    int a, b, c;
};

struct W3 {
    char tag;
    _Atomic(struct S3) inner;
};

struct W8 {
    char tag;
    _Atomic(struct S8) inner;
};

struct W3 roundtrip_w3(struct W3 x, int tail);
struct W8 roundtrip_w8(struct W8 x, int tail);
struct S12 xchg_s12(_Atomic(struct S12) *p, struct S12 val);
