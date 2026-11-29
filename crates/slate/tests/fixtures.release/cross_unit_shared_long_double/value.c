#include <string.h>

struct LongDouble {
    int value;
};

int plain_value(struct LongDouble **record, const char *name) {
    return (*record)->value + (int)strlen(name);
}
