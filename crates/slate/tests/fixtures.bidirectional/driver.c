#include <stdio.h>

int caller_main(void);

// libc keeps its own convention when the fixture is built with -mregparm
#if defined(__i386__) && !defined(_WIN32)
__attribute__((regparm(0))) int libc_setvbuf(FILE *, char *, int, size_t) __asm__("setvbuf");
#else
#define libc_setvbuf setvbuf
#endif

int main(void) {
    libc_setvbuf(stdout, NULL, _IONBF, 0);
    return caller_main();
}
