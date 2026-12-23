struct single {
    long double a;
};

struct pair {
    long double a;
    int b;
};

struct small {
    int a;
    int b;
};

struct empty {};

struct single echo_single(int head, struct single value, int tail);
struct pair echo_pair(int head, struct pair value, int tail);
struct small echo_small(long double head, struct small value, int tail);
struct empty echo_empty(long double head, struct empty value, int tail);
struct single sum(struct single first, int count, ...);
