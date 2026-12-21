#include <stdio.h>
#include "abi.h"

int caller_main(void) {
  struct packet p = {21};
  struct pair q = {7, 11};
  struct packet a = add(p, 3);
  struct pair b = shift(q, 2);
  printf("%g %g %g\n", a.value, b.x, b.y);
  struct triple t = {1, 2, 3};
  struct triple c = rotate(t);
  printf("%g %g %g\n", c.x, c.y, c.z);
  return 0;
}
