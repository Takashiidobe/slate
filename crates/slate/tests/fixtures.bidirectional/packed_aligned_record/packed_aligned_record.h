struct __attribute__((packed, aligned(2))) packed2 {
    char a;
    int b;
};

struct __attribute__((aligned(8))) raised {
    int x;
};

struct __attribute__((packed)) packed_raised {
    char a;
    struct raised b;
};

struct __attribute__((packed, aligned(8))) packed_float {
    float a;
    double b;
};

struct __attribute__((packed, aligned(2))) packed_nested {
    char a;
    struct packed2 b;
};

struct __attribute__((packed, aligned(4))) packed_natural {
    float a;
    float b;
};

struct packed2 echo(struct packed2 value, int tail);
struct packed_raised echo_raised(struct packed_raised value, int tail);
struct packed_float echo_float(struct packed_float value, int tail);
struct packed_nested echo_nested(struct packed_nested value, int tail);
struct packed_natural echo_natural(struct packed_natural value, int tail);
