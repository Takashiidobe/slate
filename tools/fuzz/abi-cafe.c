#include <stdint.h>

#include "abi-cafe-shim.h"

static uint32_t caller, callee;
void *CALLER_VALS = &caller;
void *CALLEE_VALS = &callee;

static void select_function(void *side, uint32_t index) {
    *(uint32_t *)side = index;
}

static void record(void *side, uint32_t index, char *data, uint32_t size) {
    shim_record(side == CALLER_VALS, *(uint32_t *)side, index, data, size);
}

void (*WRITE_VAL)(void *, uint32_t, char *, uint32_t) = record;
void (*SET_FUNC)(void *, uint32_t) = select_function;

extern void do_test(void);

SHIM_ABI int main(void) {
    do_test();
    return 0;
}

void probe(unsigned fn, unsigned field, unsigned value) {
    shim_probe(fn, field, value);
}

void layout_value(const char *name, unsigned value) {
    shim_layout(name, value);
}

void layout_clear(void *data, unsigned size) {
    shim_clear(data, size);
}
