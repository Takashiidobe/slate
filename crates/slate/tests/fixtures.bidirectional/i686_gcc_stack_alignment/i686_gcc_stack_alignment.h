typedef float floats __attribute__((vector_size(16)));
typedef _Complex float quad_complex __attribute__((mode(TC)));

typedef struct {
    __float128 value;
    int tag;
} quad_record;

typedef struct {
    floats value;
} vector_record;

typedef struct __attribute__((aligned(16))) {
    int value;
} aligned_int;

#define STDCALL __attribute__((stdcall))

int quad_argument(int lead, quad_record value, int tail);
int vector_argument(int lead, vector_record value, int tail);
int complex_argument(double lead, quad_complex value, int tail);
int aligned_argument(int lead, aligned_int value, int tail);
int mixed(short a, vector_record b, char c, quad_record d, __float128 e, int f);
quad_record quad_result(int lead, quad_record value);
__float128 scalar_result(int lead, __float128 value);
STDCALL int popped(int lead, __float128 value, short tail);
STDCALL int popped_record(int lead, vector_record value, short tail);
STDCALL __float128 popped_result(int lead, __float128 value);
