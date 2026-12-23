#define THISCALL __attribute__((thiscall))

struct one_float { float a; };
struct packed_double { double a; } __attribute__((packed));
union float_union { float a; };
struct two_floats { float a, b; };
struct one_int { int a; };
struct two_ints { int a, b; };
struct four_words { int a; float b; int *c; unsigned d; };
struct wide { double a; char b; } __attribute__((packed, aligned(2)));
struct nested { struct one_float inner[1]; };
struct complex_pair { _Complex float a; };
struct bytes { char a[3]; };
struct none {};

#define TYPES(X) \
    X(one_float, struct one_float, value.a) \
    X(packed_double, struct packed_double, value.a) \
    X(float_union, union float_union, value.a) \
    X(two_floats, struct two_floats, value.b) \
    X(one_int, struct one_int, value.a) \
    X(two_ints, struct two_ints, value.b) \
    X(four_words, struct four_words, value.b) \
    X(wide, struct wide, value.b) \
    X(nested, struct nested, value.inner[0].a) \
    X(complex_pair, struct complex_pair, __imag__ value.a) \
    X(bytes, struct bytes, value.a[2]) \
    X(half, _Float16, value) \
    X(character, char, value) \
    X(integer, int, value) \
    X(wide_integer, long long, value) \
    X(single, float, value) \
    X(real, double, value) \
    X(complex_single, _Complex float, __imag__ value) \
    X(complex_real, _Complex double, __imag__ value)

#define DECLARE(name, type, field) \
    THISCALL int take_##name(type value, int tail); \
    THISCALL int after_float_##name(float head, type value, int tail); \
    THISCALL int after_record_##name(struct one_float head, type value, int tail); \
    THISCALL type give_##name(type value, int tail); \
    THISCALL int call_##name(THISCALL type (*callback)(type, int), type value, int tail);
TYPES(DECLARE)

THISCALL struct none give_none(int tail);
THISCALL int take_none(struct none value, int tail);
THISCALL struct wide no_arguments(void);
