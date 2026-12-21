// { dg-skip-if "x86-only calling convention" { aarch64-*-* arm*-*-* thumb*-*-* } }
// { dg-slate-compiler clang }
// { dg-slate-conventions { vectorcall } }

void probe(unsigned, unsigned, unsigned);

struct Hfa4 {
    float x, y, z, w;
};

ABI_CONV struct Hfa4 vc_hfa(float a, struct Hfa4 h, int tail);

#ifdef ABI_CALLEE
ABI_CONV struct Hfa4 vc_hfa(float a, struct Hfa4 h, int tail) {
    probe(0, 0, a == 1.5f);
    probe(0, 1, h.x == 10.0f && h.y == 20.0f && h.z == 30.0f && h.w == 40.0f);
    probe(0, 2, tail == 99);
    struct Hfa4 out = {1.0f, 2.0f, 3.0f, 4.0f};
    return out;
}
#endif

#ifdef ABI_CALLER
void do_test(void) {
    struct Hfa4 in = {10.0f, 20.0f, 30.0f, 40.0f};
    struct Hfa4 out = vc_hfa(1.5f, in, 99);
    probe(0, 3, out.x == 1.0f && out.y == 2.0f && out.z == 3.0f && out.w == 4.0f);
}
#endif
