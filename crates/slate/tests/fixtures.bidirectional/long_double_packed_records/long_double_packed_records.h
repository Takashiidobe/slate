struct __attribute__((packed)) one_double {
    double a;
};

struct __attribute__((packed, aligned(2))) aligned_double {
    double a;
};

struct __attribute__((packed)) one_float {
    float a;
};

struct __attribute__((packed)) double_char {
    double a; char b;
};

struct __attribute__((packed)) double_float {
    double a; float b;
};

struct __attribute__((packed)) ints_double {
    int a, b; double c;
};

struct __attribute__((packed, aligned(2))) aligned_ints_double {
    int a, b; double c;
};

struct __attribute__((packed)) three_floats {
    float a, b, c;
};

struct __attribute__((packed)) two_doubles {
    double a, b;
};

union __attribute__((packed)) complex_or_double {
    _Complex float a; double b;
};

long double take_one_double(long double a, struct one_double b, int c);
struct one_double give_one_double(long double a, struct one_double b);
long double spill_one_double(long double a, double b, double c, double d, double e, double f, double g, double h, struct one_double i, struct one_double j, int k);
long double take_aligned_double(long double a, struct aligned_double b, int c);
struct aligned_double give_aligned_double(long double a, struct aligned_double b);
long double spill_aligned_double(long double a, double b, double c, double d, double e, double f, double g, double h, struct aligned_double i, struct aligned_double j, int k);
long double take_one_float(long double a, struct one_float b, int c);
struct one_float give_one_float(long double a, struct one_float b);
long double spill_one_float(long double a, double b, double c, double d, double e, double f, double g, double h, struct one_float i, struct one_float j, int k);
long double take_double_char(long double a, struct double_char b, int c);
struct double_char give_double_char(long double a, struct double_char b);
long double spill_double_char(long double a, double b, double c, double d, double e, double f, double g, double h, struct double_char i, struct double_char j, int k);
long double take_double_float(long double a, struct double_float b, int c);
struct double_float give_double_float(long double a, struct double_float b);
long double spill_double_float(long double a, double b, double c, double d, double e, double f, double g, double h, struct double_float i, struct double_float j, int k);
long double take_ints_double(long double a, struct ints_double b, int c);
struct ints_double give_ints_double(long double a, struct ints_double b);
long double spill_ints_double(long double a, double b, double c, double d, double e, double f, double g, double h, struct ints_double i, struct ints_double j, int k);
long double take_aligned_ints_double(long double a, struct aligned_ints_double b, int c);
struct aligned_ints_double give_aligned_ints_double(long double a, struct aligned_ints_double b);
long double spill_aligned_ints_double(long double a, double b, double c, double d, double e, double f, double g, double h, struct aligned_ints_double i, struct aligned_ints_double j, int k);
long double take_three_floats(long double a, struct three_floats b, int c);
struct three_floats give_three_floats(long double a, struct three_floats b);
long double spill_three_floats(long double a, double b, double c, double d, double e, double f, double g, double h, struct three_floats i, struct three_floats j, int k);
long double take_two_doubles(long double a, struct two_doubles b, int c);
struct two_doubles give_two_doubles(long double a, struct two_doubles b);
long double spill_two_doubles(long double a, double b, double c, double d, double e, double f, double g, double h, struct two_doubles i, struct two_doubles j, int k);
long double take_complex_or_double(long double a, union complex_or_double b, int c);
union complex_or_double give_complex_or_double(long double a, union complex_or_double b);
long double spill_complex_or_double(long double a, double b, double c, double d, double e, double f, double g, double h, union complex_or_double i, union complex_or_double j, int k);
