#include "i686_wide_bitint_regparm.h"

int take_wide(wide value, int tail) { return (int)value * 10 + tail; }

int take_mixed(int lead, wider value, narrow small, wide last, int tail) {
    return lead + (int)(value >> 190) * 10 + (int)small * 100 + (int)last * 1000 + tail * 10000;
}

wide make_wide(int lead, wide value) { return value + lead; }

int modify(wide value) {
    value += 5;
    return (int)value;
}

int visit(visitor function, wide value) { return function(1, value, 3) + function(2, value + 1, 4); }

static int chosen(int lead, wide value, int tail) { return lead * 100 + (int)value * 10 + tail; }

visitor pick(void) { return chosen; }
