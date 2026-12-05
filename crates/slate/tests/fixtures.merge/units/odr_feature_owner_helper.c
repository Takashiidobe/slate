#include <stdio.h>

int helper_format(char *out, size_t size, int value) {
    return snprintf(out, size, "helper %d", value);
}
