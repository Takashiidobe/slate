#include "../abi.h"
#include "dylink.h"

EXPORT int call_cb(step_fn *f, int a, int b, int c, int d) {
  int r = f(1);
  return r + a + b * 2 + c * 3 + d * 4;
}
