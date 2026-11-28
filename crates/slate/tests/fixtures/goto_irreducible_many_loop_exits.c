#include <stdio.h>

#define H(k, n)                                                                \
  acc = acc * 7 + k;                                                           \
  if (acc % 13 == 1)                                                           \
    goto out##k;                                                               \
  if (acc % 13 == 2)                                                           \
    goto out##n;
#define O(k)                                                                   \
  out##k:                                                                      \
  acc = acc * 3 + k;                                                           \
  goto done;

static int run(unsigned acc, int steps) {
  if (acc & 1)
    goto second;
first:
  H(0, 1)
  H(1, 2)
  H(2, 3)
  H(3, 4)
  H(4, 5)
  H(5, 6)
  H(6, 7)
  H(7, 8)
  H(8, 9)
  H(9, 10)
  H(10, 11)
  H(11, 12)
  H(12, 13)
  H(13, 14)
  H(14, 15)
  H(15, 16)
  H(16, 17)
  H(17, 18)
  H(18, 19)
  H(19, 20)
  H(20, 21)
  H(21, 22)
  H(22, 23)
  H(23, 24)
  H(24, 25)
  H(25, 26)
  H(26, 27)
  H(27, 28)
  H(28, 29)
  H(29, 30)
  H(30, 31)
  H(31, 32)
  H(32, 33)
  H(33, 34)
  H(34, 35)
  H(35, 36)
  H(36, 37)
  H(37, 38)
  H(38, 39)
  H(39, 40)
  H(40, 41)
  H(41, 42)
  H(42, 43)
  H(43, 44)
  H(44, 45)
  H(45, 46)
  H(46, 47)
  H(47, 48)
  H(48, 49)
  H(49, 50)
  H(50, 51)
  H(51, 52)
  H(52, 53)
  H(53, 54)
  H(54, 55)
  H(55, 56)
  H(56, 57)
  H(57, 58)
  H(58, 59)
  H(59, 60)
  H(60, 61)
  H(61, 62)
  H(62, 63)
  H(63, 64)
  H(64, 65)
  H(65, 66)
  H(66, 67)
  H(67, 68)
  H(68, 69)
  H(69, 70)
second:
  acc ^= acc >> 3;
  if (--steps > 0)
    goto first;
  goto done;
  O(0)
  O(1)
  O(2)
  O(3)
  O(4)
  O(5)
  O(6)
  O(7)
  O(8)
  O(9)
  O(10)
  O(11)
  O(12)
  O(13)
  O(14)
  O(15)
  O(16)
  O(17)
  O(18)
  O(19)
  O(20)
  O(21)
  O(22)
  O(23)
  O(24)
  O(25)
  O(26)
  O(27)
  O(28)
  O(29)
  O(30)
  O(31)
  O(32)
  O(33)
  O(34)
  O(35)
  O(36)
  O(37)
  O(38)
  O(39)
  O(40)
  O(41)
  O(42)
  O(43)
  O(44)
  O(45)
  O(46)
  O(47)
  O(48)
  O(49)
  O(50)
  O(51)
  O(52)
  O(53)
  O(54)
  O(55)
  O(56)
  O(57)
  O(58)
  O(59)
  O(60)
  O(61)
  O(62)
  O(63)
  O(64)
  O(65)
  O(66)
  O(67)
  O(68)
  O(69)
  O(70)
done:
  return (int)(acc % 1000003);
}

int main(void) {
  printf("%d %d %d\n", run(2, 3), run(5, 9), run(8, 1));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn run(mut acc: u32, mut steps: i32) -> i32 {
// CHECK-NEXT:     let mut __slate_state: usize = 213usize;
// CHECK-NEXT:     loop {
// CHECK-NEXT:         match __slate_state {
// CHECK-NEXT:             0 => {
// CHECK-NEXT:                 break;
// CHECK-NEXT:             }
// CHECK-NEXT:             1 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(69);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             2 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(68);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             3 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(67);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             4 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(66);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             5 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(65);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             6 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(64);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             7 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(63);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             8 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(62);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             9 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(61);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             10 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(60);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             11 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(59);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             12 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(58);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             13 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(57);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             14 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(56);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             15 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(55);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             16 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(54);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             17 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(53);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             18 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(52);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             19 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(51);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             20 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(50);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             21 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(49);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             22 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(48);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             23 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(47);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             24 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(46);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             25 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(45);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             26 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(44);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             27 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(43);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             28 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(42);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             29 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(41);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             30 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(40);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             31 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(39);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             32 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(38);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             33 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(37);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             34 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(36);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             35 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(35);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             36 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(34);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             37 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(33);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             38 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(32);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             39 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(31);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             40 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(30);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             41 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(29);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             42 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(28);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             43 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(27);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             44 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(26);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             45 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(25);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             46 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(24);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             47 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(23);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             48 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(22);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             49 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(21);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             50 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(20);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             51 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(19);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             52 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(18);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             53 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(17);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             54 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(16);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             55 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(15);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             56 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(14);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             57 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(13);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             58 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(12);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             59 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(11);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             60 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(10);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             61 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(9);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             62 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(8);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             63 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(7);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             64 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(6);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             65 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(5);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             66 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(4);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             67 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(3);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             68 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(2);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             69 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(1);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             70 => {
// CHECK-NEXT:                 acc ^= acc >> 3i32;
// CHECK-NEXT:                 let [[V_0:__v[0-9]+]]: i32 = steps - 1;
// CHECK-NEXT:                 steps = [[V_0]];
// CHECK-NEXT:                 if [[V_0]] > 0 {
// CHECK-NEXT:                     __slate_state = 212usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 0usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             71 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(70);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             72 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 71usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 70usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             73 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(69);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 1usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 72usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             74 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 1usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 73usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             75 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(68);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 2usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 74usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             76 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 2usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 75usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             77 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(67);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 3usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 76usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             78 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 3usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 77usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             79 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(66);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 4usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 78usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             80 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 4usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 79usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             81 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(65);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 5usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 80usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             82 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 5usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 81usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             83 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(64);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 6usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 82usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             84 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 6usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 83usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             85 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(63);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 7usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 84usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             86 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 7usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 85usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             87 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(62);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 8usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 86usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             88 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 8usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 87usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             89 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(61);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 9usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 88usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             90 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 9usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 89usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             91 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(60);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 10usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 90usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             92 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 10usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 91usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             93 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(59);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 11usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 92usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             94 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 11usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 93usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             95 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(58);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 12usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 94usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             96 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 12usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 95usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             97 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(57);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 13usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 96usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             98 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 13usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 97usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             99 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(56);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 14usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 98usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             100 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 14usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 99usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             101 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(55);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 15usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 100usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             102 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 15usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 101usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             103 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(54);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 16usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 102usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             104 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 16usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 103usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             105 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(53);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 17usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 104usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             106 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 17usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 105usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             107 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(52);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 18usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 106usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             108 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 18usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 107usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             109 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(51);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 19usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 108usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             110 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 19usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 109usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             111 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(50);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 20usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 110usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             112 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 20usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 111usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             113 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(49);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 21usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 112usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             114 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 21usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 113usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             115 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(48);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 22usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 114usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             116 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 22usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 115usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             117 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(47);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 23usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 116usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             118 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 23usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 117usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             119 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(46);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 24usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 118usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             120 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 24usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 119usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             121 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(45);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 25usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 120usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             122 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 25usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 121usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             123 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(44);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 26usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 122usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             124 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 26usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 123usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             125 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(43);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 27usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 124usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             126 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 27usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 125usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             127 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(42);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 28usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 126usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             128 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 28usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 127usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             129 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(41);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 29usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 128usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             130 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 29usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 129usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             131 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(40);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 30usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 130usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             132 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 30usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 131usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             133 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(39);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 31usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 132usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             134 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 31usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 133usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             135 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(38);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 32usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 134usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             136 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 32usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 135usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             137 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(37);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 33usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 136usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             138 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 33usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 137usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             139 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(36);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 34usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 138usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             140 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 34usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 139usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             141 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(35);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 35usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 140usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             142 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 35usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 141usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             143 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(34);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 36usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 142usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             144 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 36usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 143usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             145 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(33);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 37usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 144usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             146 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 37usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 145usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             147 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(32);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 38usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 146usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             148 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 38usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 147usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             149 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(31);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 39usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 148usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             150 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 39usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 149usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             151 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(30);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 40usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 150usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             152 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 40usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 151usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             153 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(29);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 41usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 152usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             154 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 41usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 153usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             155 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(28);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 42usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 154usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             156 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 42usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 155usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             157 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(27);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 43usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 156usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             158 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 43usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 157usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             159 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(26);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 44usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 158usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             160 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 44usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 159usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             161 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(25);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 45usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 160usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             162 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 45usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 161usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             163 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(24);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 46usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 162usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             164 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 46usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 163usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             165 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(23);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 47usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 164usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             166 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 47usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 165usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             167 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(22);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 48usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 166usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             168 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 48usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 167usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             169 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(21);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 49usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 168usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             170 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 49usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 169usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             171 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(20);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 50usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 170usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             172 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 50usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 171usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             173 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(19);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 51usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 172usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             174 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 51usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 173usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             175 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(18);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 52usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 174usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             176 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 52usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 175usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             177 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(17);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 53usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 176usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             178 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 53usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 177usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             179 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(16);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 54usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 178usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             180 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 54usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 179usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             181 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(15);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 55usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 180usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             182 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 55usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 181usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             183 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(14);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 56usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 182usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             184 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 56usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 183usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             185 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(13);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 57usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 184usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             186 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 57usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 185usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             187 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(12);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 58usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 186usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             188 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 58usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 187usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             189 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(11);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 59usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 188usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             190 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 59usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 189usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             191 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(10);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 60usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 190usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             192 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 60usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 191usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             193 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(9);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 61usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 192usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             194 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 61usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 193usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             195 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(8);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 62usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 194usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             196 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 62usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 195usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             197 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(7);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 63usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 196usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             198 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 63usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 197usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             199 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(6);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 64usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 198usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             200 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 64usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 199usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             201 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(5);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 65usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 200usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             202 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 65usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 201usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             203 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(4);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 66usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 202usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             204 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 66usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 203usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             205 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(3);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 67usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 204usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             206 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 67usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 205usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             207 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(2);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 68usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 206usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             208 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 68usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 207usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             209 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(1);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 69usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 208usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             210 => {
// CHECK-NEXT:                 if acc % 13 == 2 {
// CHECK-NEXT:                     __slate_state = 69usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 209usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             211 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(3).wrapping_add(0);
// CHECK-NEXT:                 __slate_state = 0usize;
// CHECK-NEXT:                 continue;
// CHECK-NEXT:             }
// CHECK-NEXT:             212 => {
// CHECK-NEXT:                 acc = acc.wrapping_mul(7).wrapping_add(0);
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     __slate_state = 211usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 210usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             213 => {
// CHECK-NEXT:                 if acc & 1 != 0 {
// CHECK-NEXT:                     __slate_state = 70usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     __slate_state = 212usize;
// CHECK-NEXT:                     continue;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             _ => {
// CHECK-NEXT:                 unreachable!();
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     (acc % 1000003) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("{} {} {}", run(2u32, 3i32), run(5u32, 9i32), run(8u32, 1i32));
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
