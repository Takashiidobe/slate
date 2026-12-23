#include <stdio.h>
#include <string.h>

#include "thiscall_registers.h"

#define DEFINE(name, type, field) \
    static THISCALL type local_##name(type value, int tail) { \
        field += tail * 2; \
        return value; \
    } \
    static void check_##name(void) { \
        type value; \
        memset(&value, 0, sizeof value); \
        field = 3; \
        struct one_float head = {1.5f}; \
        int taken = take_##name(value, 11); \
        int after = after_float_##name(2.5f, value, 12); \
        printf(#name " %d %d %d\n", taken, after, after_record_##name(head, value, 13)); \
        THISCALL type (*volatile give)(type, int) = give_##name; \
        value = give(give_##name(value, 4), 5); \
        printf(#name " %.2f\n", (double)(field)); \
        printf(#name " %d %d\n", call_##name(local_##name, value, 1), \
               call_##name(give_##name, value, 2)); \
    }
TYPES(DEFINE)

int caller_main(void) {
#define CHECK(name, type, field) check_##name();
    TYPES(CHECK)
    struct none none = give_none(8);
    printf("none %d\n", take_none(none, 9));
    struct wide wide = no_arguments();
    printf("wide %.2f %d\n", wide.a, wide.b);
    return 0;
}
