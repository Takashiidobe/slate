#include <stdio.h>
#include <string.h>

#include "abi-cafe-shim.h"

SHIM_ABI void shim_record(int caller, uint32_t fn, uint32_t index, const char *data, uint32_t size) {
    printf("%s %u %u ", caller ? "caller" : "callee", fn, index);
    for (uint32_t i = 0; i < size; ++i)
        printf("%02x", (unsigned char)data[i]);
    putchar('\n');
}

SHIM_ABI void shim_probe(unsigned fn, unsigned field, unsigned value) {
    printf("probe %u %u %u\n", fn, field, value);
}

SHIM_ABI void shim_layout(const char *name, unsigned value) {
    printf("%s %u\n", name, value);
}

SHIM_ABI void shim_clear(void *data, unsigned size) {
    memset(data, 0, size);
}
