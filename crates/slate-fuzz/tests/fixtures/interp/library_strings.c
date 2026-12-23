// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu -D_GNU_SOURCE
#include <string.h>

static int same(const char *a, const char *b) { return strcmp(a, b) == 0; }

int lengths(void) { return (int)strlen("hello") * 10 + (int)strnlen("hello", 3); }
int comparisons(void) {
  return (strcmp("a", "b") < 0) * 1000 + (strcmp("ab", "a") > 0) * 100 + (strncmp("abc", "abd", 2) == 0) * 10 + same("", "");
}
int characters(void) {
  const char *s = "a.b.c";
  return (int)(strchr(s, '.') - s) * 1000 + (int)(strrchr(s, '.') - s) * 100 + (int)(strchr(s, 0) - s) * 10 + (strchr(s, 'z') == 0);
}
int copying(void) {
  char a[8], b[8], c[4];
  strcpy(a, "one");
  char *end = stpcpy(b, "four");
  strncpy(c, "xy", 4);
  return same(a, "one") * 1000 + (int)(end - b) * 100 + (c[1] == 'y') * 10 + (c[3] == 0);
}
int appending(void) {
  char a[16] = "ab";
  strcat(a, "cd");
  strncat(a, "efgh", 2);
  return same(a, "abcdef");
}
int finding(void) {
  const char *s = "hello world";
  return (int)(strstr(s, "wor") - s) * 1000 + (int)strspn(s, "leh") * 100 + (int)strcspn(s, " ") * 10 + (*strpbrk(s, "wr") == 'w') +
         (strstr(s, "xyz") == 0);
}
int unterminated(void) {
  char a[3] = {'a', 'b', 'c'};
  return (int)strlen(a);
}
int bounded_unterminated(void) {
  char a[3] = {'a', 'b', 'c'};
  return (int)strnlen(a, 3);
}
int destination_too_small(void) {
  char a[3];
  strcpy(a, "abc");
  return a[0];
}

// CHECK: @lengths: return i32 53
// CHECK-NEXT: @comparisons: return i32 1111
// CHECK-NEXT: @characters: return i32 1351
// CHECK-NEXT: @copying: return i32 1411
// CHECK-NEXT: @appending: return i32 1
// CHECK-NEXT: @finding: return i32 6452
// CHECK-NEXT: @unterminated: ub out-of-bounds in strlen<u64> at line 35
// CHECK-NEXT: @bounded_unterminated: return i32 3
// CHECK-NEXT: @destination_too_small: ub out-of-bounds in strcpy<ptr<i8>> at line 43
