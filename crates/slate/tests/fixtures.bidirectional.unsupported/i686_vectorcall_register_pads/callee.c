#include "i686_vectorcall_register_pads.h"

int VECTORCALL take_int_pair_int(int a0, struct pair a1, int a2) {
    return (a0) + (a1.a + a1.b) * 10 + (a2) * 100;
}

int VECTORCALL take_chars_int_int(struct chars a0, int a1, int a2) {
    return (a0.a[0] + a0.a[2]) + (a1) * 10 + (a2) * 100;
}

int VECTORCALL take_mixed_int(struct mixed a0, int a1) {
    return (a0.a + a0.b) + (a1) * 10;
}

int VECTORCALL take_one_pair_int(struct one a0, struct pair a1, int a2) {
    return (a0.a) + (a1.a + a1.b) * 10 + (a2) * 100;
}

int VECTORCALL take_int_one_int(int a0, struct one a1, int a2) {
    return (a0) + (a1.a) * 10 + (a2) * 100;
}
