#include "../abi.h"
#include "dylink.h"

EXPORT __attribute__((preserve_none)) int combine(int high, int low) {
  return high * 10 + low;
}

EXPORT int call_cb(pair_fn *f) { return f(4, 2); }
