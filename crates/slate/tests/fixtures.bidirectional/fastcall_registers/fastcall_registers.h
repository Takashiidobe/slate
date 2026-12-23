struct one {
    int a;
};

struct pair {
    int a, b;
};

struct triple {
    int a, b, c;
};

struct chars {
    char a[3];
};

struct wrapped {
    float a;
};

struct mixed {
    short a;
    int b;
};

#ifdef _MSC_VER
#define FASTCALL __fastcall
#else
#define FASTCALL __attribute__((fastcall))
#endif

int FASTCALL take_int_int(int a0, int a1);
int FASTCALL take_int_int_int(int a0, int a1, int a2);
int FASTCALL take_wide_int(long long a0, int a1);
int FASTCALL take_int_wide(int a0, long long a1);
int FASTCALL take_int_wide_int(int a0, long long a1, int a2);
int FASTCALL take_wide_int_int(long long a0, int a1, int a2);
int FASTCALL take_wide_wide_int(long long a0, long long a1, int a2);
int FASTCALL take_one_int(struct one a0, int a1);
int FASTCALL take_one_int_int(struct one a0, int a1, int a2);
int FASTCALL take_int_one_int(int a0, struct one a1, int a2);
int FASTCALL take_one_one_int(struct one a0, struct one a1, int a2);
int FASTCALL take_short_one(short a0, struct one a1);
int FASTCALL take_pair_int(struct pair a0, int a1);
int FASTCALL take_int_pair_int(int a0, struct pair a1, int a2);
int FASTCALL take_int_pair_int_int(int a0, struct pair a1, int a2, int a3);
int FASTCALL take_wrapped_int(struct wrapped a0, int a1);
int FASTCALL take_int_wrapped_int(int a0, struct wrapped a1, int a2);
int FASTCALL take_wrapped_int_int(struct wrapped a0, int a1, int a2);
int FASTCALL take_double_int(double a0, int a1);
int FASTCALL take_double_int_int(double a0, int a1, int a2);
int FASTCALL take_float_wide_int(float a0, long long a1, int a2);
int FASTCALL take_chars_int(struct chars a0, int a1);
int FASTCALL take_chars_int_int(struct chars a0, int a1, int a2);
int FASTCALL take_triple_int(struct triple a0, int a1);
int FASTCALL take_int_triple_int(int a0, struct triple a1, int a2);
int FASTCALL take_mixed_int(struct mixed a0, int a1);
int FASTCALL take_mixed_int_int(struct mixed a0, int a1, int a2);
#ifndef _MSC_VER
int FASTCALL take_complex_int(_Complex float a0, int a1);
int FASTCALL take_complex_int_int(_Complex float a0, int a1, int a2);
int FASTCALL take_int_complex_int(int a0, _Complex float a1, int a2);
#endif
#ifndef _MSC_VER
struct triple FASTCALL make_triple(int a, int b, int c);
struct triple FASTCALL make_triple_wide(long long a, int b);
#endif
int FASTCALL apply(int (FASTCALL *callback)(long long, int, int), int a);
