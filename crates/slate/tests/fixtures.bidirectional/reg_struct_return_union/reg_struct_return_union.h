union real {
    float a;
};

union wide {
    double a;
};

struct holds_union {
    union real a;
};

union real make_real(int value);
union wide make_wide(int value);
struct holds_union make_holder(int value);
