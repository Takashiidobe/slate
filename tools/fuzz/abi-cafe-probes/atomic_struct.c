// { dg-additional-options "-std=c11" }
// { dg-skip-if "24-byte atomics need libatomic" { *-apple-darwin } }

#include <stdatomic.h>

void probe(unsigned, unsigned, unsigned);
void layout_value(const char *, unsigned);

struct S3 {
    char a, b, c;
};

struct S8 {
    int a, b;
};

struct S12 {
    int a, b, c;
};

struct S16 {
    long long a, b;
};

struct S24 {
    long long a, b, c;
};

struct W3 {
    char tag;
    _Atomic(struct S3) inner;
};

struct W8 {
    char tag;
    _Atomic(struct S8) inner;
};

struct W12 {
    char tag;
    _Atomic(struct S12) inner;
};

struct W3 roundtrip_w3(struct W3 x, int tail);
struct W8 roundtrip_w8(struct W8 x, int tail);
struct S12 xchg_s12(_Atomic(struct S12) *p, struct S12 val);
struct S24 xchg_s24(_Atomic(struct S24) *p, struct S24 val);

#ifdef ABI_CALLEE
struct W3 roundtrip_w3(struct W3 x, int tail) {
    struct S3 s = atomic_load(&x.inner);
    probe(0, 0, x.tag == 7);
    probe(0, 1, s.a == 1 && s.b == 2 && s.c == 3);
    probe(0, 2, tail == 99);
    struct S3 out_s = {4, 5, 6};
    struct W3 out = {.tag = 9};
    atomic_init(&out.inner, out_s);
    return out;
}

struct W8 roundtrip_w8(struct W8 x, int tail) {
    struct S8 s = atomic_load(&x.inner);
    probe(1, 0, x.tag == 8);
    probe(1, 1, s.a == 11 && s.b == 22);
    probe(1, 2, tail == 88);
    struct S8 out_s = {33, 44};
    struct W8 out = {.tag = 10};
    atomic_init(&out.inner, out_s);
    return out;
}

struct S12 xchg_s12(_Atomic(struct S12) *p, struct S12 val) {
    struct S12 old = atomic_load(p);
    atomic_store(p, val);
    return old;
}

struct S24 xchg_s24(_Atomic(struct S24) *p, struct S24 val) {
    struct S24 old = atomic_load(p);
    atomic_store(p, val);
    return old;
}
#endif

#ifdef ABI_CALLER
void do_test(void) {
    struct S3 s3 = {1, 2, 3};
    struct W3 w3 = {.tag = 7};
    atomic_init(&w3.inner, s3);
    struct W3 r3 = roundtrip_w3(w3, 99);
    struct S3 rs3 = atomic_load(&r3.inner);
    probe(0, 3, r3.tag == 9);
    probe(0, 4, rs3.a == 4 && rs3.b == 5 && rs3.c == 6);

    struct S8 s8 = {11, 22};
    struct W8 w8 = {.tag = 8};
    atomic_init(&w8.inner, s8);
    struct W8 r8 = roundtrip_w8(w8, 88);
    struct S8 rs8 = atomic_load(&r8.inner);
    probe(1, 3, r8.tag == 10);
    probe(1, 4, rs8.a == 33 && rs8.b == 44);

    _Atomic(struct S12) a12;
    struct S12 init12 = {10, 20, 30};
    struct S12 next12 = {40, 50, 60};
    atomic_init(&a12, init12);
    struct S12 old12 = xchg_s12(&a12, next12);
    struct S12 cur12 = atomic_load(&a12);
    probe(2, 0, old12.a == 10 && old12.b == 20 && old12.c == 30);
    probe(2, 1, cur12.a == 40 && cur12.b == 50 && cur12.c == 60);

    _Atomic(struct S24) a24;
    struct S24 init24 = {100, 200, 300};
    struct S24 next24 = {400, 500, 600};
    atomic_init(&a24, init24);
    struct S24 old24 = xchg_s24(&a24, next24);
    struct S24 cur24 = atomic_load(&a24);
    probe(3, 0, old24.a == 100 && old24.b == 200 && old24.c == 300);
    probe(3, 1, cur24.a == 400 && cur24.b == 500 && cur24.c == 600);
}
#endif

#ifdef ABI_LAYOUT
static void check_layout(const char *name, unsigned sz, unsigned al, unsigned st, unsigned pl) {
    layout_value(name, sz);
    layout_value(name, al);
    layout_value(name, st);
    layout_value(name, pl);
}

void do_test(void) {
    {
        _Atomic(struct S3) items[2];
        struct {
            char pad;
            _Atomic(struct S3) item;
        } gap;
        check_layout(
            "Atomic(S3)",
            sizeof(_Atomic(struct S3)),
            _Alignof(_Atomic(struct S3)),
            (unsigned)((char *)&items[1] - (char *)&items[0]),
            (unsigned)((char *)&gap.item - (char *)&gap)
        );
    }
    {
        _Atomic(struct S8) items[2];
        struct {
            char pad;
            _Atomic(struct S8) item;
        } gap;
        check_layout(
            "Atomic(S8)",
            sizeof(_Atomic(struct S8)),
            _Alignof(_Atomic(struct S8)),
            (unsigned)((char *)&items[1] - (char *)&items[0]),
            (unsigned)((char *)&gap.item - (char *)&gap)
        );
    }
    {
        _Atomic(struct S12) items[2];
        struct {
            char pad;
            _Atomic(struct S12) item;
        } gap;
        check_layout(
            "Atomic(S12)",
            sizeof(_Atomic(struct S12)),
            _Alignof(_Atomic(struct S12)),
            (unsigned)((char *)&items[1] - (char *)&items[0]),
            (unsigned)((char *)&gap.item - (char *)&gap)
        );
    }
    {
        _Atomic(struct S16) items[2];
        struct {
            char pad;
            _Atomic(struct S16) item;
        } gap;
        check_layout(
            "Atomic(S16)",
            sizeof(_Atomic(struct S16)),
            _Alignof(_Atomic(struct S16)),
            (unsigned)((char *)&items[1] - (char *)&items[0]),
            (unsigned)((char *)&gap.item - (char *)&gap)
        );
    }
    {
        _Atomic(struct S24) items[2];
        struct {
            char pad;
            _Atomic(struct S24) item;
        } gap;
        check_layout(
            "Atomic(S24)",
            sizeof(_Atomic(struct S24)),
            _Alignof(_Atomic(struct S24)),
            (unsigned)((char *)&items[1] - (char *)&items[0]),
            (unsigned)((char *)&gap.item - (char *)&gap)
        );
    }
    {
        struct W3 items[2];
        struct {
            char pad;
            struct W3 item;
        } gap;
        check_layout(
            "W3",
            sizeof(struct W3),
            _Alignof(struct W3),
            (unsigned)((char *)&items[1] - (char *)&items[0]),
            (unsigned)((char *)&gap.item - (char *)&gap)
        );
        layout_value("offsetof(W3, inner)", (unsigned)((char *)&items[0].inner - (char *)&items[0]));
    }
    {
        struct W8 items[2];
        struct {
            char pad;
            struct W8 item;
        } gap;
        check_layout(
            "W8",
            sizeof(struct W8),
            _Alignof(struct W8),
            (unsigned)((char *)&items[1] - (char *)&items[0]),
            (unsigned)((char *)&gap.item - (char *)&gap)
        );
        layout_value("offsetof(W8, inner)", (unsigned)((char *)&items[0].inner - (char *)&items[0]));
    }
    {
        struct W12 items[2];
        struct {
            char pad;
            struct W12 item;
        } gap;
        check_layout(
            "W12",
            sizeof(struct W12),
            _Alignof(struct W12),
            (unsigned)((char *)&items[1] - (char *)&items[0]),
            (unsigned)((char *)&gap.item - (char *)&gap)
        );
        layout_value("offsetof(W12, inner)", (unsigned)((char *)&items[0].inner - (char *)&items[0]));
    }
}
#endif
