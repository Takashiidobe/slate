#include <string.h>

typedef struct {
    _Float16 a;
} half1;

typedef struct {
    _Float16 a[3];
} half3;

typedef struct {
    _Float16 a[4];
} half4;

typedef struct {
    _Float16 a[5];
} half5;

typedef struct {
    _Float16 a[8];
} half8;

typedef struct {
    _Float16 a;
    float b;
} half_float;

typedef struct {
    long a;
    _Float16 b;
} long_half;

typedef struct {
    _Float16 a;
    long b;
} half_long;

typedef struct {
    _Float16 a;
    short b;
} half_short;

typedef struct {
    __float128 a;
} quad;

typedef struct {
    __bf16 a;
} brain1;

typedef struct {
    __bf16 a[3];
} brain3;

typedef struct {
    __bf16 a;
    long b;
} brain_long;

typedef struct {
    long a;
    __bf16 b[2];
} long_brain;

typedef struct {
    __bf16 a[2];
    double b;
} brain_double;

typedef struct {
    __bf16 a[7];
} brain7;

static inline int brain(const __bf16 *value) {
    unsigned short bits;
    memcpy(&bits, value, sizeof bits);
    return bits;
}

static inline void set_brain(__bf16 *value, int raw) {
    unsigned short bits = raw;
    memcpy(value, &bits, sizeof bits);
}

int read_half1(int lead, half1 v, double tail);
int spill_half1(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half1 v, half1 w, int tail);
half1 next_half1(half1 v);
int read_half3(int lead, half3 v, double tail);
int spill_half3(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half3 v, half3 w, int tail);
half3 next_half3(half3 v);
int read_half4(int lead, half4 v, double tail);
int spill_half4(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half4 v, half4 w, int tail);
half4 next_half4(half4 v);
int read_half5(int lead, half5 v, double tail);
int spill_half5(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half5 v, half5 w, int tail);
half5 next_half5(half5 v);
int read_half8(int lead, half8 v, double tail);
int spill_half8(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half8 v, half8 w, int tail);
half8 next_half8(half8 v);
int read_half_float(int lead, half_float v, double tail);
int spill_half_float(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half_float v, half_float w, int tail);
half_float next_half_float(half_float v);
int read_long_half(int lead, long_half v, double tail);
int spill_long_half(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, long_half v, long_half w, int tail);
long_half next_long_half(long_half v);
int read_half_long(int lead, half_long v, double tail);
int spill_half_long(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half_long v, half_long w, int tail);
half_long next_half_long(half_long v);
int read_half_short(int lead, half_short v, double tail);
int spill_half_short(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, half_short v, half_short w, int tail);
half_short next_half_short(half_short v);
int read_quad(int lead, quad v, double tail);
int spill_quad(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, quad v, quad w, int tail);
quad next_quad(quad v);
int read_brain1(int lead, brain1 v, double tail);
int spill_brain1(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, brain1 v, brain1 w, int tail);
brain1 next_brain1(brain1 v);
int read_brain3(int lead, brain3 v, double tail);
int spill_brain3(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, brain3 v, brain3 w, int tail);
brain3 next_brain3(brain3 v);
int read_brain_long(int lead, brain_long v, double tail);
int spill_brain_long(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, brain_long v, brain_long w, int tail);
brain_long next_brain_long(brain_long v);
int read_long_brain(int lead, long_brain v, double tail);
int spill_long_brain(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, long_brain v, long_brain w, int tail);
long_brain next_long_brain(long_brain v);
int read_brain_double(int lead, brain_double v, double tail);
int spill_brain_double(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, brain_double v, brain_double w, int tail);
brain_double next_brain_double(brain_double v);
int read_brain7(int lead, brain7 v, double tail);
int spill_brain7(long a, long b, long c, long d, long e, double f, double g, double h, double i, double j, double k, double l, brain7 v, brain7 w, int tail);
brain7 next_brain7(brain7 v);
