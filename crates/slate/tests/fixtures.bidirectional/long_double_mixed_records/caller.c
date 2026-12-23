#include <stdio.h>

#include "long_double_mixed_records.h"

static double seen_int_union(int lead, int_union value, double real, int tail) { return lead * 1000 + ((double)value.number) * 10 + real + tail; }

static double seen_int_union_word(int lead, int_union_word value, double real, int tail) { return lead * 1000 + ((double)value.word) * 10 + real + tail; }

static double seen_float_union(int lead, float_union value, double real, int tail) { return lead * 1000 + (value.word) * 10 + real + tail; }

static double seen_byte_union(int lead, byte_union value, double real, int tail) { return lead * 1000 + ((double)(value.bytes[0] * 1000 + value.bytes[9] * 100 + value.bytes[15])) * 10 + real + tail; }

static double seen_zero_union(int lead, zero_union value, double real, int tail) { return lead * 1000 + ((double)value.number) * 10 + real + tail; }

static double seen_nested(int lead, nested value, double real, int tail) { return lead * 1000 + ((double)value.inner.number) * 10 + real + tail; }

static double seen_zero_member(int lead, zero_member value, double real, int tail) { return lead * 1000 + ((double)value.word) * 10 + real + tail; }

static double seen_zero_bits(int lead, zero_bits value, double real, int tail) { return lead * 1000 + ((double)value.word) * 10 + real + tail; }

static double seen_raised(int lead, raised value, double real, int tail) { return lead * 1000 + ((double)value.number + value.word) * 10 + real + tail; }

static double seen_packed_after(int lead, packed_after value, double real, int tail) { return lead * 1000 + ((double)value.number + value.lead) * 10 + real + tail; }

static double seen_packed_alone(int lead, packed_alone value, double real, int tail) { return lead * 1000 + ((double)value.number) * 10 + real + tail; }

static double seen_packed_union(int lead, packed_union value, double real, int tail) { return lead * 1000 + ((double)value.number) * 10 + real + tail; }

int caller_main(void) {
    {
        int_union value = {};
        value.number = 12.5L;
        value = make_int_union(value, 1);
        printf("%.3f %.3f %.3f\n", take_int_union(1, value, 0.25, 2), visit_int_union(seen_int_union, value), spill_int_union(1, 2, 3, 4, 5, value, value, 6));
    }
    {
        int_union_word value = {};
        value.word = 77;
        value = make_int_union_word(value, 1);
        printf("%.3f %.3f %.3f\n", take_int_union_word(1, value, 0.25, 2), visit_int_union_word(seen_int_union_word, value), spill_int_union_word(1, 2, 3, 4, 5, value, value, 6));
    }
    {
        float_union value = {};
        value.word = 3.25;
        value = make_float_union(value, 1);
        printf("%.3f %.3f %.3f\n", take_float_union(1, value, 0.25, 2), visit_float_union(seen_float_union, value), spill_float_union(1, 2, 3, 4, 5, value, value, 6));
    }
    {
        byte_union value = {};
        for (int i = 0; i < 16; i++) value.bytes[i] = i + 1;
        value = make_byte_union(value, 1);
        printf("%.3f %.3f %.3f\n", take_byte_union(1, value, 0.25, 2), visit_byte_union(seen_byte_union, value), spill_byte_union(1, 2, 3, 4, 5, value, value, 6));
    }
    {
        zero_union value = {};
        value.number = -8.5L;
        value = make_zero_union(value, 1);
        printf("%.3f %.3f %.3f\n", take_zero_union(1, value, 0.25, 2), visit_zero_union(seen_zero_union, value), spill_zero_union(1, 2, 3, 4, 5, value, value, 6));
    }
    {
        nested value = {};
        value.inner.number = 6.75L;
        value = make_nested(value, 1);
        printf("%.3f %.3f %.3f\n", take_nested(1, value, 0.25, 2), visit_nested(seen_nested, value), spill_nested(1, 2, 3, 4, 5, value, value, 6));
    }
    {
        zero_member value = {};
        value.word = 41;
        value = make_zero_member(value, 1);
        printf("%.3f %.3f %.3f\n", take_zero_member(1, value, 0.25, 2), visit_zero_member(seen_zero_member, value), spill_zero_member(1, 2, 3, 4, 5, value, value, 6));
    }
    {
        zero_bits value = {};
        value.word = -9;
        value = make_zero_bits(value, 1);
        printf("%.3f %.3f %.3f\n", take_zero_bits(1, value, 0.25, 2), visit_zero_bits(seen_zero_bits, value), spill_zero_bits(1, 2, 3, 4, 5, value, value, 6));
    }
    {
        raised value = {};
        value.number = 1.125L;
        value = make_raised(value, 1);
        printf("%.3f %.3f %.3f\n", take_raised(1, value, 0.25, 2), visit_raised(seen_raised, value), spill_raised(1, 2, 3, 4, 5, value, value, 6));
    }
    {
        packed_after value = {};
        value.number = 2.5L;
        value = make_packed_after(value, 1);
        printf("%.3f %.3f %.3f\n", take_packed_after(1, value, 0.25, 2), visit_packed_after(seen_packed_after, value), spill_packed_after(1, 2, 3, 4, 5, value, value, 6));
    }
    {
        packed_alone value = {};
        value.number = 9.5L;
        value = make_packed_alone(value, 1);
        printf("%.3f %.3f %.3f\n", take_packed_alone(1, value, 0.25, 2), visit_packed_alone(seen_packed_alone, value), spill_packed_alone(1, 2, 3, 4, 5, value, value, 6));
    }
    {
        packed_union value = {};
        value.number = 4.5L;
        value = make_packed_union(value, 1);
        printf("%.3f %.3f %.3f\n", take_packed_union(1, value, 0.25, 2), visit_packed_union(seen_packed_union, value), spill_packed_union(1, 2, 3, 4, 5, value, value, 6));
    }
    int_union last = {.number = 2.5L};
    printf("%.3f\n", total(3, last, last, last));
    return 0;
}
