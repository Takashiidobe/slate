#include <stdio.h>

#include "reg_struct_return_union.h"

int caller_main(void) {
    printf("%.2f\n", make_real(1).a);
    printf("%.2f\n", make_wide(2).a);
    printf("%.2f\n", make_holder(3).a.a);
    return 0;
}
