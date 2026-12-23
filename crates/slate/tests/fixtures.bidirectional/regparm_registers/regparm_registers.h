struct three {
    char a[3];
};

struct pair {
    int a, b;
};

struct triple {
    int a, b, c;
};

struct four {
    int a[4];
};

struct wrapped {
    float a;
};

struct __attribute__((aligned(8))) padded {
    float a;
};

union either {
    int a;
    float b;
};

struct pair result_pointer(int a, int b, int c);
int straddles(int a, int b, struct pair c, int d);
int wide(long long a, int b, int c);
int wide_straddles(int a, int b, long long c, int d);
int small(struct three a, long long b, int c);
int all_registers(struct triple a, int b);
int on_stack(struct four a, int b);
int float_record(struct wrapped a, int b, int c, int d);
int padded_record(struct padded a, int b, int c);
int union_argument(union either a, double b, struct pair c, int d);
int complex_argument(_Complex float a, int b, int c);
int __attribute__((stdcall)) stdcall_pair(struct pair a, int b, int c);
int apply(int (*callback)(int, struct pair, int), int a);
