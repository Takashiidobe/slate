typedef union {
    int word;
    long double number;
} int_union;

typedef union {
    int word;
    long double number;
} int_union_word;

typedef union {
    double word;
    long double number;
} float_union;

typedef union {
    unsigned char bytes[16];
    long double number;
} byte_union;

typedef union {
    float none[0];
    long double number;
} zero_union;

typedef struct {
    union {
        short word;
        long double number;
    } inner;
} nested;

typedef struct {
    long double none[0];
    int word;
} zero_member;

typedef struct __attribute__((aligned(16))) {
    long double none[0];
    int word : 7;
    long long wide;
} zero_bits;

typedef struct __attribute__((aligned(32))) {
    long double number;
    int word;
} raised;

typedef struct __attribute__((packed)) {
    char lead;
    long double number;
} packed_after;

typedef struct __attribute__((packed)) {
    long double number;
} packed_alone;

typedef union __attribute__((packed, aligned(4))) {
    int word;
    long double number;
} packed_union;

int_union make_int_union(int_union value, int lead);
double take_int_union(int lead, int_union value, double real, int tail);
double visit_int_union(double (*function)(int, int_union, double, int), int_union value);
double spill_int_union(long a, long b, long c, long d, long e, int_union first, int_union second, int tail);
int_union_word make_int_union_word(int_union_word value, int lead);
double take_int_union_word(int lead, int_union_word value, double real, int tail);
double visit_int_union_word(double (*function)(int, int_union_word, double, int), int_union_word value);
double spill_int_union_word(long a, long b, long c, long d, long e, int_union_word first, int_union_word second, int tail);
float_union make_float_union(float_union value, int lead);
double take_float_union(int lead, float_union value, double real, int tail);
double visit_float_union(double (*function)(int, float_union, double, int), float_union value);
double spill_float_union(long a, long b, long c, long d, long e, float_union first, float_union second, int tail);
byte_union make_byte_union(byte_union value, int lead);
double take_byte_union(int lead, byte_union value, double real, int tail);
double visit_byte_union(double (*function)(int, byte_union, double, int), byte_union value);
double spill_byte_union(long a, long b, long c, long d, long e, byte_union first, byte_union second, int tail);
zero_union make_zero_union(zero_union value, int lead);
double take_zero_union(int lead, zero_union value, double real, int tail);
double visit_zero_union(double (*function)(int, zero_union, double, int), zero_union value);
double spill_zero_union(long a, long b, long c, long d, long e, zero_union first, zero_union second, int tail);
nested make_nested(nested value, int lead);
double take_nested(int lead, nested value, double real, int tail);
double visit_nested(double (*function)(int, nested, double, int), nested value);
double spill_nested(long a, long b, long c, long d, long e, nested first, nested second, int tail);
zero_member make_zero_member(zero_member value, int lead);
double take_zero_member(int lead, zero_member value, double real, int tail);
double visit_zero_member(double (*function)(int, zero_member, double, int), zero_member value);
double spill_zero_member(long a, long b, long c, long d, long e, zero_member first, zero_member second, int tail);
zero_bits make_zero_bits(zero_bits value, int lead);
double take_zero_bits(int lead, zero_bits value, double real, int tail);
double visit_zero_bits(double (*function)(int, zero_bits, double, int), zero_bits value);
double spill_zero_bits(long a, long b, long c, long d, long e, zero_bits first, zero_bits second, int tail);
raised make_raised(raised value, int lead);
double take_raised(int lead, raised value, double real, int tail);
double visit_raised(double (*function)(int, raised, double, int), raised value);
double spill_raised(long a, long b, long c, long d, long e, raised first, raised second, int tail);
packed_after make_packed_after(packed_after value, int lead);
double take_packed_after(int lead, packed_after value, double real, int tail);
double visit_packed_after(double (*function)(int, packed_after, double, int), packed_after value);
double spill_packed_after(long a, long b, long c, long d, long e, packed_after first, packed_after second, int tail);
packed_alone make_packed_alone(packed_alone value, int lead);
double take_packed_alone(int lead, packed_alone value, double real, int tail);
double visit_packed_alone(double (*function)(int, packed_alone, double, int), packed_alone value);
double spill_packed_alone(long a, long b, long c, long d, long e, packed_alone first, packed_alone second, int tail);
packed_union make_packed_union(packed_union value, int lead);
double take_packed_union(int lead, packed_union value, double real, int tail);
double visit_packed_union(double (*function)(int, packed_union, double, int), packed_union value);
double spill_packed_union(long a, long b, long c, long d, long e, packed_union first, packed_union second, int tail);
double total(int count, ...);
