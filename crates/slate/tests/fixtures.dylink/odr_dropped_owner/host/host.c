#include <stdio.h>
#include "dylink.h"
#include "dylink_path.h"

typedef int (*add_fn)(int, int);

const char *format_sum(int value);

int main(void) {
  void *lib = dl_open(DEP_PATH);
  if (!lib) {
    printf("open failed\n");
    return 1;
  }
  add_fn add = (add_fn)dl_sym(lib, "plug_add");
  if (!add) {
    printf("resolve failed\n");
    return 2;
  }
  printf("%s\n", format_sum(add(2, 3)));
  return 0;
}
