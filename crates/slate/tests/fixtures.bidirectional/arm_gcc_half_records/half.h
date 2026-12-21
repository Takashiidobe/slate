typedef struct { _Float16 x, y; } Pair;
typedef struct { _Float16 a[3]; } Triple;
typedef struct { _Float16 a[4]; } Four;

Pair reverse(Pair x);
Triple three(void);
Four four(void);
int spill(Four a, Four b, Four c, Four d, Four e, Triple f, Pair g);
int partial(Four a, Four b, Four c, Pair d, Four e, Pair f);
