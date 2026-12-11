#include <stdio.h>

int helper(void) {
    return 7;
}

__attribute__((weak)) int main(void) {
    printf("weak main\n");
    return 1;
}
