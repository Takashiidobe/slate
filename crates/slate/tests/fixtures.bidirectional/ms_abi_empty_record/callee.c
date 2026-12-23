#include "ms_abi_empty_record.h"

static int sum;

int total(void) {
    return sum;
}

MS struct empty plain(long first, struct empty value, int tail) {
    sum += (int)first * 2 + tail;
    return value;
}

MS struct no_elements array(long first, struct no_elements value, double tail) {
    sum += (int)first * 3 + (int)tail;
    return value;
}

MS union nothing none(long first, union nothing value, int a, int b, int c) {
    sum += (int)first * 5 + a * 7 + b * 11 + c * 13;
    return value;
}

int drive(step callback) {
    struct empty value;
    callback(17, value, 18);
    callback(19, plain(20, value, 21), 22);
    return sum;
}
