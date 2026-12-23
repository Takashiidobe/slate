// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu
#include <string.h>

struct Node {
  int value;
  struct Node *next;
};

int copies_keep_pointers(void) {
  struct Node a = {1, 0}, b = {2, &a}, c;
  memcpy(&c, &b, sizeof c);
  return c.next->value * 10 + c.value;
}
int moves_overlap(void) {
  int a[5] = {1, 2, 3, 4, 5};
  memmove(a + 1, a, 4 * sizeof(int));
  return a[0] * 1000 + a[1] * 100 + a[2] * 10 + a[4];
}
int fills(void) {
  int a[2];
  memset(a, 0x101, sizeof a);
  return a[1] == 0x01010101;
}
int compares(void) {
  return (memcmp("abc", "abd", 3) < 0) * 100 + (memcmp("abc", "abd", 2) == 0) * 10 + (memcmp("\xff", "\1", 1) > 0);
}
int searches(void) {
  const char *s = "hello";
  return (int)((char *)memchr(s, 'l', 5) - s) * 10 + (memchr(s, 'z', 5) == 0);
}
int copies_uninitialized_bytes(void) {
  int a[2], b[2];
  a[0] = 5;
  memcpy(b, a, sizeof a);
  return b[0];
}
int copies_nothing(void) {
  char *none = 0;
  memcpy(none, none, 0);
  return 1;
}

int overlapping_copy(void) {
  int a[5] = {1, 2, 3, 4, 5};
  memcpy(a + 1, a, 4 * sizeof(int));
  return a[0];
}
int copy_past_the_end(void) {
  char a[4], b[8] = {0};
  memcpy(a, b, 8);
  return a[0];
}
int compares_uninitialized(void) {
  char a[2], b[2] = {0};
  return memcmp(a, b, 2);
}
int fills_read_only(void) {
  static const int c = 1;
  memset((void *)&c, 0, sizeof c);
  return c;
}
int checked_copy(void) {
  char a[4], b[8] = {0};
  __builtin___memcpy_chk(a, b, 8, sizeof a);
  return a[0];
}

// CHECK: @copies_keep_pointers: return i32 12
// CHECK-NEXT: @moves_overlap: return i32 1124
// CHECK-NEXT: @fills: return i32 1
// CHECK-NEXT: @compares: return i32 111
// CHECK-NEXT: @searches: return i32 21
// CHECK-NEXT: @copies_uninitialized_bytes: return i32 5
// CHECK-NEXT: @copies_nothing: return i32 1
// CHECK-NEXT: @overlapping_copy: ub overlapping-copy in memcpy<ptr<void>> at line 46
// CHECK-NEXT: @copy_past_the_end: ub out-of-bounds in memcpy<ptr<void>> at line 51
// CHECK-NEXT: @compares_uninitialized: ub uninitialized-read in memcmp<i32> at line 56
// CHECK-NEXT: @fills_read_only: ub readonly-write in memset<ptr<void>> at line 60
// CHECK-NEXT: @checked_copy: abort
