struct __attribute__((packed)) one {
    float a;
};

struct pair {
    int a, b;
};

struct one __attribute__((stdcall)) scale(struct one value, int by);
struct pair swap(struct pair value, int add);
long double widen(int head, long double value, int tail);
long double apply(long double (*callback)(int, long double, int), long double value);
int narrow(long double value, int a, int b, int c, int d);
