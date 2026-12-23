#include "arm_member_alignment.h"

int take_over_aligned(int lead, over_aligned value, int tail) {
    return lead * 1000 + ((int)value.a * 1 + (int)value.b * 3 + (int)value.c * 5) * 10 + tail;
}

SOFT int take_over_aligned_soft(int lead, over_aligned value, int tail) {
    return lead * 1000 + ((int)value.a * 1 + (int)value.b * 3 + (int)value.c * 5) * 10 + tail;
}

int take_wide_packed(int lead, wide_packed value, int tail) {
    return lead * 1000 + ((int)value.a * 1 + (int)value.b * 3) * 10 + tail;
}

SOFT int take_wide_packed_soft(int lead, wide_packed value, int tail) {
    return lead * 1000 + ((int)value.a * 1 + (int)value.b * 3) * 10 + tail;
}

int take_wide_member_packed(int lead, wide_member_packed value, int tail) {
    return lead * 1000 + ((int)value.a * 1 + (int)value.b * 3) * 10 + tail;
}

SOFT int take_wide_member_packed_soft(int lead, wide_member_packed value, int tail) {
    return lead * 1000 + ((int)value.a * 1 + (int)value.b * 3) * 10 + tail;
}

int take_raised_member(int lead, raised_member value, int tail) {
    return lead * 1000 + ((int)value.a * 1 + (int)value.b * 3) * 10 + tail;
}

SOFT int take_raised_member_soft(int lead, raised_member value, int tail) {
    return lead * 1000 + ((int)value.a * 1 + (int)value.b * 3) * 10 + tail;
}

int take_wide_union(int lead, wide_union value, int tail) {
    return lead * 1000 + ((int)value.a) * 10 + tail;
}

SOFT int take_wide_union_soft(int lead, wide_union value, int tail) {
    return lead * 1000 + ((int)value.a) * 10 + tail;
}

int take_nested(int lead, nested value, int tail) {
    return lead * 1000 + ((int)value.in.x + value.in.y * 3 + value.t * 5) * 10 + tail;
}

SOFT int take_nested_soft(int lead, nested value, int tail) {
    return lead * 1000 + ((int)value.in.x + value.in.y * 3 + value.t * 5) * 10 + tail;
}

int take_padded_float(double lead, padded_float value, int tail) {
    return (int)(lead * 1000 + value.a * 10) + tail;
}

SOFT int take_padded_float_soft(double lead, padded_float value, int tail) {
    return (int)(lead * 1000 + value.a * 10) + tail;
}

int take_padded_double(double lead, padded_double value, int tail) {
    return (int)(lead * 1000 + value.a * 10) + tail;
}

SOFT int take_padded_double_soft(double lead, padded_double value, int tail) {
    return (int)(lead * 1000 + value.a * 10) + tail;
}

int take_packed_bits(int lead, packed_bits value, int tail) {
    return lead * 1000 + ((int)value.a + value.b * 3) * 10 + tail;
}

SOFT int take_packed_bits_soft(int lead, packed_bits value, int tail) {
    return lead * 1000 + ((int)value.a + value.b * 3) * 10 + tail;
}

int take_wide_bits(int lead, wide_bits value, int tail) {
    return lead * 1000 + (value.a + value.b * 3) * 10 + tail;
}

SOFT int take_wide_bits_soft(int lead, wide_bits value, int tail) {
    return lead * 1000 + (value.a + value.b * 3) * 10 + tail;
}
