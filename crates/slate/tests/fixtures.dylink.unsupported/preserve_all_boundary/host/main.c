#include "../abi.h"
#include "dylink.h"
#include "dylink_path.h"
#include <stdio.h>

static char sink[64];

static __attribute__((preserve_all)) int step(int value) {
  return snprintf(sink, sizeof sink, "%d %d %d %d %d", value, 100, 200, 300, 400);
}

int main(void) {
  void *lib = dl_open(DEP_PATH);
  if (!lib) return 1;
  int (*call_cb)(step_fn *, int, int, int, int) =
      (int (*)(step_fn *, int, int, int, int))dl_sym(lib, "call_cb");
  if (!call_cb) return 2;
  printf("%d\n", call_cb(step, 1, 2, 3, 4));
  dl_close(lib);
  return 0;
}
