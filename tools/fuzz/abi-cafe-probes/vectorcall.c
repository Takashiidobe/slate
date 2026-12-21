// { dg-skip-if "x86-only calling convention" { aarch64-*-* arm*-*-* thumb*-*-* } }
// { dg-slate-compiler clang }
// { dg-slate-conventions { vectorcall } }

void probe(unsigned, unsigned, unsigned);

struct SmallPair {
    int a, b;
};

ABI_CONV struct SmallPair vc_scalars(int a, double b, int c, float d, long long e);

#ifdef ABI_CALLEE
ABI_CONV struct SmallPair vc_scalars(int a, double b, int c, float d, long long e) {
    probe(0, 0, a == 1);
    probe(0, 1, b == 2.5);
    probe(0, 2, c == 3);
    probe(0, 3, d == 4.25f);
    probe(0, 4, e == 55);
    struct SmallPair out = {41, 42};
    return out;
}
#endif

#ifdef ABI_CALLER
void do_test(void) {
    struct SmallPair p = vc_scalars(1, 2.5, 3, 4.25f, 55);
    probe(0, 5, p.a == 41 && p.b == 42);
}
#endif
