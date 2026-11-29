#include <stdio.h>

#define FLAG 0x40

// @check-fn-begin
static int labels(int c) {
  switch (c) {
  case 0x10:
    return 1;
  case 'a':
    return 2;
  case -0x20:
    return 3;
  case FLAG:
    return 4;
  case 0x50 ... 0x5f:
    return 5;
  case 0x60:
  case 0x62:
    return 6;
  case 0x70:
  case 0x71:
  case 0x72:
    return 7;
  case -0x2:
  case -0x1:
  case 0x0:
    return 8;
  case 0x30 ... 57:
    return 9;
  case 017:
    return 10;
  }
  return 0;
}
// @check-fn-end

// @check-fn-begin
static int wide_labels(unsigned long long x) {
  switch (x) {
  case 0xFFFFFFFFFFFFFFFFull:
    return 1;
  case 0x8000000000000000ull:
    return 2;
  }
  return 0;
}
// @check-fn-end

// @check-fn-begin
static int characters(int c) {
  if (c >= 'a' && c <= 'z')
    return c - 'a' + 'A';
  if (c < '0' || c == '\n')
    return '\0';
  return c == '\377' ? -'b' : 'ab';
}
// @check-fn-end

// @check-fn-begin
static long long negated(int c) {
  long long wide = -0x10;
  int low = -0x7fffffff;
  unsigned wrapped = -0x1;
  return c == -0x20 ? wide + low : (long long)wrapped + -017;
}
// @check-fn-end

// @check-fn-begin
static int indices(int *p, const char *s) {
  static int table[0x20] = {1, 2, 3};
  return table[0x1] + p[0x2] + *(p + 0x3) + *(p + 010 - 0x4) + s['\1'] +
         *(s + '\2');
}
// @check-fn-end

// @check-fn-begin
static double floats(double x, float y) {
  return x * 1e10 + 1.5E-3 + .5e3 + 1.e2 + 0x1p-3 + 1.50 + y * 1e-7f +
         1e22 + 6.02214076e23;
}
// @check-fn-end

int main(void) {
  int values[] = {1, 2, 3, 4, 5, 6, 7, 8};
  int probes[] = {0x10, 'a', -0x20, 0x40, 0x55, 0x60, 0x61, 0x62, 0x70,
                  0x71, 0x72, -2,    -1,   0,    0x35, 15,   99};
  for (unsigned i = 0; i < sizeof probes / sizeof *probes; i++)
    printf("%d ", labels(probes[i]));
  printf("\n%d %d %d\n", wide_labels(~0ull), wide_labels(1ull << 63),
         wide_labels(3));
  printf("%d %d %d %d\n", characters('q'), characters('\n'), characters('7'),
         characters(-1));
  printf("%lld %lld\n", negated(-32), negated(1));
  printf("%d\n", indices(values, "xyz"));
  printf("%.17g\n", floats(1.25, 2.5f));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn labels(c: i32) -> i32 {
// CHECK-NEXT:     match c {
// CHECK-NEXT:         0x10 => {
// CHECK-NEXT:             return 1;
// CHECK-NEXT:         }
// CHECK-NEXT:         97 => {
// CHECK-NEXT:             return 2;
// CHECK-NEXT:         }
// CHECK-NEXT:         -0x20 => {
// CHECK-NEXT:             return 3;
// CHECK-NEXT:         }
// CHECK-NEXT:         0x40 => {
// CHECK-NEXT:             return 4;
// CHECK-NEXT:         }
// CHECK-NEXT:         0x50..=0x5f => {
// CHECK-NEXT:             return 5;
// CHECK-NEXT:         }
// CHECK-NEXT:         0x60 | 0x62 => {
// CHECK-NEXT:             return 6;
// CHECK-NEXT:         }
// CHECK-NEXT:         0x70..=0x72 => {
// CHECK-NEXT:             return 7;
// CHECK-NEXT:         }
// CHECK-NEXT:         -0x2..=0x0 => {
// CHECK-NEXT:             return 8;
// CHECK-NEXT:         }
// CHECK-NEXT:         0x30..=57 => {
// CHECK-NEXT:             return 9;
// CHECK-NEXT:         }
// CHECK-NEXT:         0o17 => {
// CHECK-NEXT:             return 10;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {}
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn wide_labels(x: u64) -> i32 {
// CHECK-NEXT:     match x {
// CHECK-NEXT:         0xffffffffffffffff => {
// CHECK-NEXT:             return 1;
// CHECK-NEXT:         }
// CHECK-NEXT:         0x8000000000000000 => {
// CHECK-NEXT:             return 2;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {}
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn characters(c: i32) -> i32 {
// CHECK-NEXT:     if c >= (b'a' as i32) && c <= (b'z' as i32) {
// CHECK-NEXT:         return c - (b'a' as i32) + (b'A' as i32);
// CHECK-NEXT:     }
// CHECK-NEXT:     if c < (b'0' as i32) || c == (b'\n' as i32) {
// CHECK-NEXT:         return b'\0' as i32;
// CHECK-NEXT:     }
// CHECK-NEXT:     if c == -1 { -98 } else { 24930 }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn negated(c: i32) -> i64 {
// CHECK-NEXT:     let wide: i64 = -0x10;
// CHECK-NEXT:     let low: i32 = -0x7fffffff;
// CHECK-NEXT:     let wrapped: u32 = 4294967295;
// CHECK-NEXT:     if c == -0x20 { wide + (low as i64) } else { (wrapped as i64) + -0o17 }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn indices(p: &[i32], s: *const i8) -> i32 {
// CHECK-NEXT:     (unsafe { table.0[0x1] }) + p[0x2] + p[0x3]
// CHECK-NEXT:         + unsafe { *(p.as_ptr() as *mut i32).add(0o10).sub(0x4) }
// CHECK-NEXT:         + unsafe { *s.add(1) as i32 } + unsafe { *s.add(2) as i32 }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn floats(x: f64, y: f32) -> f64 {
// CHECK-NEXT:     x * 1e10f64 + 1.5e-3f64 + 0.5e3f64 + 1e2f64 + 0.125f64 + 1.5f64
// CHECK-NEXT:         + ((y * 1e-7f32) as f64) + 1e22f64 + 6.02214076e23f64
// CHECK: {{^}}}
// SLATE-FILECHECK-END
