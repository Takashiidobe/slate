int choose(int x, unsigned char shift) {
    int y = x << (unsigned)shift;
    if (x < 0) {
        int z = ~x;
        return z;
    }
    return x ? x : y;
}

// CHECK: valid
