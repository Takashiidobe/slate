struct __attribute__((packed, aligned(2))) packed2 {
    char a;
    int b;
};

struct packed2 echo(struct packed2 value, int tail);
