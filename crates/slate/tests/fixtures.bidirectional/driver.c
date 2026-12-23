#include <stdio.h>

int caller_main(void);

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);
    return caller_main();
}
