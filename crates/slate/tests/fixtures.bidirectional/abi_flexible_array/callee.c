#include "abi.h"

struct packet add(struct packet p, double delta) {
  p.value += delta;
  return p;
}

struct pair shift(struct pair p, double delta) {
  p.x += delta;
  p.y -= delta;
  return p;
}

struct triple rotate(struct triple p) {
  struct triple result = {p.y, p.z, p.x};
  return result;
}
