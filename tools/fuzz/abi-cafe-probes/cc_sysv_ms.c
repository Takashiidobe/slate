// { dg-skip-if "x86_64-only calling conventions" { aarch64-*-* arm*-*-* thumb*-*-* i?86-*-* } }
// { dg-slate-conventions { ms_abi sysv_abi } }

void probe(unsigned, unsigned, unsigned);

struct Pair {
    int a;
    double b;
};

ABI_CONV struct Pair cc_mixed(
    long i0,
    double f0,
    long i1,
    double f1,
    long i2,
    double f2,
    struct Pair p,
    int tail
);

#ifdef ABI_CALLEE
ABI_CONV struct Pair cc_mixed(
    long i0,
    double f0,
    long i1,
    double f1,
    long i2,
    double f2,
    struct Pair p,
    int tail
) {
    probe(0, 0, i0 == 1 && i1 == 2 && i2 == 3);
    probe(0, 1, f0 == 1.5 && f1 == 2.5 && f2 == 3.5);
    probe(0, 2, p.a == 21 && p.b == 22.5);
    probe(0, 3, tail == 99);
    struct Pair out = {41, 42.25};
    return out;
}
#endif

#ifdef ABI_CALLER
void do_test(void) {
    struct Pair in = {21, 22.5};
    struct Pair out = cc_mixed(1, 1.5, 2, 2.5, 3, 3.5, in, 99);
    probe(0, 4, out.a == 41 && out.b == 42.25);
}
#endif
