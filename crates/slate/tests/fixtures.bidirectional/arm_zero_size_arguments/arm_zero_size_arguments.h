typedef struct {
    long long zero[0];
} plain;

typedef struct __attribute__((aligned(2))) {
    long long zero[0];
} lowered;

typedef struct {
    double zero[0];
} doubles;

typedef struct {
    int zero[0];
} words;

int plain_one(int a0, plain value, int tail);
int plain_three(int a0, int a1, int a2, plain value, int tail);
int plain_four(int a0, int a1, int a2, int a3, plain value, int tail);
int plain_five(int a0, int a1, int a2, int a3, int a4, plain value, int tail);
int lowered_one(int a0, lowered value, int tail);
int lowered_three(int a0, int a1, int a2, lowered value, int tail);
int lowered_four(int a0, int a1, int a2, int a3, lowered value, int tail);
int lowered_five(int a0, int a1, int a2, int a3, int a4, lowered value, int tail);
int doubles_one(int a0, doubles value, int tail);
int doubles_three(int a0, int a1, int a2, doubles value, int tail);
int doubles_four(int a0, int a1, int a2, int a3, doubles value, int tail);
int doubles_five(int a0, int a1, int a2, int a3, int a4, doubles value, int tail);
int words_one(int a0, words value, int tail);
int words_three(int a0, int a1, int a2, words value, int tail);
int words_four(int a0, int a1, int a2, int a3, words value, int tail);
int words_five(int a0, int a1, int a2, int a3, int a4, words value, int tail);
