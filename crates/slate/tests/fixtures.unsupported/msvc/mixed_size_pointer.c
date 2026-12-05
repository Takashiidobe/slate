#include <stdio.h>
#include <string.h>

#ifdef _WIN64
#define FOREIGN __ptr32
#else
#define FOREIGN __ptr64
#endif

struct Entry {
  int *FOREIGN p;
  int tag;
};

int main(void) {
  struct Entry entries[2];
  unsigned char bytes[sizeof entries];
  memset(entries, 0, sizeof entries);
  entries[1].tag = 0x11223344;
  memcpy(bytes, entries, sizeof entries);
  printf("%u %u\n", (unsigned)sizeof(struct Entry), (unsigned)sizeof entries[0].p);
  printf("%d\n", (int)((char *)&entries[1] - (char *)&entries[0]));
  for (unsigned i = 0; i < sizeof bytes; i++)
    printf("%02x", bytes[i]);
  printf("\n");
  return 0;
}
