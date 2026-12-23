#include <stdio.h>

#include "thiscall_registers.h"

#define DEFINE(name, type, field) \
    THISCALL int take_##name(type value, int tail) { \
        printf("take " #name " %.2f %d\n", (double)(field), tail); \
        return tail * 2 + 1; \
    } \
    THISCALL int after_float_##name(float head, type value, int tail) { \
        printf("after float " #name " %.2f %.2f %d\n", (double)head, (double)(field), tail); \
        return tail * 2 + 2; \
    } \
    THISCALL int after_record_##name(struct one_float head, type value, int tail) { \
        printf("after record " #name " %.2f %.2f %d\n", (double)head.a, (double)(field), tail); \
        return tail * 2 + 3; \
    } \
    THISCALL type give_##name(type value, int tail) { \
        field += tail; \
        return value; \
    } \
    THISCALL int call_##name(THISCALL type (*callback)(type, int), type value, int tail) { \
        value = callback(callback(value, tail), tail); \
        printf("call " #name " %.2f %d\n", (double)(field), tail); \
        return tail; \
    }
TYPES(DEFINE)

THISCALL struct none give_none(int tail) {
    printf("give none %d\n", tail);
    return (struct none){};
}

THISCALL int take_none(struct none value, int tail) {
    (void)value;
    return tail + 1;
}

THISCALL struct wide no_arguments(void) {
    return (struct wide){6.5, 7};
}
