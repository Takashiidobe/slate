#include "darwin_vector_pcs_argument.h"

__attribute__((aarch64_vector_pcs)) long pick(long first, struct Wide value) {
    return first * 100 + value.a * 10 + value.b;
}
