#include <stdio.h>

#include "darwin_vector_pcs_argument.h"

int caller_main(void) {
    printf("%ld\n", pick(1, (struct Wide){2, 3}));
    return 0;
}
