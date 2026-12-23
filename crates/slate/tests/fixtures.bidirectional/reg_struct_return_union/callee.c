#include "reg_struct_return_union.h"

union real make_real(int value) {
    return (union real){value + 0.5f};
}

union wide make_wide(int value) {
    return (union wide){value + 0.25};
}

struct holds_union make_holder(int value) {
    return (struct holds_union){{value + 0.75f}};
}
