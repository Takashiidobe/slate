#define SOFT __attribute__((pcs("aapcs")))

typedef union __attribute__((aligned(8))) {
    float none[0];
    double value;
} empty_float;

typedef struct __attribute__((aligned(8))) {
    long long value;
} raised;

typedef struct {
    double value;
    int none[0];
} plain;

typedef union __attribute__((aligned(16))) {
    int none[0];
    double value;
} wide;

empty_float take_empty_float(int lead, int next, empty_float value, int tail);
int one_empty_float(int lead, empty_float value, int tail);
SOFT empty_float take_empty_float_soft(int lead, int next, empty_float value, int tail);
SOFT int one_empty_float_soft(int lead, empty_float value, int tail);
raised take_raised(int lead, int next, raised value, int tail);
int one_raised(int lead, raised value, int tail);
SOFT raised take_raised_soft(int lead, int next, raised value, int tail);
SOFT int one_raised_soft(int lead, raised value, int tail);
plain take_plain(int lead, int next, plain value, int tail);
int one_plain(int lead, plain value, int tail);
SOFT plain take_plain_soft(int lead, int next, plain value, int tail);
SOFT int one_plain_soft(int lead, plain value, int tail);
wide take_wide(int lead, int next, wide value, int tail);
int one_wide(int lead, wide value, int tail);
SOFT wide take_wide_soft(int lead, int next, wide value, int tail);
SOFT int one_wide_soft(int lead, wide value, int tail);
