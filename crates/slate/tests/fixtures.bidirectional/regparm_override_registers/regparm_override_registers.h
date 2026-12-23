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

#define REGPARM0 __attribute__((regparm(0)))
#define REGPARM1 __attribute__((regparm(1)))
#define REGPARM2 __attribute__((regparm(2)))
#define STDCALL1 __attribute__((stdcall, regparm(1)))

int REGPARM0 take_int_int_regparm0(int a0, int a1);
int REGPARM0 take_int_int_int_int_regparm0(int a0, int a1, int a2, int a3);
int REGPARM0 take_wide_int_regparm0(long long a0, int a1);
int REGPARM0 take_int_wide_int_regparm0(int a0, long long a1, int a2);
int REGPARM0 take_one_int_regparm0(struct one a0, int a1);
int REGPARM0 take_int_pair_int_regparm0(int a0, struct pair a1, int a2);
int REGPARM0 take_int_pair_int_int_regparm0(int a0, struct pair a1, int a2, int a3);
int REGPARM0 take_pair_int_regparm0(struct pair a0, int a1);
int REGPARM0 take_double_int_regparm0(double a0, int a1);
int REGPARM0 take_wrapped_int_int_regparm0(struct wrapped a0, int a1, int a2);
int REGPARM0 take_triple_int_regparm0(struct triple a0, int a1);
int REGPARM0 take_int_triple_int_regparm0(int a0, struct triple a1, int a2);
int REGPARM1 take_int_int_regparm1(int a0, int a1);
int REGPARM1 take_int_int_int_int_regparm1(int a0, int a1, int a2, int a3);
int REGPARM1 take_wide_int_regparm1(long long a0, int a1);
int REGPARM1 take_int_wide_int_regparm1(int a0, long long a1, int a2);
int REGPARM1 take_one_int_regparm1(struct one a0, int a1);
int REGPARM1 take_int_pair_int_regparm1(int a0, struct pair a1, int a2);
int REGPARM1 take_int_pair_int_int_regparm1(int a0, struct pair a1, int a2, int a3);
int REGPARM1 take_pair_int_regparm1(struct pair a0, int a1);
int REGPARM1 take_double_int_regparm1(double a0, int a1);
int REGPARM1 take_wrapped_int_int_regparm1(struct wrapped a0, int a1, int a2);
int REGPARM1 take_triple_int_regparm1(struct triple a0, int a1);
int REGPARM1 take_int_triple_int_regparm1(int a0, struct triple a1, int a2);
int REGPARM2 take_int_int_regparm2(int a0, int a1);
int REGPARM2 take_int_int_int_int_regparm2(int a0, int a1, int a2, int a3);
int REGPARM2 take_wide_int_regparm2(long long a0, int a1);
int REGPARM2 take_int_wide_int_regparm2(int a0, long long a1, int a2);
int REGPARM2 take_one_int_regparm2(struct one a0, int a1);
int REGPARM2 take_int_pair_int_regparm2(int a0, struct pair a1, int a2);
int REGPARM2 take_int_pair_int_int_regparm2(int a0, struct pair a1, int a2, int a3);
int REGPARM2 take_pair_int_regparm2(struct pair a0, int a1);
int REGPARM2 take_double_int_regparm2(double a0, int a1);
int REGPARM2 take_wrapped_int_int_regparm2(struct wrapped a0, int a1, int a2);
int REGPARM2 take_triple_int_regparm2(struct triple a0, int a1);
int REGPARM2 take_int_triple_int_regparm2(int a0, struct triple a1, int a2);
int STDCALL1 take_int_int_stdcall1(int a0, int a1);
int STDCALL1 take_int_int_int_int_stdcall1(int a0, int a1, int a2, int a3);
int STDCALL1 take_wide_int_stdcall1(long long a0, int a1);
int STDCALL1 take_int_wide_int_stdcall1(int a0, long long a1, int a2);
int STDCALL1 take_one_int_stdcall1(struct one a0, int a1);
int STDCALL1 take_int_pair_int_stdcall1(int a0, struct pair a1, int a2);
int STDCALL1 take_int_pair_int_int_stdcall1(int a0, struct pair a1, int a2, int a3);
int STDCALL1 take_pair_int_stdcall1(struct pair a0, int a1);
int STDCALL1 take_double_int_stdcall1(double a0, int a1);
int STDCALL1 take_wrapped_int_int_stdcall1(struct wrapped a0, int a1, int a2);
int STDCALL1 take_triple_int_stdcall1(struct triple a0, int a1);
int STDCALL1 take_int_triple_int_stdcall1(int a0, struct triple a1, int a2);
int REGPARM0 take_complex_int_regparm0(_Complex float a0, int a1);
int REGPARM1 take_complex_int_regparm1(_Complex float a0, int a1);
int REGPARM2 take_complex_int_regparm2(_Complex float a0, int a1);
int STDCALL1 take_complex_int_stdcall1(_Complex float a0, int a1);
struct triple REGPARM1 make_triple(int a, int b, int c);
struct triple REGPARM1 make_triple_wide(long long a, int b);
int REGPARM1 apply(int (REGPARM1 *callback)(long long, int, int), int a);
