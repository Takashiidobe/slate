#include <stdio.h>

#define SPIN(v)                                                                \
  ({                                                                           \
    __label__ a, b;                                                            \
    int r, k = (v);                                                            \
    r = (v) * 3;                                                               \
    if (k & 1)                                                                 \
      goto b;                                                                  \
  a:                                                                           \
    k += 2;                                                                    \
  b:                                                                           \
    k += 3;                                                                    \
    if (k < 20)                                                                \
      goto a;                                                                  \
    r + k;                                                                     \
  })

// @check-fn-begin
static int squares(int n) {
  int out = 0, i = 0;
again:
  if (i >= n)
    goto finish;
  {
    int sq;
    sq = i * i;
    out += sq;
  }
  i++;
  goto again;
finish:
  return out;
}
// @check-fn-end

// @check-fn-begin
static int read_after(int n) {
  int out = 1;
  if (n > 3)
    goto skip;
  out = 2;
skip:;
  int seen = out + n;
  if (n > 5)
    goto skip2;
  out += 1;
skip2:
  return seen * 3 + out;
}
// @check-fn-end

// @check-fn-begin
static int expression_tail(int n) {
  return SPIN(n) * 100 + SPIN(n + 1);
}
// @check-fn-end

int main(void) {
  printf("%d %d %d %d %d\n", squares(5), read_after(2), read_after(7),
         expression_tail(1), expression_tail(4));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn squares(n: i32) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     let mut i: i32 = 0;
// CHECK-NEXT:     while !(i >= n) {
// CHECK-NEXT:         let sq: i32 = i * i;
// CHECK-NEXT:         out += sq;
// CHECK-NEXT:         i += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn read_after(n: i32) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 1;
// CHECK-NEXT:     if n <= 3 {
// CHECK-NEXT:         out = 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     let seen: i32 = out + n;
// CHECK-NEXT:     if n <= 5 {
// CHECK-NEXT:         out += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     seen * 3 + out
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn expression_tail(n: i32) -> i32 {
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: i32;
// CHECK-NEXT:     let mut [[R_0:r_[0-9]+]]: i32 = 0;
// CHECK-NEXT:     let mut [[K_0:k_[0-9]+]]: i32 = 0;
// CHECK-NEXT:     let mut [[V_1:__v[0-9]+]]: i32 = 0;
// CHECK-NEXT:     let mut r: i32 = 0;
// CHECK-NEXT:     let mut k: i32 = 0;
// CHECK-NEXT:     let mut __slate_state: usize = 6usize;
// CHECK-NEXT:     k = n;
// CHECK-NEXT:     r = n * 3;
// CHECK-NEXT:     if k & 1 != 0 {
// CHECK-NEXT:         __slate_state = 4;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         __slate_state = 5;
// CHECK-NEXT:     }
// CHECK-NEXT:     loop {
// CHECK-NEXT:         match __slate_state {
// CHECK-NEXT:             4 => {
// CHECK-NEXT:                 k += 3;
// CHECK-NEXT:                 if k < 20 {
// CHECK-NEXT:                     __slate_state = 5;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     break;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             _ => {
// CHECK-NEXT:                 k += 2;
// CHECK-NEXT:                 __slate_state = 4;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]] = r + k;
// CHECK-NEXT:     [[K_0]] = n + 1;
// CHECK-NEXT:     [[R_0]] = (n + 1) * 3;
// CHECK-NEXT:     if [[K_0]] & 1 != 0 {
// CHECK-NEXT:         __slate_state = 1;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         __slate_state = 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     loop {
// CHECK-NEXT:         match __slate_state {
// CHECK-NEXT:             1 => {
// CHECK-NEXT:                 [[K_0]] += 3;
// CHECK-NEXT:                 if [[K_0]] < 20 {
// CHECK-NEXT:                     __slate_state = 2;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     break;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             _ => {
// CHECK-NEXT:                 [[K_0]] += 2;
// CHECK-NEXT:                 __slate_state = 1;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_1]] = [[R_0]] + [[K_0]];
// CHECK-NEXT:     [[V_0]] * 100 + [[V_1]]
// CHECK: {{^}}}
// SLATE-FILECHECK-END
