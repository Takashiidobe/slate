#include <stdio.h>

struct pair { int x, y; };

static struct pair make(int v) {
  struct pair p = { v, v * 2 };
  return p;
}

static void bump(int *p) { *p += 1; }

// @check-fn-begin
static int scalars(int n) {
  int a;
  double d;
  struct pair p;
  printf("scalars %d\n", n);
  a = n * 3;
  d = a / 2.0;
  p = make(a);
  return a + (int)d + p.y;
}
// @check-fn-end

// @check-fn-begin
static int nested(int n) {
  int r;
  if (n > 2) {
    int t;
    t = n + 1;
    r = t * t;
    printf("nested %d\n", t);
  } else {
    r = 0;
  }
  return r;
}
// @check-fn-end

// @check-fn-begin
static int per_iteration(int n) {
  int sum = 0, i;
  for (i = 0; i < n; i++) {
    int sq;
    sq = i * i;
    sum += sq;
  }
  return sum;
}
// @check-fn-end

// @check-fn-begin
static int kept(int n) {
  int read_first;
  int twice;
  int addressed;
  int across_label;
  read_first = 0;
  printf("kept %d\n", read_first);
  read_first = n;
  twice = n;
  twice = twice + 1;
  addressed = n;
  bump(&addressed);
  across_label = n * 5;
  if (n > 100) goto out;
  n += across_label;
out:
  return read_first + twice + addressed + across_label + n;
}
// @check-fn-end

int main(void) {
  printf("%d %d %d %d %d\n", scalars(4), nested(3), nested(1), per_iteration(5), kept(2));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn scalars(n: i32) -> i32 {
// CHECK-NEXT:     println!("scalars {}", n);
// CHECK-NEXT:     let a: i32 = n * 3;
// CHECK-NEXT:     let d: f64 = (a as f64) / 2.0f64;
// CHECK-NEXT:     let p: pair = make(a);
// CHECK-NEXT:     a + (d as i32) + p.y
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn nested(n: i32) -> i32 {
// CHECK-NEXT:     let mut r: i32 = 0;
// CHECK-NEXT:     if n > 2 {
// CHECK-NEXT:         let t: i32 = n + 1;
// CHECK-NEXT:         r = t * t;
// CHECK-NEXT:         println!("nested {}", t);
// CHECK-NEXT:     } else {
// CHECK-NEXT:         r = 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     r
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn per_iteration(n: i32) -> i32 {
// CHECK-NEXT:     let mut sum: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let sq: i32 = i * i;
// CHECK-NEXT:         sum += sq;
// CHECK-NEXT:     }
// CHECK-NEXT:     sum
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn kept(mut n: i32) -> i32 {
// CHECK-NEXT:     let mut read_first: i32 = 0;
// CHECK-NEXT:     println!("kept {}", read_first);
// CHECK-NEXT:     read_first = n;
// CHECK-NEXT:     let mut twice: i32 = n;
// CHECK-NEXT:     twice = twice + 1;
// CHECK-NEXT:     let mut addressed: i32 = n;
// CHECK-NEXT:     bump(&mut addressed);
// CHECK-NEXT:     let across_label: i32 = n * 5;
// CHECK-NEXT:     if n <= 100 {
// CHECK-NEXT:         n += across_label;
// CHECK-NEXT:     }
// CHECK-NEXT:     read_first + twice + addressed + across_label + n
// CHECK: {{^}}}
// SLATE-FILECHECK-END
