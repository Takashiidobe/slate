#include <stdio.h>
#include "dylink.h"
#include "dylink_path.h"
#include "../abi.h"

static int check_callback(struct packet p, double tail) {
  return p.value == 21 && tail == 99;
}

static struct packet make_callback(double value) {
  struct packet p = {value + 1};
  return p;
}

int main(void) {
  void *lib = dl_open(DEP_PATH);
  if (!lib)
    return 1;
  check_fn check = (check_fn)dl_sym(lib, "check");
  int (*invoke)(check_fn) = (int (*)(check_fn))dl_sym(lib, "invoke");
  make_fn make = (make_fn)dl_sym(lib, "make");
  double (*invoke_make)(make_fn) = (double (*)(make_fn))dl_sym(lib, "invoke_make");
  if (!check || !invoke || !make || !invoke_make)
    return 2;
  struct packet p = {21};
  printf("call=%d\n", check(p, 99));
  printf("callback=%d\n", invoke(check_callback));
  printf("make=%g\n", make(4).value);
  printf("make_callback=%g\n", invoke_make(make_callback));
  return dl_close(lib) ? 0 : 3;
}
