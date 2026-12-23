struct Wide {
    long a, b;
} __attribute__((aligned(16)));

__attribute__((aarch64_vector_pcs)) long pick(long first, struct Wide value);
