union __attribute__((aligned(16))) wide {
    double a;
    int b;
    enum { LOW, HIGH = 255 } c;
};

union __attribute__((aligned(8))) narrow {
    long a;
    float b;
};

union __attribute__((aligned(16))) paired {
    float a;
    _Complex float b;
    int c;
};

union plain {
    int a;
    float b;
};

typedef union wide (*step)(int, union wide, int);

union wide echo_wide(int head, union wide value, int tail);
union narrow __attribute__((stdcall)) echo_narrow(union narrow value, int tail);
union paired echo_paired(union paired value, int tail);
union plain echo_plain(union plain value, int tail);
int apply(step callback, int tail);

_Complex float complex_float(_Complex float value, int tail);
_Complex int complex_int(_Complex int value, int tail);
_Complex short complex_short(_Complex short value, int tail);
_Complex char complex_char(_Complex char value, int tail);
_Complex double complex_double(_Complex double value, int tail);
