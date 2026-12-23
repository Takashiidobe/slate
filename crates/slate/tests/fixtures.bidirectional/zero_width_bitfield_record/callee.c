#include "zero_width_bitfield_record.h"

struct Plain swap(struct Plain value) {
    struct Plain result = {value.b, value.a};
    return result;
}

int sum(struct Outer value) {
    return value.packed.a + 2 * value.packed.b + 3 * value.plain.a + 4 * value.plain.b +
           5 * value.tail.a + 6 * value.end;
}

int outer_size(void) { return sizeof(struct Outer); }
