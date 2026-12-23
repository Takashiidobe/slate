#include <stdarg.h>

#include "long_double_mixed_records.h"

int_union make_int_union(int_union value, int lead) {
    static int calls;
    calls += lead;
    return value;
}

double take_int_union(int lead, int_union value, double real, int tail) { return lead * 10000 + ((double)value.number) * 10 + real + tail; }

double visit_int_union(double (*function)(int, int_union, double, int), int_union value) { return function(3, value, 0.5, 4); }

double spill_int_union(long a, long b, long c, long d, long e, int_union first, int_union second, int tail) {
    return a + b + c + d + e + ((double)first.number) * 100 + ((double)second.number) * 10 + tail;
}

int_union_word make_int_union_word(int_union_word value, int lead) {
    static int calls;
    calls += lead;
    return value;
}

double take_int_union_word(int lead, int_union_word value, double real, int tail) { return lead * 10000 + ((double)value.word) * 10 + real + tail; }

double visit_int_union_word(double (*function)(int, int_union_word, double, int), int_union_word value) { return function(3, value, 0.5, 4); }

double spill_int_union_word(long a, long b, long c, long d, long e, int_union_word first, int_union_word second, int tail) {
    return a + b + c + d + e + ((double)first.word) * 100 + ((double)second.word) * 10 + tail;
}

float_union make_float_union(float_union value, int lead) {
    static int calls;
    calls += lead;
    return value;
}

double take_float_union(int lead, float_union value, double real, int tail) { return lead * 10000 + (value.word) * 10 + real + tail; }

double visit_float_union(double (*function)(int, float_union, double, int), float_union value) { return function(3, value, 0.5, 4); }

double spill_float_union(long a, long b, long c, long d, long e, float_union first, float_union second, int tail) {
    return a + b + c + d + e + (first.word) * 100 + (second.word) * 10 + tail;
}

byte_union make_byte_union(byte_union value, int lead) {
    static int calls;
    calls += lead;
    return value;
}

double take_byte_union(int lead, byte_union value, double real, int tail) { return lead * 10000 + ((double)(value.bytes[0] * 1000 + value.bytes[9] * 100 + value.bytes[15])) * 10 + real + tail; }

double visit_byte_union(double (*function)(int, byte_union, double, int), byte_union value) { return function(3, value, 0.5, 4); }

double spill_byte_union(long a, long b, long c, long d, long e, byte_union first, byte_union second, int tail) {
    return a + b + c + d + e + ((double)(first.bytes[0] * 1000 + first.bytes[9] * 100 + first.bytes[15])) * 100 + ((double)(second.bytes[0] * 1000 + second.bytes[9] * 100 + second.bytes[15])) * 10 + tail;
}

zero_union make_zero_union(zero_union value, int lead) {
    static int calls;
    calls += lead;
    return value;
}

double take_zero_union(int lead, zero_union value, double real, int tail) { return lead * 10000 + ((double)value.number) * 10 + real + tail; }

double visit_zero_union(double (*function)(int, zero_union, double, int), zero_union value) { return function(3, value, 0.5, 4); }

double spill_zero_union(long a, long b, long c, long d, long e, zero_union first, zero_union second, int tail) {
    return a + b + c + d + e + ((double)first.number) * 100 + ((double)second.number) * 10 + tail;
}

nested make_nested(nested value, int lead) {
    static int calls;
    calls += lead;
    return value;
}

double take_nested(int lead, nested value, double real, int tail) { return lead * 10000 + ((double)value.inner.number) * 10 + real + tail; }

double visit_nested(double (*function)(int, nested, double, int), nested value) { return function(3, value, 0.5, 4); }

double spill_nested(long a, long b, long c, long d, long e, nested first, nested second, int tail) {
    return a + b + c + d + e + ((double)first.inner.number) * 100 + ((double)second.inner.number) * 10 + tail;
}

zero_member make_zero_member(zero_member value, int lead) {
    static int calls;
    calls += lead;
    return value;
}

double take_zero_member(int lead, zero_member value, double real, int tail) { return lead * 10000 + ((double)value.word) * 10 + real + tail; }

double visit_zero_member(double (*function)(int, zero_member, double, int), zero_member value) { return function(3, value, 0.5, 4); }

double spill_zero_member(long a, long b, long c, long d, long e, zero_member first, zero_member second, int tail) {
    return a + b + c + d + e + ((double)first.word) * 100 + ((double)second.word) * 10 + tail;
}

zero_bits make_zero_bits(zero_bits value, int lead) {
    static int calls;
    calls += lead;
    return value;
}

double take_zero_bits(int lead, zero_bits value, double real, int tail) { return lead * 10000 + ((double)value.word) * 10 + real + tail; }

double visit_zero_bits(double (*function)(int, zero_bits, double, int), zero_bits value) { return function(3, value, 0.5, 4); }

double spill_zero_bits(long a, long b, long c, long d, long e, zero_bits first, zero_bits second, int tail) {
    return a + b + c + d + e + ((double)first.word) * 100 + ((double)second.word) * 10 + tail;
}

raised make_raised(raised value, int lead) {
    static int calls;
    calls += lead;
    return value;
}

double take_raised(int lead, raised value, double real, int tail) { return lead * 10000 + ((double)value.number + value.word) * 10 + real + tail; }

double visit_raised(double (*function)(int, raised, double, int), raised value) { return function(3, value, 0.5, 4); }

double spill_raised(long a, long b, long c, long d, long e, raised first, raised second, int tail) {
    return a + b + c + d + e + ((double)first.number + first.word) * 100 + ((double)second.number + second.word) * 10 + tail;
}

packed_after make_packed_after(packed_after value, int lead) {
    static int calls;
    calls += lead;
    return value;
}

double take_packed_after(int lead, packed_after value, double real, int tail) { return lead * 10000 + ((double)value.number + value.lead) * 10 + real + tail; }

double visit_packed_after(double (*function)(int, packed_after, double, int), packed_after value) { return function(3, value, 0.5, 4); }

double spill_packed_after(long a, long b, long c, long d, long e, packed_after first, packed_after second, int tail) {
    return a + b + c + d + e + ((double)first.number + first.lead) * 100 + ((double)second.number + second.lead) * 10 + tail;
}

packed_alone make_packed_alone(packed_alone value, int lead) {
    static int calls;
    calls += lead;
    return value;
}

double take_packed_alone(int lead, packed_alone value, double real, int tail) { return lead * 10000 + ((double)value.number) * 10 + real + tail; }

double visit_packed_alone(double (*function)(int, packed_alone, double, int), packed_alone value) { return function(3, value, 0.5, 4); }

double spill_packed_alone(long a, long b, long c, long d, long e, packed_alone first, packed_alone second, int tail) {
    return a + b + c + d + e + ((double)first.number) * 100 + ((double)second.number) * 10 + tail;
}

packed_union make_packed_union(packed_union value, int lead) {
    static int calls;
    calls += lead;
    return value;
}

double take_packed_union(int lead, packed_union value, double real, int tail) { return lead * 10000 + ((double)value.number) * 10 + real + tail; }

double visit_packed_union(double (*function)(int, packed_union, double, int), packed_union value) { return function(3, value, 0.5, 4); }

double spill_packed_union(long a, long b, long c, long d, long e, packed_union first, packed_union second, int tail) {
    return a + b + c + d + e + ((double)first.number) * 100 + ((double)second.number) * 10 + tail;
}

double total(int count, ...) {
    va_list list;
    double sum = 0;
    va_start(list, count);
    for (int i = 0; i < count; i++) sum = sum * 10 + (double)va_arg(list, int_union).number;
    va_end(list);
    return sum;
}
