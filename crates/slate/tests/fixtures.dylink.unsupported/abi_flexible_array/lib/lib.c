#include "dylink.h"
#include "../abi.h"

EXPORT int check(struct packet p, double tail) {
  return p.value == 21 && tail == 99;
}

EXPORT int invoke(check_fn fn) {
  struct packet p = {21};
  return fn(p, 99);
}
