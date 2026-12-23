// INTERP-ONLY
// INTERP-ARGS: -target x86_64-unknown-linux-gnu -D_GNU_SOURCE
#include <stdlib.h>
#include <string.h>

int grows(void) {
  int *p = malloc(2 * sizeof *p);
  p[0] = 4;
  p[1] = 2;
  p = realloc(p, 4 * sizeof *p);
  p[3] = 1;
  int r = p[0] * 100 + p[1] * 10 + p[3];
  free(p);
  return r;
}
int zeroed(void) {
  int *p = calloc(3, sizeof *p);
  int r = p[0] + p[2] + 1;
  free(p);
  free(0);
  return r;
}
int duplicates(void) {
  char *s = strdup("text");
  int r = (int)strlen(s) * 10 + (s[1] == 'e');
  free(s);
  return r;
}
int too_many_elements(void) { return calloc((size_t)-1, 16) == 0; }
int aligned(void) {
  void *p = aligned_alloc(256, 256);
  int r = (size_t)p % 256 == 0;
  free(p);
  return r;
}

int uninitialized(void) {
  int *p = malloc(4);
  return *p;
}
int after_free(void) {
  int *p = malloc(4);
  *p = 1;
  free(p);
  return *p;
}
int double_free(void) {
  int *p = malloc(4);
  free(p);
  free(p);
  return 0;
}
int free_of_local(void) {
  int x;
  free(&x);
  return 0;
}
int free_of_interior(void) {
  char *p = malloc(4);
  free(p + 1);
  return 0;
}
int exits(void) { exit(3); }

// CHECK: @grows: return i32 421
// CHECK-NEXT: @zeroed: return i32 1
// CHECK-NEXT: @duplicates: return i32 41
// CHECK-NEXT: @too_many_elements: return i32 1
// CHECK-NEXT: @aligned: return i32 1
// CHECK-NEXT: @uninitialized: ub uninitialized-read in read<i32> at line 39
// CHECK-NEXT: @after_free: ub use-after-scope in deref<ptr<i32>> at line 45
// CHECK-NEXT: @double_free: ub use-after-scope in free<void> at line 50
// CHECK-NEXT: @free_of_local: ub invalid-free in free<void> at line 55
// CHECK-NEXT: @free_of_interior: ub invalid-free in free<void> at line 60
// CHECK-NEXT: @exits: exit 3
