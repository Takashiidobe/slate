#include <stdio.h>
#include "dylink.h"
#include "dylink_path.h"
#include "../abi.h"

static int check_callback(struct packet p, double tail) {
  return p.value == 21 && tail == 99;
}

int main(void) {
  void *lib = dl_open(DEP_PATH);
  if (!lib)
    return 1;
  check_fn check = (check_fn)dl_sym(lib, "check");
  int (*invoke)(check_fn) = (int (*)(check_fn))dl_sym(lib, "invoke");
  if (!check || !invoke)
    return 2;
  struct packet p = {21};
  printf("call=%d\n", check(p, 99));
  printf("callback=%d\n", invoke(check_callback));
  return dl_close(lib) ? 0 : 3;
}
