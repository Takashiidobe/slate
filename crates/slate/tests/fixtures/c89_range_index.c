#include <stdio.h>

// @check-fn-begin
static int reused(const int *a, int n) {
  int i, s = 0;
  for (i = 0; i < n; i++) s += a[i];
  for (i = 1; i < n; i++) s -= a[i - 1];
  return s;
}
// @check-fn-end

// @check-fn-begin
static int grid(int n) {
  int i, j, t = 0;
  for (i = 0; i < n; i++)
    for (j = i; j < n; j++) t += i * j;
  for (j = 0; j < 2; j++) t += j;
  return t;
}
// @check-fn-end

// @check-fn-begin
static int initialized(int n) {
  int i = 0, t = 0;
  for (i = 0; i < n; i++) t += i;
  for (t += 1, i = 2; i < n; i++) t += i;
  return t;
}
// @check-fn-end

// @check-fn-begin
static int rerun(int n) {
  int i, k = 0, t = 0;
  while (k < 3) {
    for (i = 0; i < n; i++) t += i + k;
    k++;
  }
  return t;
}
// @check-fn-end

// @check-fn-begin
static int read_after(int n) {
  int i, t = 0;
  for (i = 0; i < n; i++) t += i;
  return t + i;
}
// @check-fn-end

// @check-fn-begin
static int start_reads_index(int n) {
  int i = 3, t = 0;
  for (i = i + 1; i < n; i++) t += i;
  return t;
}
// @check-fn-end

// @check-fn-begin
static int prefix_reads_index(int n) {
  int i = 0, j = 0, t = 0;
  for (i = 0; i < n; i++) t += i;
  for (j = i, i = 0; i < n; i++) t += i + j;
  return t;
}
// @check-fn-end

int main(void) {
  int a[5] = {1, 2, 3, 4, 5};
  printf("%d %d %d %d\n", reused(a, 5), grid(4), initialized(5), rerun(4));
  printf("%d %d %d\n", read_after(6), start_reads_index(7), prefix_reads_index(5));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn reused(a: &[i32]) -> i32 {
// CHECK-NEXT:     let n: i32 = a.len() as i32;
// CHECK-NEXT:     let mut s: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         s += a[i as usize];
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 1..n {
// CHECK-NEXT:         s -= a[(i - 1) as usize];
// CHECK-NEXT:     }
// CHECK-NEXT:     s
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn grid(n: i32) -> i32 {
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         for j in i..n {
// CHECK-NEXT:             t += i * j;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     for j in 0i32..2i32 {
// CHECK-NEXT:         t += j;
// CHECK-NEXT:     }
// CHECK-NEXT:     t
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn initialized(n: i32) -> i32 {
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         t += i;
// CHECK-NEXT:     }
// CHECK-NEXT:     t += 1;
// CHECK-NEXT:     for i in 2..n {
// CHECK-NEXT:         t += i;
// CHECK-NEXT:     }
// CHECK-NEXT:     t
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn rerun(n: i32) -> i32 {
// CHECK-NEXT:     let mut k: i32 = 0;
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     while k < 3 {
// CHECK-NEXT:         for i in 0..n {
// CHECK-NEXT:             t += i + k;
// CHECK-NEXT:         }
// CHECK-NEXT:         k += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     t
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn read_after(n: i32) -> i32 {
// CHECK-NEXT:     let mut i: i32 = 0;
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     i = 0;
// CHECK-NEXT:     while i < n {
// CHECK-NEXT:         t += i;
// CHECK-NEXT:         i += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     t + i
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn start_reads_index(n: i32) -> i32 {
// CHECK-NEXT:     let mut i: i32 = 3;
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     i = i + 1;
// CHECK-NEXT:     while i < n {
// CHECK-NEXT:         t += i;
// CHECK-NEXT:         i += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     t
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn prefix_reads_index(n: i32) -> i32 {
// CHECK-NEXT:     let mut i: i32 = 0;
// CHECK-NEXT:     let mut j: i32 = 0;
// CHECK-NEXT:     let mut t: i32 = 0;
// CHECK-NEXT:     i = 0;
// CHECK-NEXT:     while i < n {
// CHECK-NEXT:         t += i;
// CHECK-NEXT:         i += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     j = i;
// CHECK-NEXT:     i = 0;
// CHECK-NEXT:     while i < n {
// CHECK-NEXT:         t += i + j;
// CHECK-NEXT:         i += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     t
// CHECK: {{^}}}
// SLATE-FILECHECK-END
