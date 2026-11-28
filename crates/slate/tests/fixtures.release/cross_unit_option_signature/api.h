struct T {
    int value;
};

int put_length(int *out, const char *name);
int put_sum(int *out, const int *values, int count);
int tagged(struct T **item, const char *name);
