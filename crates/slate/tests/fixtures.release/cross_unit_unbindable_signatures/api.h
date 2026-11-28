#include <stdarg.h>

struct meter {
    long count;
    long double scale;
};

struct item {
    int value;
};

typedef int lanes __attribute__((vector_size(16)));

int meter_name(struct meter **meter, const char *name);
int meter_sum(struct meter **meter, const int *values, int count);
int meter_span(struct meter **meter, const int *values);
int meter_forward(struct meter **meter, const int *values);
void meter_bump(struct meter *meter, int *total);
int item_name(struct item **item, const char *name);
int labeled_name(const char *name) __asm__("renamed_name");
int args_name(va_list args, const char *name);
int lanes_name(lanes *value, const char *name);
int plain_name(const char *name);
int plain_sum(const int *values, int count);
int plain_span(const int *values);
