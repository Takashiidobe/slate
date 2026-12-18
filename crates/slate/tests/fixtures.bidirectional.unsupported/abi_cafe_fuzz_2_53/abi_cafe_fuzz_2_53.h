typedef union __attribute__((aligned(16))) { double a; int b; enum { c_lo, c_hi = 255 } c; } T;

T test0(T x, int tail);
