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

int VECTORCALL take_int_pair_int(int a0, struct pair a1, int a2);
int VECTORCALL take_chars_int_int(struct chars a0, int a1, int a2);
int VECTORCALL take_mixed_int(struct mixed a0, int a1);
int VECTORCALL take_one_pair_int(struct one a0, struct pair a1, int a2);
int VECTORCALL take_int_one_int(int a0, struct one a1, int a2);
