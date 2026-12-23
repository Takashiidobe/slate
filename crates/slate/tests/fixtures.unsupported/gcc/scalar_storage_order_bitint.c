#include <stdio.h>

struct __attribute__((scalar_storage_order("big-endian"))) record {
  _BitInt(40) value;
};

int main(void) {
  struct record r = {-5};
  const unsigned char *bytes = (const unsigned char *)&r;
  for (unsigned i = 0; i < sizeof r; i++)
    printf("%02x", bytes[i]);
  printf(" %lld\n", (long long)r.value);
  return 0;
}
