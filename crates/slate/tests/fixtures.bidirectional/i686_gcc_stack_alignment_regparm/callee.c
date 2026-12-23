#include "i686_gcc_stack_alignment_regparm.h"

int quad_argument(int lead, quad_record value, int tail) {
    return lead + (int)value.value * 10 + value.tag * 100 + tail * 1000;
}

int vector_argument(int lead, vector_record value, int tail) {
    return lead + (int)value.value[0] * 10 + (int)value.value[3] * 100 + tail * 1000;
}

int complex_argument(double lead, quad_complex value, int tail) {
    return (int)lead + (int)__real__ value * 10 + (int)__imag__ value * 100 + tail * 1000;
}

int aligned_argument(int lead, aligned_int value, int tail) {
    return lead + value.value * 10 + tail * 1000;
}

int mixed(short a, vector_record b, char c, quad_record d, __float128 e, int f) {
    return a + (int)b.value[1] * 10 + c * 100 + d.tag * 1000 + (int)e * 10000 + f * 100000;
}

quad_record quad_result(int lead, quad_record value) {
    value.tag -= lead;
    return value;
}

__float128 scalar_result(int lead, __float128 value) {
    return lead > 2 ? value : -1;
}

STDCALL int popped(int lead, __float128 value, short tail) {
    return lead + (int)value * 10 + tail * 100;
}

STDCALL int popped_record(int lead, vector_record value, short tail) {
    return lead + (int)value.value[2] * 10 + tail * 100;
}

STDCALL __float128 popped_result(int lead, __float128 value) {
    return lead > 1 ? value : 5;
}
