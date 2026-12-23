struct Packed {
    char a;
    int : 0;
    char b;
} __attribute__((packed));

struct Plain {
    char a;
    int : 0;
    char b;
};

union Tail {
    char a;
    long long : 0;
};

struct Outer {
    char pad;
    struct Packed packed;
    struct Plain plain;
    union Tail tail;
    char end;
};

struct Plain swap(struct Plain value);
int sum(struct Outer value);
int outer_size(void);
