#include "sysv_zero_length_members.h"

int take_int_between(int lead, int_between value, float tail, int last) {
    return lead + (int)value.a * 10 + (int)tail * 100 + last * 1000;
}

int_between make_int_between(float a) {
    int_between value = {.a = a + 1};
    return value;
}

int take_int_after(int lead, int_after value, float tail, int last) {
    return lead + (int)value.a * 10 + (int)tail * 100 + last * 1000;
}

int_after make_int_after(float a) {
    int_after value = {.a = a + 1};
    return value;
}

int take_mixed_words(int lead, mixed_words value, float tail, int last) {
    return lead + (int)value.a * 10 + (int)tail * 100 + last * 1000;
}

mixed_words make_mixed_words(float a) {
    mixed_words value = {.a = a + 1};
    return value;
}

int take_wide_rows(int lead, wide_rows value, float tail, int last) {
    return lead + (int)value.a * 10 + (int)tail * 100 + last * 1000;
}

wide_rows make_wide_rows(float a) {
    wide_rows value = {.a = a + 1};
    return value;
}

int take_nested(int lead, nested value, float tail, int last) {
    return lead + (int)value.a * 10 + (int)tail * 100 + last * 1000;
}

nested make_nested(float a) {
    nested value = {.a = a + 1};
    return value;
}

int take_same_class(int lead, same_class value, float tail, int last) {
    return lead + (int)value.a * 10 + (int)tail * 100 + last * 1000;
}

same_class make_same_class(float a) {
    same_class value = {.a = a + 1};
    return value;
}

int take_packed_float(int lead, packed_float value, float tail, int last) {
    return lead + (int)value.a * 10 + (int)tail * 100 + last * 1000;
}

packed_float make_packed_float(float a) {
    packed_float value = {.a = a + 1};
    return value;
}

int take_packed_long(int lead, packed_long value, float tail, int last) {
    return lead + (int)value.a * 10 + (int)tail * 100 + last * 1000;
}

packed_long make_packed_long(float a) {
    packed_long value = {.a = a + 1};
    return value;
}
