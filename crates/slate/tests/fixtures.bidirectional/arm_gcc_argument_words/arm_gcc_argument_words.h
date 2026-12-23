typedef struct __attribute__((packed)) {
    signed char a : 8;
    long long b : 40;
    char c;
    short d;
} nine;

typedef union __attribute__((packed)) {
    long long a : 7;
    signed char b;
} one;

typedef struct __attribute__((packed)) {
    double a[4];
} packed_doubles;

typedef struct {
    double a[4];
} doubles;

typedef struct __attribute__((aligned(8))) {
    _Complex float a;
} complex_record;

int after_two(int a, int b, nine v, int tail);
int after_one(int a, one v, one w, int tail);
int on_stack(int a, int b, int c, int d, int e, nine v, one w, int tail);
int behind_floats(doubles a, doubles b, float c, int d, nine v, int tail);
int stacked_doubles(doubles a, doubles b, float c, packed_doubles v, float tail);
int complex_argument(int a, complex_record v, int tail);
complex_record complex_result(one v, int b);
