#include <intrin.h>

__m64 add(__m64 a, __m64 b) { return _m_pfadd(a, b); }
void leave(void) { _m_femms(); }
int convert(float f) { return _m_to_int(_m_pf2id(_m_from_float(f))); }
void prefetch(void *p) { _m_prefetchw(p); }
__m64 mmx(__m64 a, __m64 b) { return _m_paddw(a, b); }
