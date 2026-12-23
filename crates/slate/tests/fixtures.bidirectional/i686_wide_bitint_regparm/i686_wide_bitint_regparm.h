typedef _BitInt(65) wide;
typedef unsigned _BitInt(200) wider;
typedef _BitInt(64) narrow;
typedef int (*visitor)(int, wide, int);

int take_wide(wide value, int tail);
int take_mixed(int lead, wider value, narrow small, wide last, int tail);
wide make_wide(int lead, wide value);
int modify(wide value);
int visit(visitor function, wide value);
visitor pick(void);
