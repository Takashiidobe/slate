#include <complex.h>

struct meter {
    long count;
    long double scale;
};

struct buffer {
    char *data;
    int size;
    union {
        long double n;
        void *p;
        long l;
        char b[32];
    } init;
};

struct hooks {
    long double (*apply)(long double);
    int calls;
};

struct hidden;

int meter_name(struct meter **meter, const char *name);
void meter_scale(struct meter *meter, long double factor);
int meter_less(const struct meter *a, const struct meter *b);
int parse(const char *text, long double *out);
long double total(const long double *values, int count);
int measure(const long double *values, int count);
int complex_name(long double _Complex *value, const char *name);
int buffer_add(struct buffer *buffer, const char *text);
int hooks_run(struct hooks *hooks, const char *name);
struct hidden *hidden_new(void);
int hidden_name(struct hidden *hidden, const char *name);
int plain_record(const char *name);
