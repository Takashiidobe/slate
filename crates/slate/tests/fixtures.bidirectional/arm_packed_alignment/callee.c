#include "arm_packed_alignment.h"

empty_float take_empty_float(int lead, int next, empty_float value, int tail) {
    value.value = value.value * 1000 + lead * 100 + next * 10 + tail;
    return value;
}

int one_empty_float(int lead, empty_float value, int tail) { return lead * 100 + (int)value.value * 10 + tail; }

SOFT empty_float take_empty_float_soft(int lead, int next, empty_float value, int tail) {
    value.value = value.value * 1000 + lead * 100 + next * 10 + tail;
    return value;
}

SOFT int one_empty_float_soft(int lead, empty_float value, int tail) { return lead * 100 + (int)value.value * 10 + tail; }

raised take_raised(int lead, int next, raised value, int tail) {
    value.value = value.value * 1000 + lead * 100 + next * 10 + tail;
    return value;
}

int one_raised(int lead, raised value, int tail) { return lead * 100 + (int)value.value * 10 + tail; }

SOFT raised take_raised_soft(int lead, int next, raised value, int tail) {
    value.value = value.value * 1000 + lead * 100 + next * 10 + tail;
    return value;
}

SOFT int one_raised_soft(int lead, raised value, int tail) { return lead * 100 + (int)value.value * 10 + tail; }

plain take_plain(int lead, int next, plain value, int tail) {
    value.value = value.value * 1000 + lead * 100 + next * 10 + tail;
    return value;
}

int one_plain(int lead, plain value, int tail) { return lead * 100 + (int)value.value * 10 + tail; }

SOFT plain take_plain_soft(int lead, int next, plain value, int tail) {
    value.value = value.value * 1000 + lead * 100 + next * 10 + tail;
    return value;
}

SOFT int one_plain_soft(int lead, plain value, int tail) { return lead * 100 + (int)value.value * 10 + tail; }

wide take_wide(int lead, int next, wide value, int tail) {
    value.value = value.value * 1000 + lead * 100 + next * 10 + tail;
    return value;
}

int one_wide(int lead, wide value, int tail) { return lead * 100 + (int)value.value * 10 + tail; }

SOFT wide take_wide_soft(int lead, int next, wide value, int tail) {
    value.value = value.value * 1000 + lead * 100 + next * 10 + tail;
    return value;
}

SOFT int one_wide_soft(int lead, wide value, int tail) { return lead * 100 + (int)value.value * 10 + tail; }
