#include <stdio.h>

#include "arm_zero_size_arguments.h"

int caller_main(void) {
    plain plain_value = {};
    lowered lowered_value = {};
    doubles doubles_value = {};
    words words_value = {};
    printf("plain one %d\n", plain_one(1, plain_value, 42));
    printf("plain three %d\n", plain_three(1, 2, 3, plain_value, 42));
    printf("plain four %d\n", plain_four(1, 2, 3, 4, plain_value, 42));
    printf("plain five %d\n", plain_five(1, 2, 3, 4, 5, plain_value, 42));
    printf("lowered one %d\n", lowered_one(1, lowered_value, 42));
    printf("lowered three %d\n", lowered_three(1, 2, 3, lowered_value, 42));
    printf("lowered four %d\n", lowered_four(1, 2, 3, 4, lowered_value, 42));
    printf("lowered five %d\n", lowered_five(1, 2, 3, 4, 5, lowered_value, 42));
    printf("doubles one %d\n", doubles_one(1, doubles_value, 42));
    printf("doubles three %d\n", doubles_three(1, 2, 3, doubles_value, 42));
    printf("doubles four %d\n", doubles_four(1, 2, 3, 4, doubles_value, 42));
    printf("doubles five %d\n", doubles_five(1, 2, 3, 4, 5, doubles_value, 42));
    printf("words one %d\n", words_one(1, words_value, 42));
    printf("words three %d\n", words_three(1, 2, 3, words_value, 42));
    printf("words four %d\n", words_four(1, 2, 3, 4, words_value, 42));
    printf("words five %d\n", words_five(1, 2, 3, 4, 5, words_value, 42));
    return 0;
}
