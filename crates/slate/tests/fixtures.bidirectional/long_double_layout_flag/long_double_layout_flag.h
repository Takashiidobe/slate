struct tagged {
    char tag;
    long double value;
};

int is_one(double value);
float halve(float value);
long double scale(int by, long double value);
long double sum(struct tagged *values, int count);
