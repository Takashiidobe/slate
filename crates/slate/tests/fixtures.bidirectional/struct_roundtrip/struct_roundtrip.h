struct mixed {
    double a;
    int b;
};

struct hfa {
    float a, b, c;
};

typedef struct hfa (*transform)(struct hfa);

struct mixed scale(struct mixed value, long a, long b, long c, long d, long e, long f, int tail);
struct hfa apply(transform callback, struct hfa value);
