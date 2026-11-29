#define HEADER_CHECK(x) assert((x) > 0)

static inline int checked(int n) {
    assert(n > 0);
    HEADER_CHECK(n);
    return n + 1;
}
