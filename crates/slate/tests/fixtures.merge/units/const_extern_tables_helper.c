struct desc {
    const int *bits;
    int count;
};

const int lengths[] = {3, 5, 8, 13};
const char *const names[3] = {"lit", "len", "dist"};
const struct desc length_desc = {lengths, 4};
const int limit = 29;
