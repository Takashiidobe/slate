#define HALF_RECORDS(X) \
    X(1) X(2) X(3) X(4) X(5) X(6) X(7) X(8) X(9) X(10) X(11) X(12)

#define DECLARE(n) \
    struct half##n { _Float16 a[n]; }; \
    struct half##n shift##n(struct half##n x, int delta);
HALF_RECORDS(DECLARE)

struct pair { _Float16 a, b; };
struct pair swap(struct pair x);
