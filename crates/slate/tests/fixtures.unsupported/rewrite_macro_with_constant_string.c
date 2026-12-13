#include <stdio.h>
#include <string.h>

#define IS_NONEMPTY(s) ((s) != NULL && (s)[0] != '\0')

int main(void) {
  const char *s = "hello";
  printf("%zu %d\n", strlen(s), IS_NONEMPTY(s));
  return 0;
}
