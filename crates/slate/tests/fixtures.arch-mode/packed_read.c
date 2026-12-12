struct __attribute__((packed)) header {
    unsigned char tag;
    unsigned int length;
};

static unsigned int length_of(const struct header *h) {
    return h->length;
}

int main(void) {
    struct header h = {1, 41};
    return (int)length_of(&h) + h.tag;
}
