#include <stdio.h>

#include "regparm_registers.h"

static int local(int a, struct pair b, int c) {
    return a + b.a * 10 + b.b * 100 + c * 1000;
}

int caller_main(void) {
    struct pair pair = {3, 4};
    struct pair result = result_pointer(1, 2, 3);
    printf("result_pointer %d %d\n", result.a, result.b);
    printf("straddles %d\n", straddles(1, 2, pair, 5));
    printf("wide %d\n", wide(0x100000002LL, 3, 4));
    printf("wide_straddles %d\n", wide_straddles(1, 2, 0x300000004LL, 5));
    printf("small %d\n", small((struct three){{1, 2, 3}}, 0x400000005LL, 6));
    printf("all_registers %d\n", all_registers((struct triple){1, 2, 3}, 4));
    printf("on_stack %d\n", on_stack((struct four){{1, 2, 3, 4}}, 5));
    printf("float_record %d\n", float_record((struct wrapped){0.5f}, 2, 3, 4));
    printf("padded_record %d\n", padded_record((struct padded){0.5f}, 2, 3));
    printf("union_argument %d\n", union_argument((union either){1}, 1.0, pair, 5));
    printf("complex_argument %d\n", complex_argument(1.0f + 2.0fi, 3, 4));
    printf("stdcall_pair %d\n", stdcall_pair(pair, 5, 6));
    printf("apply %d\n", apply(local, 1));
    return 0;
}
