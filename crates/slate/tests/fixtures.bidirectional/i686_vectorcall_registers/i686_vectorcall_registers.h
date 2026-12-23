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

#define VECTORCALL __attribute__((vectorcall))

int VECTORCALL take_int_int(int a0, int a1);
int VECTORCALL take_int_int_int(int a0, int a1, int a2);
int VECTORCALL take_wide_int(long long a0, int a1);
int VECTORCALL take_int_wide_int(int a0, long long a1, int a2);
int VECTORCALL take_wide_int_int(long long a0, int a1, int a2);
int VECTORCALL take_wide_wide_int(long long a0, long long a1, int a2);
int VECTORCALL take_chars_int(struct chars a0, int a1);
int VECTORCALL take_int_chars(int a0, struct chars a1);
int VECTORCALL take_int_pair(int a0, struct pair a1);
int VECTORCALL take_int_int_pair(int a0, int a1, struct pair a2);
int VECTORCALL take_double_int(double a0, int a1);
int VECTORCALL take_wide_double_int(long long a0, double a1, int a2);
int VECTORCALL take_double_int_int(double a0, int a1, int a2);
int VECTORCALL take_one_int(struct one a0, int a1);
int VECTORCALL take_one_int_int(struct one a0, int a1, int a2);
int VECTORCALL take_one_wide(struct one a0, long long a1);
