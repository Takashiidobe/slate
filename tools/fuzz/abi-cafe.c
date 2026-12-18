#include <stdint.h>
#include <stdio.h>

static uint32_t caller, callee;
void *CALLER_VALS = &caller;
void *CALLEE_VALS = &callee;

static void select_function(void *side, uint32_t index) {
    *(uint32_t *)side = index;
}

static void record(void *side, uint32_t index, char *data, uint32_t size) {
    printf("%s %u %u ", side == CALLER_VALS ? "caller" : "callee",
           *(uint32_t *)side, index);
    for (uint32_t i = 0; i < size; ++i)
        printf("%02x", (unsigned char)data[i]);
    putchar('\n');
}

void (*WRITE_VAL)(void *, uint32_t, char *, uint32_t) = record;
void (*SET_FUNC)(void *, uint32_t) = select_function;

extern void do_test(void);

int main(void) {
    do_test();
    return 0;
}

void probe(unsigned fn, unsigned field, unsigned value) {
    printf("probe %u %u %u\n", fn, field, value);
}

void layout_value(const char *name, unsigned value) {
    printf("%s %u\n", name, value);
}
