typedef float quad __attribute__((vector_size(16)));
typedef float pair __attribute__((vector_size(8)));

typedef struct {
    quad a, b;
} two_quads;

typedef struct {
    pair a, b, c;
} three_pairs;

typedef struct {
    quad a;
    int b;
} mixed;

float take_quads(float lead, two_quads value, float tail);
float take_pairs(float lead, three_pairs value, float tail);
int take_mixed(int lead, mixed value, int tail);
float exhausted(two_quads a, two_quads b, two_quads c, float tail);
two_quads make_quads(float lead);
three_pairs make_pairs(float lead);
float visit(float (*function)(float, two_quads, float), two_quads value);
