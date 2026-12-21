__attribute__((aarch64_sve_pcs)) int increment(int x) {
    return x + 1;
}

int main(void) {
    return increment(41) != 42;
}
