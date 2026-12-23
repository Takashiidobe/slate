#define MS __attribute__((ms_abi))

struct empty {};

struct __attribute__((packed)) no_elements {
    long long a[0];
};

union nothing {
    struct empty a;
    int b[0];
};

typedef struct empty MS (*step)(long, struct empty, int);

MS struct empty plain(long first, struct empty value, int tail);
MS struct no_elements array(long first, struct no_elements value, double tail);
MS union nothing none(long first, union nothing value, int a, int b, int c);
int total(void);
int drive(step callback);
