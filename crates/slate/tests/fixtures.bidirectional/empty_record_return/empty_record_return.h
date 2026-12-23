struct empty {};

union nested {
    struct {
    } a;
};

union zero_array {
    long a[0];
};

struct __attribute__((aligned(32))) aligned_zero {
    void *a[0];
};

typedef struct empty (*callback)(int);

struct empty plain(int x);
union nested through_union(int x, double y);
union zero_array through_array(struct empty e, int x);
struct aligned_zero through_aligned(int x);
struct empty falls_off(int x);
struct empty variadic(int count, ...);
struct empty from_macro(int x);
struct empty guarded(int x);
struct empty forward(int x);
int run(callback f, int x);
callback pick(void);
int last(void);
