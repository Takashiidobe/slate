// { dg-options "-O2 -fno-delete-null-pointer-checks" }
#include <stdio.h>

struct bio {
    int status;
};

struct payload;

static inline struct payload *bio_integrity(struct bio *bio) {
    (void)bio;
    return NULL;
}

void integrity_free(struct bio *bio);

static void end_io(struct bio *bio) {
    bio->status = 1;
    if (bio_integrity(bio))
        integrity_free(bio);
}

static int checked_after_use(int *p, int fallback) {
    int value = *p;
    printf("read %d\n", value);
    if (!p)
        return fallback;
    return value;
}

int main(void) {
    struct bio bio = {0};
    int x = 5;
    end_io(&bio);
    printf("%d %d\n", bio.status, checked_after_use(&x, -1));
    return 0;
}
