struct item {
    int n;
    int k;
};

int item_get(const struct item *p);
int item_set(struct item *p, int v);
int item_maybe(struct item *p);
int item_sum(const int *values, int count);
int user(struct item *p);

#define GET(p) item_get(p)
#define SET(p, v) item_set((p), (v))
#define MAYBE(p) item_maybe(p)
#define SUM(values, count) item_sum((values), (count))
