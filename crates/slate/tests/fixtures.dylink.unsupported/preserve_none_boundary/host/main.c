#include "../abi.h"
#include "dylink.h"
#include "dylink_path.h"
#include <stdio.h>

static __attribute__((preserve_none)) int subtract(int high, int low) {
  return high - low;
}

int main(void) {
  void *lib = dl_open(DEP_PATH);
  if (!lib) return 1;
  pair_fn *combine = (pair_fn *)dl_sym(lib, "combine");
  int (*call_cb)(pair_fn *) = (int (*)(pair_fn *))dl_sym(lib, "call_cb");
  if (!combine || !call_cb) return 2;
  printf("%d\n", combine(3, 7));
  printf("%d\n", call_cb(subtract));
  dl_close(lib);
  return 0;
}
