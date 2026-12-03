#include <stdio.h>

static long run(const unsigned char *code, long seed) {
    static void *const table[] = {&&op_0, &&op_1, &&op_2, &&op_3, &&op_4, &&op_5, &&op_6, &&op_7, &&op_halt};
    const unsigned char *pc = code;
    long acc = seed, steps = 0;
    double d;
#define NEXT do { if (++steps > 4000) goto op_halt; goto *table[*pc++]; } while (0)
    NEXT;
op_0:
    acc = (acc * 2 + 0) % 1000003;
    if (acc & 1) {
        d = (double)acc / 3.0;
        goto fp_tail;
    } else {
        while (acc > 1000) acc /= 3;
    }
    if (acc % 13 == 1) goto out_0;
    if (acc % 13 == 2) goto out_1;
    NEXT;
op_1:
    acc = (acc * 3 + 1) % 1000003;
    if (acc % 13 == 1) goto out_1;
    if (acc % 13 == 2) goto out_2;
    NEXT;
op_2:
    acc = (acc * 4 + 2) % 1000003;
    if (acc % 13 == 1) goto out_2;
    if (acc % 13 == 2) goto out_3;
    NEXT;
op_3:
    acc = (acc * 5 + 3) % 1000003;
    if (acc & 64) goto op_4;
    if (acc % 13 == 1) goto out_3;
    if (acc % 13 == 2) goto out_4;
    NEXT;
op_4:
    acc = (acc * 6 + 4) % 1000003;
    if (acc % 13 == 1) goto out_4;
    if (acc % 13 == 2) goto out_5;
    NEXT;
op_5:
    acc = (acc * 7 + 5) % 1000003;
    if (acc % 13 == 1) goto out_5;
    if (acc % 13 == 2) goto out_6;
    NEXT;
op_6:
    acc = (acc * 8 + 6) % 1000003;
    if (acc % 13 == 1) goto out_6;
    if (acc % 13 == 2) goto out_7;
    NEXT;
op_7:
    acc = (acc * 2 + 7) % 1000003;
    if (acc % 13 == 1) goto out_7;
    if (acc % 13 == 2) goto out_8;
    NEXT;
out_0:
    acc = acc * 3 + 0;
    NEXT;
out_1:
    acc = acc * 3 + 1;
    NEXT;
out_2:
    acc = acc * 3 + 2;
    NEXT;
out_3:
    acc = acc * 3 + 3;
    NEXT;
out_4:
    acc = acc * 3 + 4;
    NEXT;
out_5:
    acc = acc * 3 + 5;
    NEXT;
out_6:
    acc = acc * 3 + 6;
    NEXT;
out_7:
    acc = acc * 3 + 7;
    NEXT;
out_8:
    acc = acc * 3 + 8;
    NEXT;
fp_tail:
    acc = (long)(d * 2.0) % 1000003;
    NEXT;
op_halt:
    return acc * 10000 + steps;
}

int main(void) {
    unsigned char code[512];
    for (int i = 0; i < 511; i++)
        code[i] = (unsigned char)((i * 37 + 11) % 8);
    code[511] = 8;
    printf("%ld %ld\n", run(code, 7), run(code + 100, 12345));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: fn run(code: *const u8, seed: i64) -> i64 {
// CHECK-NEXT:     let mut pc: *const u8 = code;
// CHECK-NEXT:     let mut acc: i64 = seed;
// CHECK-NEXT:     let mut steps: i64 = 0;
// CHECK-NEXT:     let mut d: f64 = 0 as f64;
// CHECK-NEXT:     let mut __slate_state: usize = 58usize;
// CHECK-NEXT:     '[[JOIN_0:__join_[0-9]+]]: {
// CHECK-NEXT:         let mut [[V_0:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:         steps = [[V_0]];
// CHECK-NEXT:         if !([[V_0]] > 4000) {
// CHECK-NEXT:             let mut [[V_1:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:             pc = unsafe { [[V_1]].add(1) };
// CHECK-NEXT:             __slate_state = table.0[unsafe { (*[[V_1]] as i32) as usize }] as usize;
// CHECK-NEXT:             match __slate_state {
// CHECK-NEXT:                 22 => {
// CHECK-NEXT:                     break '[[JOIN_0]];
// CHECK-NEXT:                 }
// CHECK-NEXT:                 _ => {}
// CHECK-NEXT:             }
// CHECK-NEXT:             '__loop_59: loop {
// CHECK-NEXT:                 '[[JOIN_1:__join_[0-9]+]]: {
// CHECK-NEXT:                     '[[JOIN_2:__join_[0-9]+]]: {
// CHECK-NEXT:                         '[[JOIN_3:__join_[0-9]+]]: {
// CHECK-NEXT:                             '[[JOIN_4:__join_[0-9]+]]: {
// CHECK-NEXT:                                 '[[JOIN_5:__join_[0-9]+]]: {
// CHECK-NEXT:                                     '[[JOIN_6:__join_[0-9]+]]: {
// CHECK-NEXT:                                         match __slate_state {
// CHECK-NEXT:                                             11 => {
// CHECK-NEXT:                                                 acc = (acc * 2 + 7) % 1000003;
// CHECK-NEXT:                                                 if acc % 13 == 1 {
// CHECK-NEXT:                                                     break '[[JOIN_1]];
// CHECK-NEXT:                                                 } else {
// CHECK-NEXT:                                                     if acc % 13 == 2 {
// CHECK-NEXT:                                                         acc = acc * 3 + 8;
// CHECK-NEXT:                                                         let mut [[V_2:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                                         steps = [[V_2]];
// CHECK-NEXT:                                                         if [[V_2]] > 4000 {
// CHECK-NEXT:                                                             break '[[JOIN_0]];
// CHECK-NEXT:                                                         } else {
// CHECK-NEXT:                                                             let mut [[V_3:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                                             pc = unsafe { [[V_3]].add(1) };
// CHECK-NEXT:                                                             __slate_state = table.0[unsafe { (*[[V_3]] as i32) as usize }]
// CHECK-NEXT:                                                                 as usize;
// CHECK-NEXT:                                                             match __slate_state {
// CHECK-NEXT:                                                                 22 => {
// CHECK-NEXT:                                                                     break '[[JOIN_0]];
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                                 _ => {
// CHECK-NEXT:                                                                     continue '__loop_59;
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                             }
// CHECK-NEXT:                                                         }
// CHECK-NEXT:                                                     } else {
// CHECK-NEXT:                                                         let mut [[V_4:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                                         steps = [[V_4]];
// CHECK-NEXT:                                                         if [[V_4]] > 4000 {
// CHECK-NEXT:                                                             break '[[JOIN_0]];
// CHECK-NEXT:                                                         } else {
// CHECK-NEXT:                                                             let mut [[V_5:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                                             pc = unsafe { [[V_5]].add(1) };
// CHECK-NEXT:                                                             __slate_state = table.0[unsafe { (*[[V_5]] as i32) as usize }]
// CHECK-NEXT:                                                                 as usize;
// CHECK-NEXT:                                                             match __slate_state {
// CHECK-NEXT:                                                                 22 => {
// CHECK-NEXT:                                                                     break '[[JOIN_0]];
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                                 _ => {
// CHECK-NEXT:                                                                     continue '__loop_59;
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                             }
// CHECK-NEXT:                                                         }
// CHECK-NEXT:                                                     }
// CHECK-NEXT:                                                 }
// CHECK-NEXT:                                             }
// CHECK-NEXT:                                             10 => {
// CHECK-NEXT:                                                 acc = (acc * 8 + 6) % 1000003;
// CHECK-NEXT:                                                 if acc % 13 == 1 {
// CHECK-NEXT:                                                     break '[[JOIN_2]];
// CHECK-NEXT:                                                 } else {
// CHECK-NEXT:                                                     if acc % 13 == 2 {
// CHECK-NEXT:                                                         break '[[JOIN_1]];
// CHECK-NEXT:                                                     } else {
// CHECK-NEXT:                                                         let mut [[V_6:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                                         steps = [[V_6]];
// CHECK-NEXT:                                                         if [[V_6]] > 4000 {
// CHECK-NEXT:                                                             break '[[JOIN_0]];
// CHECK-NEXT:                                                         } else {
// CHECK-NEXT:                                                             let mut [[V_7:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                                             pc = unsafe { [[V_7]].add(1) };
// CHECK-NEXT:                                                             __slate_state = table.0[unsafe { (*[[V_7]] as i32) as usize }]
// CHECK-NEXT:                                                                 as usize;
// CHECK-NEXT:                                                             match __slate_state {
// CHECK-NEXT:                                                                 22 => {
// CHECK-NEXT:                                                                     break '[[JOIN_0]];
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                                 _ => {
// CHECK-NEXT:                                                                     continue '__loop_59;
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                             }
// CHECK-NEXT:                                                         }
// CHECK-NEXT:                                                     }
// CHECK-NEXT:                                                 }
// CHECK-NEXT:                                             }
// CHECK-NEXT:                                             9 => {
// CHECK-NEXT:                                                 acc = (acc * 7 + 5) % 1000003;
// CHECK-NEXT:                                                 if acc % 13 == 1 {
// CHECK-NEXT:                                                     break '[[JOIN_3]];
// CHECK-NEXT:                                                 } else {
// CHECK-NEXT:                                                     if acc % 13 == 2 {
// CHECK-NEXT:                                                         break '[[JOIN_2]];
// CHECK-NEXT:                                                     } else {
// CHECK-NEXT:                                                         let mut [[V_8:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                                         steps = [[V_8]];
// CHECK-NEXT:                                                         if [[V_8]] > 4000 {
// CHECK-NEXT:                                                             break '[[JOIN_0]];
// CHECK-NEXT:                                                         } else {
// CHECK-NEXT:                                                             let mut [[V_9:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                                             pc = unsafe { [[V_9]].add(1) };
// CHECK-NEXT:                                                             __slate_state = table.0[unsafe { (*[[V_9]] as i32) as usize }]
// CHECK-NEXT:                                                                 as usize;
// CHECK-NEXT:                                                             match __slate_state {
// CHECK-NEXT:                                                                 22 => {
// CHECK-NEXT:                                                                     break '[[JOIN_0]];
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                                 _ => {
// CHECK-NEXT:                                                                     continue '__loop_59;
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                             }
// CHECK-NEXT:                                                         }
// CHECK-NEXT:                                                     }
// CHECK-NEXT:                                                 }
// CHECK-NEXT:                                             }
// CHECK-NEXT:                                             8 => {
// CHECK-NEXT:                                                 acc = (acc * 6 + 4) % 1000003;
// CHECK-NEXT:                                                 if acc % 13 == 1 {
// CHECK-NEXT:                                                     break '[[JOIN_4]];
// CHECK-NEXT:                                                 } else {
// CHECK-NEXT:                                                     if acc % 13 == 2 {
// CHECK-NEXT:                                                         break '[[JOIN_3]];
// CHECK-NEXT:                                                     } else {
// CHECK-NEXT:                                                         let mut [[V_10:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                                         steps = [[V_10]];
// CHECK-NEXT:                                                         if [[V_10]] > 4000 {
// CHECK-NEXT:                                                             break '[[JOIN_0]];
// CHECK-NEXT:                                                         } else {
// CHECK-NEXT:                                                             let mut [[V_11:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                                             pc = unsafe { [[V_11]].add(1) };
// CHECK-NEXT:                                                             __slate_state = table.0[unsafe { (*[[V_11]] as i32) as usize }]
// CHECK-NEXT:                                                                 as usize;
// CHECK-NEXT:                                                             match __slate_state {
// CHECK-NEXT:                                                                 22 => {
// CHECK-NEXT:                                                                     break '[[JOIN_0]];
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                                 _ => {
// CHECK-NEXT:                                                                     continue '__loop_59;
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                             }
// CHECK-NEXT:                                                         }
// CHECK-NEXT:                                                     }
// CHECK-NEXT:                                                 }
// CHECK-NEXT:                                             }
// CHECK-NEXT:                                             7 => {
// CHECK-NEXT:                                                 acc = (acc * 5 + 3) % 1000003;
// CHECK-NEXT:                                                 if acc & 64 != 0 {
// CHECK-NEXT:                                                     __slate_state = 8;
// CHECK-NEXT:                                                     continue '__loop_59;
// CHECK-NEXT:                                                 } else {
// CHECK-NEXT:                                                     if acc % 13 == 1 {
// CHECK-NEXT:                                                         break '[[JOIN_5]];
// CHECK-NEXT:                                                     } else {
// CHECK-NEXT:                                                         if acc % 13 == 2 {
// CHECK-NEXT:                                                             break '[[JOIN_4]];
// CHECK-NEXT:                                                         } else {
// CHECK-NEXT:                                                             let mut [[V_12:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                                             steps = [[V_12]];
// CHECK-NEXT:                                                             if [[V_12]] > 4000 {
// CHECK-NEXT:                                                                 break '[[JOIN_0]];
// CHECK-NEXT:                                                             } else {
// CHECK-NEXT:                                                                 let mut [[V_13:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                                                 pc = unsafe { [[V_13]].add(1) };
// CHECK-NEXT:                                                                 __slate_state = table.0[unsafe { (*[[V_13]] as i32) as usize }]
// CHECK-NEXT:                                                                     as usize;
// CHECK-NEXT:                                                                 match __slate_state {
// CHECK-NEXT:                                                                     22 => {
// CHECK-NEXT:                                                                         break '[[JOIN_0]];
// CHECK-NEXT:                                                                     }
// CHECK-NEXT:                                                                     _ => {
// CHECK-NEXT:                                                                         continue '__loop_59;
// CHECK-NEXT:                                                                     }
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                             }
// CHECK-NEXT:                                                         }
// CHECK-NEXT:                                                     }
// CHECK-NEXT:                                                 }
// CHECK-NEXT:                                             }
// CHECK-NEXT:                                             6 => {
// CHECK-NEXT:                                                 acc = (acc * 4 + 2) % 1000003;
// CHECK-NEXT:                                                 if acc % 13 == 1 {
// CHECK-NEXT:                                                     break '[[JOIN_6]];
// CHECK-NEXT:                                                 } else {
// CHECK-NEXT:                                                     if acc % 13 == 2 {
// CHECK-NEXT:                                                         break '[[JOIN_5]];
// CHECK-NEXT:                                                     } else {
// CHECK-NEXT:                                                         let mut [[V_14:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                                         steps = [[V_14]];
// CHECK-NEXT:                                                         if [[V_14]] > 4000 {
// CHECK-NEXT:                                                             break '[[JOIN_0]];
// CHECK-NEXT:                                                         } else {
// CHECK-NEXT:                                                             let mut [[V_15:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                                             pc = unsafe { [[V_15]].add(1) };
// CHECK-NEXT:                                                             __slate_state = table.0[unsafe { (*[[V_15]] as i32) as usize }]
// CHECK-NEXT:                                                                 as usize;
// CHECK-NEXT:                                                             match __slate_state {
// CHECK-NEXT:                                                                 22 => {
// CHECK-NEXT:                                                                     break '[[JOIN_0]];
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                                 _ => {
// CHECK-NEXT:                                                                     continue '__loop_59;
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                             }
// CHECK-NEXT:                                                         }
// CHECK-NEXT:                                                     }
// CHECK-NEXT:                                                 }
// CHECK-NEXT:                                             }
// CHECK-NEXT:                                             5 => {
// CHECK-NEXT:                                                 acc = (acc * 3 + 1) % 1000003;
// CHECK-NEXT:                                                 if acc % 13 != 1 {
// CHECK-NEXT:                                                     if acc % 13 == 2 {
// CHECK-NEXT:                                                         break '[[JOIN_6]];
// CHECK-NEXT:                                                     } else {
// CHECK-NEXT:                                                         let mut [[V_16:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                                         steps = [[V_16]];
// CHECK-NEXT:                                                         if [[V_16]] > 4000 {
// CHECK-NEXT:                                                             break '[[JOIN_0]];
// CHECK-NEXT:                                                         } else {
// CHECK-NEXT:                                                             let mut [[V_17:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                                             pc = unsafe { [[V_17]].add(1) };
// CHECK-NEXT:                                                             __slate_state = table.0[unsafe { (*[[V_17]] as i32) as usize }]
// CHECK-NEXT:                                                                 as usize;
// CHECK-NEXT:                                                             match __slate_state {
// CHECK-NEXT:                                                                 22 => {
// CHECK-NEXT:                                                                     break '[[JOIN_0]];
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                                 _ => {
// CHECK-NEXT:                                                                     continue '__loop_59;
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                             }
// CHECK-NEXT:                                                         }
// CHECK-NEXT:                                                     }
// CHECK-NEXT:                                                 }
// CHECK-NEXT:                                             }
// CHECK-NEXT:                                             _ => {
// CHECK-NEXT:                                                 acc = (acc * 2 + 0) % 1000003;
// CHECK-NEXT:                                                 if acc & 1 != 0 {
// CHECK-NEXT:                                                     d = (acc as f64) / 3.0f64;
// CHECK-NEXT:                                                     acc = ((d * 2.0f64) as i64) % 1000003;
// CHECK-NEXT:                                                     let mut [[V_18:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                                     steps = [[V_18]];
// CHECK-NEXT:                                                     if [[V_18]] > 4000 {
// CHECK-NEXT:                                                         break '[[JOIN_0]];
// CHECK-NEXT:                                                     } else {
// CHECK-NEXT:                                                         let mut [[V_19:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                                         pc = unsafe { [[V_19]].add(1) };
// CHECK-NEXT:                                                         __slate_state = table.0[unsafe { (*[[V_19]] as i32) as usize }]
// CHECK-NEXT:                                                             as usize;
// CHECK-NEXT:                                                         match __slate_state {
// CHECK-NEXT:                                                             22 => {
// CHECK-NEXT:                                                                 break '[[JOIN_0]];
// CHECK-NEXT:                                                             }
// CHECK-NEXT:                                                             _ => {
// CHECK-NEXT:                                                                 continue '__loop_59;
// CHECK-NEXT:                                                             }
// CHECK-NEXT:                                                         }
// CHECK-NEXT:                                                     }
// CHECK-NEXT:                                                 } else {
// CHECK-NEXT:                                                     while acc > 1000 {
// CHECK-NEXT:                                                         acc /= 3;
// CHECK-NEXT:                                                     }
// CHECK-NEXT:                                                     if acc % 13 == 1 {
// CHECK-NEXT:                                                         acc = acc * 3 + 0;
// CHECK-NEXT:                                                         let mut [[V_20:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                                         steps = [[V_20]];
// CHECK-NEXT:                                                         if [[V_20]] > 4000 {
// CHECK-NEXT:                                                             break '[[JOIN_0]];
// CHECK-NEXT:                                                         } else {
// CHECK-NEXT:                                                             let mut [[V_21:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                                             pc = unsafe { [[V_21]].add(1) };
// CHECK-NEXT:                                                             __slate_state = table.0[unsafe { (*[[V_21]] as i32) as usize }]
// CHECK-NEXT:                                                                 as usize;
// CHECK-NEXT:                                                             match __slate_state {
// CHECK-NEXT:                                                                 22 => {
// CHECK-NEXT:                                                                     break '[[JOIN_0]];
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                                 _ => {
// CHECK-NEXT:                                                                     continue '__loop_59;
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                             }
// CHECK-NEXT:                                                         }
// CHECK-NEXT:                                                     } else {
// CHECK-NEXT:                                                         if acc % 13 != 2 {
// CHECK-NEXT:                                                             let mut [[V_22:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                                             steps = [[V_22]];
// CHECK-NEXT:                                                             if [[V_22]] > 4000 {
// CHECK-NEXT:                                                                 break '[[JOIN_0]];
// CHECK-NEXT:                                                             } else {
// CHECK-NEXT:                                                                 let mut [[V_23:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                                                 pc = unsafe { [[V_23]].add(1) };
// CHECK-NEXT:                                                                 __slate_state = table.0[unsafe { (*[[V_23]] as i32) as usize }]
// CHECK-NEXT:                                                                     as usize;
// CHECK-NEXT:                                                                 match __slate_state {
// CHECK-NEXT:                                                                     22 => {
// CHECK-NEXT:                                                                         break '[[JOIN_0]];
// CHECK-NEXT:                                                                     }
// CHECK-NEXT:                                                                     _ => {
// CHECK-NEXT:                                                                         continue '__loop_59;
// CHECK-NEXT:                                                                     }
// CHECK-NEXT:                                                                 }
// CHECK-NEXT:                                                             }
// CHECK-NEXT:                                                         }
// CHECK-NEXT:                                                     }
// CHECK-NEXT:                                                 }
// CHECK-NEXT:                                             }
// CHECK-NEXT:                                         }
// CHECK-NEXT:                                         acc = acc * 3 + 1;
// CHECK-NEXT:                                         let mut [[V_24:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                         steps = [[V_24]];
// CHECK-NEXT:                                         if [[V_24]] > 4000 {
// CHECK-NEXT:                                             break '[[JOIN_0]];
// CHECK-NEXT:                                         } else {
// CHECK-NEXT:                                             let mut [[V_25:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                             pc = unsafe { [[V_25]].add(1) };
// CHECK-NEXT:                                             __slate_state = table.0[unsafe { (*[[V_25]] as i32) as usize }]
// CHECK-NEXT:                                                 as usize;
// CHECK-NEXT:                                             match __slate_state {
// CHECK-NEXT:                                                 22 => {
// CHECK-NEXT:                                                     break '[[JOIN_0]];
// CHECK-NEXT:                                                 }
// CHECK-NEXT:                                                 _ => {
// CHECK-NEXT:                                                     continue '__loop_59;
// CHECK-NEXT:                                                 }
// CHECK-NEXT:                                             }
// CHECK-NEXT:                                         }
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                     acc = acc * 3 + 2;
// CHECK-NEXT:                                     let mut [[V_26:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                     steps = [[V_26]];
// CHECK-NEXT:                                     if [[V_26]] > 4000 {
// CHECK-NEXT:                                         break '[[JOIN_0]];
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         let mut [[V_27:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_27]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe { (*[[V_27]] as i32) as usize }]
// CHECK-NEXT:                                             as usize;
// CHECK-NEXT:                                         match __slate_state {
// CHECK-NEXT:                                             22 => {
// CHECK-NEXT:                                                 break '[[JOIN_0]];
// CHECK-NEXT:                                             }
// CHECK-NEXT:                                             _ => {
// CHECK-NEXT:                                                 continue '__loop_59;
// CHECK-NEXT:                                             }
// CHECK-NEXT:                                         }
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                                 acc = acc * 3 + 3;
// CHECK-NEXT:                                 let mut [[V_28:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                 steps = [[V_28]];
// CHECK-NEXT:                                 if [[V_28]] > 4000 {
// CHECK-NEXT:                                     break '[[JOIN_0]];
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     let mut [[V_29:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                     pc = unsafe { [[V_29]].add(1) };
// CHECK-NEXT:                                     __slate_state = table.0[unsafe { (*[[V_29]] as i32) as usize }]
// CHECK-NEXT:                                         as usize;
// CHECK-NEXT:                                     match __slate_state {
// CHECK-NEXT:                                         22 => {
// CHECK-NEXT:                                             break '[[JOIN_0]];
// CHECK-NEXT:                                         }
// CHECK-NEXT:                                         _ => {
// CHECK-NEXT:                                             continue '__loop_59;
// CHECK-NEXT:                                         }
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             }
// CHECK-NEXT:                             acc = acc * 3 + 4;
// CHECK-NEXT:                             let mut [[V_30:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                             steps = [[V_30]];
// CHECK-NEXT:                             if [[V_30]] > 4000 {
// CHECK-NEXT:                                 break '[[JOIN_0]];
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 let mut [[V_31:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_31]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe { (*[[V_31]] as i32) as usize }]
// CHECK-NEXT:                                     as usize;
// CHECK-NEXT:                                 match __slate_state {
// CHECK-NEXT:                                     22 => {
// CHECK-NEXT:                                         break '[[JOIN_0]];
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                     _ => {
// CHECK-NEXT:                                         continue '__loop_59;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                         acc = acc * 3 + 5;
// CHECK-NEXT:                         let mut [[V_32:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_32]];
// CHECK-NEXT:                         if [[V_32]] > 4000 {
// CHECK-NEXT:                             break '[[JOIN_0]];
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let mut [[V_33:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_33]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_33]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             match __slate_state {
// CHECK-NEXT:                                 22 => {
// CHECK-NEXT:                                     break '[[JOIN_0]];
// CHECK-NEXT:                                 }
// CHECK-NEXT:                                 _ => {
// CHECK-NEXT:                                     continue '__loop_59;
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                     acc = acc * 3 + 6;
// CHECK-NEXT:                     let mut [[V_34:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                     steps = [[V_34]];
// CHECK-NEXT:                     if [[V_34]] > 4000 {
// CHECK-NEXT:                         break '[[JOIN_0]];
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let mut [[V_35:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_35]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_35]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         match __slate_state {
// CHECK-NEXT:                             22 => {
// CHECK-NEXT:                                 break '[[JOIN_0]];
// CHECK-NEXT:                             }
// CHECK-NEXT:                             _ => {
// CHECK-NEXT:                                 continue '__loop_59;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:                 acc = acc * 3 + 7;
// CHECK-NEXT:                 let mut [[V_36:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                 steps = [[V_36]];
// CHECK-NEXT:                 if [[V_36]] > 4000 {
// CHECK-NEXT:                     break;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     let mut [[V_37:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                     pc = unsafe { [[V_37]].add(1) };
// CHECK-NEXT:                     __slate_state = table.0[unsafe { (*[[V_37]] as i32) as usize }] as usize;
// CHECK-NEXT:                     match __slate_state {
// CHECK-NEXT:                         22 => {
// CHECK-NEXT:                             break;
// CHECK-NEXT:                         }
// CHECK-NEXT:                         _ => {}
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     acc * 10000 + steps
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static table: __SlateAlign16<[*mut (); 9]> = __SlateAlign16(
// CHECK-NEXT:     [
// CHECK-NEXT:         4usize as *mut (),
// CHECK-NEXT:         5usize as *mut (),
// CHECK-NEXT:         6usize as *mut (),
// CHECK-NEXT:         7usize as *mut (),
// CHECK-NEXT:         8usize as *mut (),
// CHECK-NEXT:         9usize as *mut (),
// CHECK-NEXT:         10usize as *mut (),
// CHECK-NEXT:         11usize as *mut (),
// CHECK-NEXT:         22usize as *mut (),
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut code: __SlateAlign16<[u8; 512]> = __SlateAlign16([0u8; 512]);
// CHECK-NEXT:     for i in 0i32..511i32 {
// CHECK-NEXT:         code.0[i as usize] = ((i * 37 + 11) % 8) as u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     code.0[511] = 8;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%ld %ld\n".as_ptr(),
// CHECK-NEXT:             run(code.0.as_mut_ptr() as *const u8, 7i64),
// CHECK-NEXT:             run(code.0.as_mut_ptr().add(100) as *const u8, 12345i64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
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
