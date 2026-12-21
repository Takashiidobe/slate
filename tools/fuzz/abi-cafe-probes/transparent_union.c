#include <stdint.h>

typedef union __attribute__((transparent_union)) {
    intptr_t i;
    int *p;
    const char *s;
} ValTU;

typedef union __attribute__((transparent_union)) {
    int *ip;
    const char *cp;
    void *vp;
} PtrTU;

void probe(unsigned, unsigned, unsigned);
void layout_value(const char *, unsigned);

intptr_t take_val_tu(int a, ValTU u, int tail);
intptr_t take_ptr_tu(long i0, long i1, long i2, long i3, long i4, PtrTU u, int tail);

#ifdef ABI_CALLEE
intptr_t take_val_tu(int a, ValTU u, int tail) {
    probe(0, 0, a == 7);
    probe(0, 1, tail == 99);
    return u.i;
}

intptr_t take_ptr_tu(long i0, long i1, long i2, long i3, long i4, PtrTU u, int tail) {
    probe(1, 0, i0 == 1 && i4 == 5);
    probe(1, 1, tail == 88);
    return (intptr_t)u.vp;
}
#endif

#ifdef ABI_CALLER
void do_test(void) {
    int x = 123;
    const char *msg = "abc";
    ValTU u = {.i = 42};
    probe(0, 2, take_val_tu(7, u, 99) == 42);
    probe(0, 3, take_val_tu(7, (intptr_t)0x1234, 99) == 0x1234);
    probe(0, 4, take_val_tu(7, &x, 99) == (intptr_t)&x);
    probe(0, 5, take_val_tu(7, msg, 99) == (intptr_t)msg);

    PtrTU pu = {.vp = &x};
    probe(1, 2, take_ptr_tu(1, 2, 3, 4, 5, pu, 88) == (intptr_t)&x);
    probe(1, 3, take_ptr_tu(1, 2, 3, 4, 5, &x, 88) == (intptr_t)&x);
    probe(1, 4, take_ptr_tu(1, 2, 3, 4, 5, msg, 88) == (intptr_t)msg);
    probe(1, 5, take_ptr_tu(1, 2, 3, 4, 5, (void *)&x, 88) == (intptr_t)&x);
}
#endif

#ifdef ABI_LAYOUT
void do_test(void) {
    struct {
        char pad;
        ValTU item;
    } gap_v;
    struct {
        char pad;
        PtrTU item;
    } gap_p;
    layout_value("sizeof(ValTU)", sizeof(ValTU));
    layout_value("alignof(ValTU)", _Alignof(ValTU));
    layout_value("placement(ValTU)", (unsigned)((char *)&gap_v.item - (char *)&gap_v));
    layout_value("sizeof(PtrTU)", sizeof(PtrTU));
    layout_value("alignof(PtrTU)", _Alignof(PtrTU));
    layout_value("placement(PtrTU)", (unsigned)((char *)&gap_p.item - (char *)&gap_p));
}
#endif
