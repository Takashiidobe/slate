typedef double Vec __attribute__((vector_size(32)));

struct Gap {
    char pad;
    Vec value;
    char end;
};

double total(const struct Gap *items);
