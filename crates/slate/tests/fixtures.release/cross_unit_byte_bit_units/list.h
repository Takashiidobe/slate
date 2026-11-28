struct list {
    long len;
    int fill : 16;
    unsigned compress : 16;
    unsigned count : 4;
};

struct wide {
    int id;
    unsigned _BitInt(200) value : 150;
    unsigned tag : 5;
};

extern struct list shared_list;

int list_mark(struct list **ref, const char *name);
int list_fill(const struct list *list);
int wide_bump(struct wide *wide, const char *name);
