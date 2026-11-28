#include <stdio.h>

static long run(const unsigned char *code, long seed) {
    static void *const table[] = {&&op_0, &&op_1, &&op_2, &&op_3, &&op_4, &&op_5, &&op_6, &&op_7, &&op_8, &&op_9, &&op_10, &&op_11, &&op_12, &&op_13, &&op_14, &&op_15, &&op_16, &&op_17, &&op_18, &&op_19, &&op_20, &&op_21, &&op_22, &&op_23, &&op_24, &&op_25, &&op_26, &&op_27, &&op_28, &&op_29, &&op_30, &&op_31, &&op_32, &&op_33, &&op_34, &&op_35, &&op_36, &&op_37, &&op_38, &&op_39, &&op_40, &&op_41, &&op_42, &&op_43, &&op_44, &&op_45, &&op_46, &&op_47, &&op_48, &&op_49, &&op_50, &&op_51, &&op_52, &&op_53, &&op_54, &&op_55, &&op_56, &&op_57, &&op_58, &&op_59, &&op_60, &&op_61, &&op_62, &&op_63, &&op_64, &&op_65, &&op_halt};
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
op_8:
    acc = (acc * 3 + 8) % 1000003;
    if (acc & 1) {
        d = (double)acc / 3.0;
        goto fp_tail;
    } else {
        while (acc > 1000) acc /= 3;
    }
    if (acc % 13 == 1) goto out_8;
    if (acc % 13 == 2) goto out_9;
    NEXT;
op_9:
    acc = (acc * 4 + 9) % 1000003;
    if (acc % 13 == 1) goto out_9;
    if (acc % 13 == 2) goto out_10;
    NEXT;
op_10:
    acc = (acc * 5 + 10) % 1000003;
    if (acc % 13 == 1) goto out_10;
    if (acc % 13 == 2) goto out_11;
    NEXT;
op_11:
    acc = (acc * 6 + 11) % 1000003;
    if (acc & 64) goto op_12;
    if (acc % 13 == 1) goto out_11;
    if (acc % 13 == 2) goto out_12;
    NEXT;
op_12:
    acc = (acc * 7 + 12) % 1000003;
    if (acc % 13 == 1) goto out_12;
    if (acc % 13 == 2) goto out_13;
    NEXT;
op_13:
    acc = (acc * 8 + 13) % 1000003;
    if (acc % 13 == 1) goto out_13;
    if (acc % 13 == 2) goto out_14;
    NEXT;
op_14:
    acc = (acc * 2 + 14) % 1000003;
    if (acc % 13 == 1) goto out_14;
    if (acc % 13 == 2) goto out_15;
    NEXT;
op_15:
    acc = (acc * 3 + 15) % 1000003;
    if (acc % 13 == 1) goto out_15;
    if (acc % 13 == 2) goto out_16;
    NEXT;
op_16:
    acc = (acc * 4 + 16) % 1000003;
    if (acc & 1) {
        d = (double)acc / 3.0;
        goto fp_tail;
    } else {
        while (acc > 1000) acc /= 3;
    }
    if (acc % 13 == 1) goto out_16;
    if (acc % 13 == 2) goto out_17;
    NEXT;
op_17:
    acc = (acc * 5 + 17) % 1000003;
    if (acc % 13 == 1) goto out_17;
    if (acc % 13 == 2) goto out_18;
    NEXT;
op_18:
    acc = (acc * 6 + 18) % 1000003;
    if (acc % 13 == 1) goto out_18;
    if (acc % 13 == 2) goto out_19;
    NEXT;
op_19:
    acc = (acc * 7 + 19) % 1000003;
    if (acc & 64) goto op_20;
    if (acc % 13 == 1) goto out_19;
    if (acc % 13 == 2) goto out_20;
    NEXT;
op_20:
    acc = (acc * 8 + 20) % 1000003;
    if (acc % 13 == 1) goto out_20;
    if (acc % 13 == 2) goto out_21;
    NEXT;
op_21:
    acc = (acc * 2 + 21) % 1000003;
    if (acc % 13 == 1) goto out_21;
    if (acc % 13 == 2) goto out_22;
    NEXT;
op_22:
    acc = (acc * 3 + 22) % 1000003;
    if (acc % 13 == 1) goto out_22;
    if (acc % 13 == 2) goto out_23;
    NEXT;
op_23:
    acc = (acc * 4 + 23) % 1000003;
    if (acc % 13 == 1) goto out_23;
    if (acc % 13 == 2) goto out_24;
    NEXT;
op_24:
    acc = (acc * 5 + 24) % 1000003;
    if (acc & 1) {
        d = (double)acc / 3.0;
        goto fp_tail;
    } else {
        while (acc > 1000) acc /= 3;
    }
    if (acc % 13 == 1) goto out_24;
    if (acc % 13 == 2) goto out_25;
    NEXT;
op_25:
    acc = (acc * 6 + 25) % 1000003;
    if (acc % 13 == 1) goto out_25;
    if (acc % 13 == 2) goto out_26;
    NEXT;
op_26:
    acc = (acc * 7 + 26) % 1000003;
    if (acc % 13 == 1) goto out_26;
    if (acc % 13 == 2) goto out_27;
    NEXT;
op_27:
    acc = (acc * 8 + 27) % 1000003;
    if (acc & 64) goto op_28;
    if (acc % 13 == 1) goto out_27;
    if (acc % 13 == 2) goto out_28;
    NEXT;
op_28:
    acc = (acc * 2 + 28) % 1000003;
    if (acc % 13 == 1) goto out_28;
    if (acc % 13 == 2) goto out_29;
    NEXT;
op_29:
    acc = (acc * 3 + 29) % 1000003;
    if (acc % 13 == 1) goto out_29;
    if (acc % 13 == 2) goto out_30;
    NEXT;
op_30:
    acc = (acc * 4 + 30) % 1000003;
    if (acc % 13 == 1) goto out_30;
    if (acc % 13 == 2) goto out_31;
    NEXT;
op_31:
    acc = (acc * 5 + 31) % 1000003;
    if (acc % 13 == 1) goto out_31;
    if (acc % 13 == 2) goto out_32;
    NEXT;
op_32:
    acc = (acc * 6 + 32) % 1000003;
    if (acc & 1) {
        d = (double)acc / 3.0;
        goto fp_tail;
    } else {
        while (acc > 1000) acc /= 3;
    }
    if (acc % 13 == 1) goto out_32;
    if (acc % 13 == 2) goto out_33;
    NEXT;
op_33:
    acc = (acc * 7 + 33) % 1000003;
    if (acc % 13 == 1) goto out_33;
    if (acc % 13 == 2) goto out_34;
    NEXT;
op_34:
    acc = (acc * 8 + 34) % 1000003;
    if (acc % 13 == 1) goto out_34;
    if (acc % 13 == 2) goto out_35;
    NEXT;
op_35:
    acc = (acc * 2 + 35) % 1000003;
    if (acc & 64) goto op_36;
    if (acc % 13 == 1) goto out_35;
    if (acc % 13 == 2) goto out_36;
    NEXT;
op_36:
    acc = (acc * 3 + 36) % 1000003;
    if (acc % 13 == 1) goto out_36;
    if (acc % 13 == 2) goto out_37;
    NEXT;
op_37:
    acc = (acc * 4 + 37) % 1000003;
    if (acc % 13 == 1) goto out_37;
    if (acc % 13 == 2) goto out_38;
    NEXT;
op_38:
    acc = (acc * 5 + 38) % 1000003;
    if (acc % 13 == 1) goto out_38;
    if (acc % 13 == 2) goto out_39;
    NEXT;
op_39:
    acc = (acc * 6 + 39) % 1000003;
    if (acc % 13 == 1) goto out_39;
    if (acc % 13 == 2) goto out_40;
    NEXT;
op_40:
    acc = (acc * 7 + 40) % 1000003;
    if (acc & 1) {
        d = (double)acc / 3.0;
        goto fp_tail;
    } else {
        while (acc > 1000) acc /= 3;
    }
    if (acc % 13 == 1) goto out_40;
    if (acc % 13 == 2) goto out_41;
    NEXT;
op_41:
    acc = (acc * 8 + 41) % 1000003;
    if (acc % 13 == 1) goto out_41;
    if (acc % 13 == 2) goto out_42;
    NEXT;
op_42:
    acc = (acc * 2 + 42) % 1000003;
    if (acc % 13 == 1) goto out_42;
    if (acc % 13 == 2) goto out_43;
    NEXT;
op_43:
    acc = (acc * 3 + 43) % 1000003;
    if (acc & 64) goto op_44;
    if (acc % 13 == 1) goto out_43;
    if (acc % 13 == 2) goto out_44;
    NEXT;
op_44:
    acc = (acc * 4 + 44) % 1000003;
    if (acc % 13 == 1) goto out_44;
    if (acc % 13 == 2) goto out_45;
    NEXT;
op_45:
    acc = (acc * 5 + 45) % 1000003;
    if (acc % 13 == 1) goto out_45;
    if (acc % 13 == 2) goto out_46;
    NEXT;
op_46:
    acc = (acc * 6 + 46) % 1000003;
    if (acc % 13 == 1) goto out_46;
    if (acc % 13 == 2) goto out_47;
    NEXT;
op_47:
    acc = (acc * 7 + 47) % 1000003;
    if (acc % 13 == 1) goto out_47;
    if (acc % 13 == 2) goto out_48;
    NEXT;
op_48:
    acc = (acc * 8 + 48) % 1000003;
    if (acc & 1) {
        d = (double)acc / 3.0;
        goto fp_tail;
    } else {
        while (acc > 1000) acc /= 3;
    }
    if (acc % 13 == 1) goto out_48;
    if (acc % 13 == 2) goto out_49;
    NEXT;
op_49:
    acc = (acc * 2 + 49) % 1000003;
    if (acc % 13 == 1) goto out_49;
    if (acc % 13 == 2) goto out_50;
    NEXT;
op_50:
    acc = (acc * 3 + 50) % 1000003;
    if (acc % 13 == 1) goto out_50;
    if (acc % 13 == 2) goto out_51;
    NEXT;
op_51:
    acc = (acc * 4 + 51) % 1000003;
    if (acc & 64) goto op_52;
    if (acc % 13 == 1) goto out_51;
    if (acc % 13 == 2) goto out_52;
    NEXT;
op_52:
    acc = (acc * 5 + 52) % 1000003;
    if (acc % 13 == 1) goto out_52;
    if (acc % 13 == 2) goto out_53;
    NEXT;
op_53:
    acc = (acc * 6 + 53) % 1000003;
    if (acc % 13 == 1) goto out_53;
    if (acc % 13 == 2) goto out_54;
    NEXT;
op_54:
    acc = (acc * 7 + 54) % 1000003;
    if (acc % 13 == 1) goto out_54;
    if (acc % 13 == 2) goto out_55;
    NEXT;
op_55:
    acc = (acc * 8 + 55) % 1000003;
    if (acc % 13 == 1) goto out_55;
    if (acc % 13 == 2) goto out_56;
    NEXT;
op_56:
    acc = (acc * 2 + 56) % 1000003;
    if (acc & 1) {
        d = (double)acc / 3.0;
        goto fp_tail;
    } else {
        while (acc > 1000) acc /= 3;
    }
    if (acc % 13 == 1) goto out_56;
    if (acc % 13 == 2) goto out_57;
    NEXT;
op_57:
    acc = (acc * 3 + 57) % 1000003;
    if (acc % 13 == 1) goto out_57;
    if (acc % 13 == 2) goto out_58;
    NEXT;
op_58:
    acc = (acc * 4 + 58) % 1000003;
    if (acc % 13 == 1) goto out_58;
    if (acc % 13 == 2) goto out_59;
    NEXT;
op_59:
    acc = (acc * 5 + 59) % 1000003;
    if (acc & 64) goto op_60;
    if (acc % 13 == 1) goto out_59;
    if (acc % 13 == 2) goto out_60;
    NEXT;
op_60:
    acc = (acc * 6 + 60) % 1000003;
    if (acc % 13 == 1) goto out_60;
    if (acc % 13 == 2) goto out_61;
    NEXT;
op_61:
    acc = (acc * 7 + 61) % 1000003;
    if (acc % 13 == 1) goto out_61;
    if (acc % 13 == 2) goto out_62;
    NEXT;
op_62:
    acc = (acc * 8 + 62) % 1000003;
    if (acc % 13 == 1) goto out_62;
    if (acc % 13 == 2) goto out_63;
    NEXT;
op_63:
    acc = (acc * 2 + 63) % 1000003;
    if (acc % 13 == 1) goto out_63;
    if (acc % 13 == 2) goto out_64;
    NEXT;
op_64:
    acc = (acc * 3 + 64) % 1000003;
    if (acc & 1) {
        d = (double)acc / 3.0;
        goto fp_tail;
    } else {
        while (acc > 1000) acc /= 3;
    }
    if (acc % 13 == 1) goto out_64;
    if (acc % 13 == 2) goto out_65;
    NEXT;
op_65:
    acc = (acc * 4 + 65) % 1000003;
    if (acc % 13 == 1) goto out_65;
    if (acc % 13 == 2) goto out_66;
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
out_9:
    acc = acc * 3 + 9;
    NEXT;
out_10:
    acc = acc * 3 + 10;
    NEXT;
out_11:
    acc = acc * 3 + 11;
    NEXT;
out_12:
    acc = acc * 3 + 12;
    NEXT;
out_13:
    acc = acc * 3 + 13;
    NEXT;
out_14:
    acc = acc * 3 + 14;
    NEXT;
out_15:
    acc = acc * 3 + 15;
    NEXT;
out_16:
    acc = acc * 3 + 16;
    NEXT;
out_17:
    acc = acc * 3 + 17;
    NEXT;
out_18:
    acc = acc * 3 + 18;
    NEXT;
out_19:
    acc = acc * 3 + 19;
    NEXT;
out_20:
    acc = acc * 3 + 20;
    NEXT;
out_21:
    acc = acc * 3 + 21;
    NEXT;
out_22:
    acc = acc * 3 + 22;
    NEXT;
out_23:
    acc = acc * 3 + 23;
    NEXT;
out_24:
    acc = acc * 3 + 24;
    NEXT;
out_25:
    acc = acc * 3 + 25;
    NEXT;
out_26:
    acc = acc * 3 + 26;
    NEXT;
out_27:
    acc = acc * 3 + 27;
    NEXT;
out_28:
    acc = acc * 3 + 28;
    NEXT;
out_29:
    acc = acc * 3 + 29;
    NEXT;
out_30:
    acc = acc * 3 + 30;
    NEXT;
out_31:
    acc = acc * 3 + 31;
    NEXT;
out_32:
    acc = acc * 3 + 32;
    NEXT;
out_33:
    acc = acc * 3 + 33;
    NEXT;
out_34:
    acc = acc * 3 + 34;
    NEXT;
out_35:
    acc = acc * 3 + 35;
    NEXT;
out_36:
    acc = acc * 3 + 36;
    NEXT;
out_37:
    acc = acc * 3 + 37;
    NEXT;
out_38:
    acc = acc * 3 + 38;
    NEXT;
out_39:
    acc = acc * 3 + 39;
    NEXT;
out_40:
    acc = acc * 3 + 40;
    NEXT;
out_41:
    acc = acc * 3 + 41;
    NEXT;
out_42:
    acc = acc * 3 + 42;
    NEXT;
out_43:
    acc = acc * 3 + 43;
    NEXT;
out_44:
    acc = acc * 3 + 44;
    NEXT;
out_45:
    acc = acc * 3 + 45;
    NEXT;
out_46:
    acc = acc * 3 + 46;
    NEXT;
out_47:
    acc = acc * 3 + 47;
    NEXT;
out_48:
    acc = acc * 3 + 48;
    NEXT;
out_49:
    acc = acc * 3 + 49;
    NEXT;
out_50:
    acc = acc * 3 + 50;
    NEXT;
out_51:
    acc = acc * 3 + 51;
    NEXT;
out_52:
    acc = acc * 3 + 52;
    NEXT;
out_53:
    acc = acc * 3 + 53;
    NEXT;
out_54:
    acc = acc * 3 + 54;
    NEXT;
out_55:
    acc = acc * 3 + 55;
    NEXT;
out_56:
    acc = acc * 3 + 56;
    NEXT;
out_57:
    acc = acc * 3 + 57;
    NEXT;
out_58:
    acc = acc * 3 + 58;
    NEXT;
out_59:
    acc = acc * 3 + 59;
    NEXT;
out_60:
    acc = acc * 3 + 60;
    NEXT;
out_61:
    acc = acc * 3 + 61;
    NEXT;
out_62:
    acc = acc * 3 + 62;
    NEXT;
out_63:
    acc = acc * 3 + 63;
    NEXT;
out_64:
    acc = acc * 3 + 64;
    NEXT;
out_65:
    acc = acc * 3 + 65;
    NEXT;
out_66:
    acc = acc * 3 + 66;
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
        code[i] = (unsigned char)((i * 37 + 11) % 66);
    code[511] = 66;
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
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn fflush(_0: *mut slate_support::FILE) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: fn run(code: *const u8, seed: i64) -> i64 {
// CHECK-NEXT:     let mut pc: *const u8 = code;
// CHECK-NEXT:     let mut acc: i64 = seed;
// CHECK-NEXT:     let mut steps: i64 = 0;
// CHECK-NEXT:     let mut d: f64 = 0 as f64;
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_1:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_2:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_3:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_4:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_5:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_6:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_7:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_8:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_9:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_10:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_11:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_12:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_13:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_14:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_15:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_16:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_17:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_18:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_19:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_20:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_21:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_22:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_23:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_24:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_25:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_26:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_27:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_28:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_29:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_30:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_31:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_32:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_33:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_34:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_35:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_36:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_37:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_38:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_39:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_40:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_41:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_42:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_43:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_44:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_45:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_46:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_47:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_48:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_49:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_50:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_51:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_52:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_53:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_54:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_55:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_56:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_57:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_58:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_59:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_60:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_61:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_62:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_63:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_64:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_65:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_66:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_67:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_68:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_69:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_70:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_71:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_72:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_73:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_74:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_75:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_76:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_77:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_78:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_79:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_80:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_81:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_82:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_83:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_84:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_85:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_86:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_87:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_88:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_89:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_90:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_91:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_92:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_93:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_94:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_95:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_96:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_97:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_98:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_99:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_100:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_101:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_102:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_103:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_104:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_105:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_106:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_107:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_108:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_109:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_110:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_111:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_112:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_113:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_114:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_115:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_116:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_117:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_118:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_119:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_120:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_121:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_122:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_123:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_124:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_125:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_126:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_127:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_128:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_129:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_130:__v[0-9]+]]: *const u8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[V_131:__v[0-9]+]]: i64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut __slate_state: usize = 446usize;
// CHECK-NEXT:     '__slate_dispatch: loop {
// CHECK-NEXT:         match __slate_state {
// CHECK-NEXT:             138 => {
// CHECK-NEXT:                 return acc * 10000 + steps;
// CHECK-NEXT:             }
// CHECK-NEXT:             69 => {
// CHECK-NEXT:                 acc = (acc * 4 + 65) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 65;
// CHECK-NEXT:                     [[V_3]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_3]];
// CHECK-NEXT:                     if [[V_3]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_2]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_2]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_2]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 66;
// CHECK-NEXT:                         let [[V_132:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_132]];
// CHECK-NEXT:                         if [[V_132]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_133:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_133]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_133]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_134:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_134]];
// CHECK-NEXT:                         if [[V_134]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_135:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_135]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_135]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             68 => {
// CHECK-NEXT:                 acc = (acc * 3 + 64) % 1000003;
// CHECK-NEXT:                 if acc & 1 != 0 {
// CHECK-NEXT:                     d = (acc as f64) / 3.0f64;
// CHECK-NEXT:                     acc = ((d * 2.0f64) as i64) % 1000003;
// CHECK-NEXT:                     [[V_1]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_1]];
// CHECK-NEXT:                     if [[V_1]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_0]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_0]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_0]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     loop {
// CHECK-NEXT:                         if acc > 1000 {
// CHECK-NEXT:                             acc /= 3;
// CHECK-NEXT:                             continue;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             if acc % 13 == 1 {
// CHECK-NEXT:                                 acc = acc * 3 + 64;
// CHECK-NEXT:                                 [[V_5]] = steps + 1;
// CHECK-NEXT:                                 steps = [[V_5]];
// CHECK-NEXT:                                 if [[V_5]] > 4000 {
// CHECK-NEXT:                                     __slate_state = 138usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     [[V_4]] = pc;
// CHECK-NEXT:                                     pc = unsafe { [[V_4]].add(1) };
// CHECK-NEXT:                                     __slate_state = table.0[unsafe { (*[[V_4]] as i32) as usize }]
// CHECK-NEXT:                                         as usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 if acc % 13 == 2 {
// CHECK-NEXT:                                     acc = acc * 3 + 65;
// CHECK-NEXT:                                     [[V_3]] = steps + 1;
// CHECK-NEXT:                                     steps = [[V_3]];
// CHECK-NEXT:                                     if [[V_3]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         [[V_2]] = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_2]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe { (*[[V_2]] as i32) as usize }]
// CHECK-NEXT:                                             as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     let [[V_136:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                     steps = [[V_136]];
// CHECK-NEXT:                                     if [[V_136]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         let [[V_137:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_137]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe {
// CHECK-NEXT:                                             (*[[V_137]] as i32) as usize
// CHECK-NEXT:                                         }] as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             67 => {
// CHECK-NEXT:                 acc = (acc * 2 + 63) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 63;
// CHECK-NEXT:                     [[V_7]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_7]];
// CHECK-NEXT:                     if [[V_7]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_6]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_6]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_6]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 64;
// CHECK-NEXT:                         [[V_5]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_5]];
// CHECK-NEXT:                         if [[V_5]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_4]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_4]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_4]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_138:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_138]];
// CHECK-NEXT:                         if [[V_138]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_139:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_139]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_139]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             66 => {
// CHECK-NEXT:                 acc = (acc * 8 + 62) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 62;
// CHECK-NEXT:                     [[V_9]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_9]];
// CHECK-NEXT:                     if [[V_9]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_8]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_8]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_8]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 63;
// CHECK-NEXT:                         [[V_7]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_7]];
// CHECK-NEXT:                         if [[V_7]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_6]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_6]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_6]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_140:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_140]];
// CHECK-NEXT:                         if [[V_140]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_141:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_141]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_141]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             65 => {
// CHECK-NEXT:                 acc = (acc * 7 + 61) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 61;
// CHECK-NEXT:                     [[V_11]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_11]];
// CHECK-NEXT:                     if [[V_11]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_10]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_10]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_10]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 62;
// CHECK-NEXT:                         [[V_9]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_9]];
// CHECK-NEXT:                         if [[V_9]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_8]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_8]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_8]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_142:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_142]];
// CHECK-NEXT:                         if [[V_142]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_143:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_143]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_143]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             64 => {
// CHECK-NEXT:                 acc = (acc * 6 + 60) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 60;
// CHECK-NEXT:                     [[V_13]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_13]];
// CHECK-NEXT:                     if [[V_13]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_12]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_12]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_12]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 61;
// CHECK-NEXT:                         [[V_11]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_11]];
// CHECK-NEXT:                         if [[V_11]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_10]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_10]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_10]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_144:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_144]];
// CHECK-NEXT:                         if [[V_144]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_145:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_145]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_145]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             63 => {
// CHECK-NEXT:                 acc = (acc * 5 + 59) % 1000003;
// CHECK-NEXT:                 if acc & 64 != 0 {
// CHECK-NEXT:                     __slate_state = 64usize;
// CHECK-NEXT:                     continue '__slate_dispatch;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 1 {
// CHECK-NEXT:                         acc = acc * 3 + 59;
// CHECK-NEXT:                         [[V_15]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_15]];
// CHECK-NEXT:                         if [[V_15]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_14]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_14]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_14]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         if acc % 13 == 2 {
// CHECK-NEXT:                             acc = acc * 3 + 60;
// CHECK-NEXT:                             [[V_13]] = steps + 1;
// CHECK-NEXT:                             steps = [[V_13]];
// CHECK-NEXT:                             if [[V_13]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 [[V_12]] = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_12]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe { (*[[V_12]] as i32) as usize }]
// CHECK-NEXT:                                     as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_146:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                             steps = [[V_146]];
// CHECK-NEXT:                             if [[V_146]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 let [[V_147:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_147]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe {
// CHECK-NEXT:                                     (*[[V_147]] as i32) as usize
// CHECK-NEXT:                                 }] as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             62 => {
// CHECK-NEXT:                 acc = (acc * 4 + 58) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 58;
// CHECK-NEXT:                     [[V_17]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_17]];
// CHECK-NEXT:                     if [[V_17]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_16]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_16]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_16]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 59;
// CHECK-NEXT:                         [[V_15]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_15]];
// CHECK-NEXT:                         if [[V_15]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_14]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_14]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_14]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_148:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_148]];
// CHECK-NEXT:                         if [[V_148]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_149:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_149]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_149]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             61 => {
// CHECK-NEXT:                 acc = (acc * 3 + 57) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 57;
// CHECK-NEXT:                     [[V_19]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_19]];
// CHECK-NEXT:                     if [[V_19]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_18]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_18]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_18]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 58;
// CHECK-NEXT:                         [[V_17]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_17]];
// CHECK-NEXT:                         if [[V_17]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_16]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_16]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_16]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_150:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_150]];
// CHECK-NEXT:                         if [[V_150]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_151:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_151]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_151]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             60 => {
// CHECK-NEXT:                 acc = (acc * 2 + 56) % 1000003;
// CHECK-NEXT:                 if acc & 1 != 0 {
// CHECK-NEXT:                     d = (acc as f64) / 3.0f64;
// CHECK-NEXT:                     acc = ((d * 2.0f64) as i64) % 1000003;
// CHECK-NEXT:                     [[V_1]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_1]];
// CHECK-NEXT:                     if [[V_1]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_0]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_0]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_0]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     loop {
// CHECK-NEXT:                         if acc > 1000 {
// CHECK-NEXT:                             acc /= 3;
// CHECK-NEXT:                             continue;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             if acc % 13 == 1 {
// CHECK-NEXT:                                 acc = acc * 3 + 56;
// CHECK-NEXT:                                 [[V_21]] = steps + 1;
// CHECK-NEXT:                                 steps = [[V_21]];
// CHECK-NEXT:                                 if [[V_21]] > 4000 {
// CHECK-NEXT:                                     __slate_state = 138usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     [[V_20]] = pc;
// CHECK-NEXT:                                     pc = unsafe { [[V_20]].add(1) };
// CHECK-NEXT:                                     __slate_state = table.0[unsafe { (*[[V_20]] as i32) as usize }]
// CHECK-NEXT:                                         as usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 if acc % 13 == 2 {
// CHECK-NEXT:                                     acc = acc * 3 + 57;
// CHECK-NEXT:                                     [[V_19]] = steps + 1;
// CHECK-NEXT:                                     steps = [[V_19]];
// CHECK-NEXT:                                     if [[V_19]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         [[V_18]] = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_18]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe { (*[[V_18]] as i32) as usize }]
// CHECK-NEXT:                                             as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     let [[V_152:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                     steps = [[V_152]];
// CHECK-NEXT:                                     if [[V_152]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         let [[V_153:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_153]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe {
// CHECK-NEXT:                                             (*[[V_153]] as i32) as usize
// CHECK-NEXT:                                         }] as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             59 => {
// CHECK-NEXT:                 acc = (acc * 8 + 55) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 55;
// CHECK-NEXT:                     [[V_23]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_23]];
// CHECK-NEXT:                     if [[V_23]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_22]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_22]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_22]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 56;
// CHECK-NEXT:                         [[V_21]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_21]];
// CHECK-NEXT:                         if [[V_21]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_20]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_20]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_20]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_154:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_154]];
// CHECK-NEXT:                         if [[V_154]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_155:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_155]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_155]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             58 => {
// CHECK-NEXT:                 acc = (acc * 7 + 54) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 54;
// CHECK-NEXT:                     [[V_25]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_25]];
// CHECK-NEXT:                     if [[V_25]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_24]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_24]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_24]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 55;
// CHECK-NEXT:                         [[V_23]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_23]];
// CHECK-NEXT:                         if [[V_23]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_22]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_22]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_22]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_156:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_156]];
// CHECK-NEXT:                         if [[V_156]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_157:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_157]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_157]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             57 => {
// CHECK-NEXT:                 acc = (acc * 6 + 53) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 53;
// CHECK-NEXT:                     [[V_27]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_27]];
// CHECK-NEXT:                     if [[V_27]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_26]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_26]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_26]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 54;
// CHECK-NEXT:                         [[V_25]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_25]];
// CHECK-NEXT:                         if [[V_25]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_24]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_24]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_24]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_158:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_158]];
// CHECK-NEXT:                         if [[V_158]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_159:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_159]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_159]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             56 => {
// CHECK-NEXT:                 acc = (acc * 5 + 52) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 52;
// CHECK-NEXT:                     [[V_29]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_29]];
// CHECK-NEXT:                     if [[V_29]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_28]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_28]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_28]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 53;
// CHECK-NEXT:                         [[V_27]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_27]];
// CHECK-NEXT:                         if [[V_27]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_26]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_26]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_26]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_160:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_160]];
// CHECK-NEXT:                         if [[V_160]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_161:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_161]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_161]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             55 => {
// CHECK-NEXT:                 acc = (acc * 4 + 51) % 1000003;
// CHECK-NEXT:                 if acc & 64 != 0 {
// CHECK-NEXT:                     __slate_state = 56usize;
// CHECK-NEXT:                     continue '__slate_dispatch;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 1 {
// CHECK-NEXT:                         acc = acc * 3 + 51;
// CHECK-NEXT:                         [[V_31]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_31]];
// CHECK-NEXT:                         if [[V_31]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_30]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_30]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_30]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         if acc % 13 == 2 {
// CHECK-NEXT:                             acc = acc * 3 + 52;
// CHECK-NEXT:                             [[V_29]] = steps + 1;
// CHECK-NEXT:                             steps = [[V_29]];
// CHECK-NEXT:                             if [[V_29]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 [[V_28]] = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_28]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe { (*[[V_28]] as i32) as usize }]
// CHECK-NEXT:                                     as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_162:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                             steps = [[V_162]];
// CHECK-NEXT:                             if [[V_162]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 let [[V_163:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_163]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe {
// CHECK-NEXT:                                     (*[[V_163]] as i32) as usize
// CHECK-NEXT:                                 }] as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             54 => {
// CHECK-NEXT:                 acc = (acc * 3 + 50) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 50;
// CHECK-NEXT:                     [[V_33]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_33]];
// CHECK-NEXT:                     if [[V_33]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_32]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_32]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_32]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 51;
// CHECK-NEXT:                         [[V_31]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_31]];
// CHECK-NEXT:                         if [[V_31]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_30]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_30]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_30]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_164:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_164]];
// CHECK-NEXT:                         if [[V_164]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_165:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_165]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_165]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             53 => {
// CHECK-NEXT:                 acc = (acc * 2 + 49) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 49;
// CHECK-NEXT:                     [[V_35]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_35]];
// CHECK-NEXT:                     if [[V_35]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_34]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_34]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_34]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 50;
// CHECK-NEXT:                         [[V_33]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_33]];
// CHECK-NEXT:                         if [[V_33]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_32]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_32]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_32]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_166:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_166]];
// CHECK-NEXT:                         if [[V_166]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_167:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_167]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_167]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             52 => {
// CHECK-NEXT:                 acc = (acc * 8 + 48) % 1000003;
// CHECK-NEXT:                 if acc & 1 != 0 {
// CHECK-NEXT:                     d = (acc as f64) / 3.0f64;
// CHECK-NEXT:                     acc = ((d * 2.0f64) as i64) % 1000003;
// CHECK-NEXT:                     [[V_1]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_1]];
// CHECK-NEXT:                     if [[V_1]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_0]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_0]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_0]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     loop {
// CHECK-NEXT:                         if acc > 1000 {
// CHECK-NEXT:                             acc /= 3;
// CHECK-NEXT:                             continue;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             if acc % 13 == 1 {
// CHECK-NEXT:                                 acc = acc * 3 + 48;
// CHECK-NEXT:                                 [[V_37]] = steps + 1;
// CHECK-NEXT:                                 steps = [[V_37]];
// CHECK-NEXT:                                 if [[V_37]] > 4000 {
// CHECK-NEXT:                                     __slate_state = 138usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     [[V_36]] = pc;
// CHECK-NEXT:                                     pc = unsafe { [[V_36]].add(1) };
// CHECK-NEXT:                                     __slate_state = table.0[unsafe { (*[[V_36]] as i32) as usize }]
// CHECK-NEXT:                                         as usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 if acc % 13 == 2 {
// CHECK-NEXT:                                     acc = acc * 3 + 49;
// CHECK-NEXT:                                     [[V_35]] = steps + 1;
// CHECK-NEXT:                                     steps = [[V_35]];
// CHECK-NEXT:                                     if [[V_35]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         [[V_34]] = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_34]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe { (*[[V_34]] as i32) as usize }]
// CHECK-NEXT:                                             as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     let [[V_168:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                     steps = [[V_168]];
// CHECK-NEXT:                                     if [[V_168]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         let [[V_169:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_169]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe {
// CHECK-NEXT:                                             (*[[V_169]] as i32) as usize
// CHECK-NEXT:                                         }] as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             51 => {
// CHECK-NEXT:                 acc = (acc * 7 + 47) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 47;
// CHECK-NEXT:                     [[V_39]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_39]];
// CHECK-NEXT:                     if [[V_39]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_38]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_38]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_38]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 48;
// CHECK-NEXT:                         [[V_37]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_37]];
// CHECK-NEXT:                         if [[V_37]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_36]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_36]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_36]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_170:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_170]];
// CHECK-NEXT:                         if [[V_170]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_171:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_171]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_171]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             50 => {
// CHECK-NEXT:                 acc = (acc * 6 + 46) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 46;
// CHECK-NEXT:                     [[V_41]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_41]];
// CHECK-NEXT:                     if [[V_41]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_40]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_40]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_40]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 47;
// CHECK-NEXT:                         [[V_39]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_39]];
// CHECK-NEXT:                         if [[V_39]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_38]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_38]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_38]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_172:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_172]];
// CHECK-NEXT:                         if [[V_172]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_173:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_173]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_173]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             49 => {
// CHECK-NEXT:                 acc = (acc * 5 + 45) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 45;
// CHECK-NEXT:                     [[V_43]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_43]];
// CHECK-NEXT:                     if [[V_43]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_42]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_42]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_42]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 46;
// CHECK-NEXT:                         [[V_41]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_41]];
// CHECK-NEXT:                         if [[V_41]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_40]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_40]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_40]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_174:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_174]];
// CHECK-NEXT:                         if [[V_174]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_175:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_175]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_175]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             48 => {
// CHECK-NEXT:                 acc = (acc * 4 + 44) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 44;
// CHECK-NEXT:                     [[V_45]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_45]];
// CHECK-NEXT:                     if [[V_45]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_44]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_44]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_44]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 45;
// CHECK-NEXT:                         [[V_43]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_43]];
// CHECK-NEXT:                         if [[V_43]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_42]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_42]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_42]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_176:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_176]];
// CHECK-NEXT:                         if [[V_176]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_177:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_177]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_177]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             47 => {
// CHECK-NEXT:                 acc = (acc * 3 + 43) % 1000003;
// CHECK-NEXT:                 if acc & 64 != 0 {
// CHECK-NEXT:                     __slate_state = 48usize;
// CHECK-NEXT:                     continue '__slate_dispatch;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 1 {
// CHECK-NEXT:                         acc = acc * 3 + 43;
// CHECK-NEXT:                         [[V_47]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_47]];
// CHECK-NEXT:                         if [[V_47]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_46]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_46]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_46]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         if acc % 13 == 2 {
// CHECK-NEXT:                             acc = acc * 3 + 44;
// CHECK-NEXT:                             [[V_45]] = steps + 1;
// CHECK-NEXT:                             steps = [[V_45]];
// CHECK-NEXT:                             if [[V_45]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 [[V_44]] = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_44]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe { (*[[V_44]] as i32) as usize }]
// CHECK-NEXT:                                     as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_178:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                             steps = [[V_178]];
// CHECK-NEXT:                             if [[V_178]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 let [[V_179:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_179]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe {
// CHECK-NEXT:                                     (*[[V_179]] as i32) as usize
// CHECK-NEXT:                                 }] as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             46 => {
// CHECK-NEXT:                 acc = (acc * 2 + 42) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 42;
// CHECK-NEXT:                     [[V_49]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_49]];
// CHECK-NEXT:                     if [[V_49]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_48]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_48]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_48]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 43;
// CHECK-NEXT:                         [[V_47]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_47]];
// CHECK-NEXT:                         if [[V_47]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_46]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_46]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_46]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_180:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_180]];
// CHECK-NEXT:                         if [[V_180]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_181:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_181]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_181]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             45 => {
// CHECK-NEXT:                 acc = (acc * 8 + 41) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 41;
// CHECK-NEXT:                     [[V_51]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_51]];
// CHECK-NEXT:                     if [[V_51]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_50]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_50]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_50]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 42;
// CHECK-NEXT:                         [[V_49]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_49]];
// CHECK-NEXT:                         if [[V_49]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_48]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_48]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_48]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_182:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_182]];
// CHECK-NEXT:                         if [[V_182]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_183:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_183]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_183]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             44 => {
// CHECK-NEXT:                 acc = (acc * 7 + 40) % 1000003;
// CHECK-NEXT:                 if acc & 1 != 0 {
// CHECK-NEXT:                     d = (acc as f64) / 3.0f64;
// CHECK-NEXT:                     acc = ((d * 2.0f64) as i64) % 1000003;
// CHECK-NEXT:                     [[V_1]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_1]];
// CHECK-NEXT:                     if [[V_1]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_0]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_0]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_0]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     loop {
// CHECK-NEXT:                         if acc > 1000 {
// CHECK-NEXT:                             acc /= 3;
// CHECK-NEXT:                             continue;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             if acc % 13 == 1 {
// CHECK-NEXT:                                 acc = acc * 3 + 40;
// CHECK-NEXT:                                 [[V_53]] = steps + 1;
// CHECK-NEXT:                                 steps = [[V_53]];
// CHECK-NEXT:                                 if [[V_53]] > 4000 {
// CHECK-NEXT:                                     __slate_state = 138usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     [[V_52]] = pc;
// CHECK-NEXT:                                     pc = unsafe { [[V_52]].add(1) };
// CHECK-NEXT:                                     __slate_state = table.0[unsafe { (*[[V_52]] as i32) as usize }]
// CHECK-NEXT:                                         as usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 if acc % 13 == 2 {
// CHECK-NEXT:                                     acc = acc * 3 + 41;
// CHECK-NEXT:                                     [[V_51]] = steps + 1;
// CHECK-NEXT:                                     steps = [[V_51]];
// CHECK-NEXT:                                     if [[V_51]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         [[V_50]] = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_50]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe { (*[[V_50]] as i32) as usize }]
// CHECK-NEXT:                                             as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     let [[V_184:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                     steps = [[V_184]];
// CHECK-NEXT:                                     if [[V_184]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         let [[V_185:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_185]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe {
// CHECK-NEXT:                                             (*[[V_185]] as i32) as usize
// CHECK-NEXT:                                         }] as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             43 => {
// CHECK-NEXT:                 acc = (acc * 6 + 39) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 39;
// CHECK-NEXT:                     [[V_55]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_55]];
// CHECK-NEXT:                     if [[V_55]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_54]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_54]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_54]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 40;
// CHECK-NEXT:                         [[V_53]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_53]];
// CHECK-NEXT:                         if [[V_53]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_52]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_52]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_52]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_186:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_186]];
// CHECK-NEXT:                         if [[V_186]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_187:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_187]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_187]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             42 => {
// CHECK-NEXT:                 acc = (acc * 5 + 38) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 38;
// CHECK-NEXT:                     [[V_57]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_57]];
// CHECK-NEXT:                     if [[V_57]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_56]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_56]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_56]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 39;
// CHECK-NEXT:                         [[V_55]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_55]];
// CHECK-NEXT:                         if [[V_55]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_54]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_54]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_54]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_188:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_188]];
// CHECK-NEXT:                         if [[V_188]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_189:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_189]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_189]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             41 => {
// CHECK-NEXT:                 acc = (acc * 4 + 37) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 37;
// CHECK-NEXT:                     [[V_59]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_59]];
// CHECK-NEXT:                     if [[V_59]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_58]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_58]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_58]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 38;
// CHECK-NEXT:                         [[V_57]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_57]];
// CHECK-NEXT:                         if [[V_57]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_56]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_56]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_56]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_190:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_190]];
// CHECK-NEXT:                         if [[V_190]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_191:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_191]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_191]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             40 => {
// CHECK-NEXT:                 acc = (acc * 3 + 36) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 36;
// CHECK-NEXT:                     [[V_61]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_61]];
// CHECK-NEXT:                     if [[V_61]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_60]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_60]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_60]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 37;
// CHECK-NEXT:                         [[V_59]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_59]];
// CHECK-NEXT:                         if [[V_59]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_58]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_58]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_58]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_192:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_192]];
// CHECK-NEXT:                         if [[V_192]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_193:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_193]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_193]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             39 => {
// CHECK-NEXT:                 acc = (acc * 2 + 35) % 1000003;
// CHECK-NEXT:                 if acc & 64 != 0 {
// CHECK-NEXT:                     __slate_state = 40usize;
// CHECK-NEXT:                     continue '__slate_dispatch;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 1 {
// CHECK-NEXT:                         acc = acc * 3 + 35;
// CHECK-NEXT:                         [[V_63]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_63]];
// CHECK-NEXT:                         if [[V_63]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_62]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_62]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_62]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         if acc % 13 == 2 {
// CHECK-NEXT:                             acc = acc * 3 + 36;
// CHECK-NEXT:                             [[V_61]] = steps + 1;
// CHECK-NEXT:                             steps = [[V_61]];
// CHECK-NEXT:                             if [[V_61]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 [[V_60]] = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_60]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe { (*[[V_60]] as i32) as usize }]
// CHECK-NEXT:                                     as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_194:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                             steps = [[V_194]];
// CHECK-NEXT:                             if [[V_194]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 let [[V_195:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_195]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe {
// CHECK-NEXT:                                     (*[[V_195]] as i32) as usize
// CHECK-NEXT:                                 }] as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             38 => {
// CHECK-NEXT:                 acc = (acc * 8 + 34) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 34;
// CHECK-NEXT:                     [[V_65]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_65]];
// CHECK-NEXT:                     if [[V_65]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_64]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_64]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_64]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 35;
// CHECK-NEXT:                         [[V_63]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_63]];
// CHECK-NEXT:                         if [[V_63]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_62]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_62]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_62]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_196:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_196]];
// CHECK-NEXT:                         if [[V_196]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_197:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_197]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_197]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             37 => {
// CHECK-NEXT:                 acc = (acc * 7 + 33) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 33;
// CHECK-NEXT:                     [[V_67]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_67]];
// CHECK-NEXT:                     if [[V_67]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_66]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_66]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_66]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 34;
// CHECK-NEXT:                         [[V_65]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_65]];
// CHECK-NEXT:                         if [[V_65]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_64]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_64]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_64]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_198:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_198]];
// CHECK-NEXT:                         if [[V_198]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_199:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_199]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_199]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             36 => {
// CHECK-NEXT:                 acc = (acc * 6 + 32) % 1000003;
// CHECK-NEXT:                 if acc & 1 != 0 {
// CHECK-NEXT:                     d = (acc as f64) / 3.0f64;
// CHECK-NEXT:                     acc = ((d * 2.0f64) as i64) % 1000003;
// CHECK-NEXT:                     [[V_1]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_1]];
// CHECK-NEXT:                     if [[V_1]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_0]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_0]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_0]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     loop {
// CHECK-NEXT:                         if acc > 1000 {
// CHECK-NEXT:                             acc /= 3;
// CHECK-NEXT:                             continue;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             if acc % 13 == 1 {
// CHECK-NEXT:                                 acc = acc * 3 + 32;
// CHECK-NEXT:                                 [[V_69]] = steps + 1;
// CHECK-NEXT:                                 steps = [[V_69]];
// CHECK-NEXT:                                 if [[V_69]] > 4000 {
// CHECK-NEXT:                                     __slate_state = 138usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     [[V_68]] = pc;
// CHECK-NEXT:                                     pc = unsafe { [[V_68]].add(1) };
// CHECK-NEXT:                                     __slate_state = table.0[unsafe { (*[[V_68]] as i32) as usize }]
// CHECK-NEXT:                                         as usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 if acc % 13 == 2 {
// CHECK-NEXT:                                     acc = acc * 3 + 33;
// CHECK-NEXT:                                     [[V_67]] = steps + 1;
// CHECK-NEXT:                                     steps = [[V_67]];
// CHECK-NEXT:                                     if [[V_67]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         [[V_66]] = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_66]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe { (*[[V_66]] as i32) as usize }]
// CHECK-NEXT:                                             as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     let [[V_200:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                     steps = [[V_200]];
// CHECK-NEXT:                                     if [[V_200]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         let [[V_201:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_201]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe {
// CHECK-NEXT:                                             (*[[V_201]] as i32) as usize
// CHECK-NEXT:                                         }] as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             35 => {
// CHECK-NEXT:                 acc = (acc * 5 + 31) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 31;
// CHECK-NEXT:                     [[V_71]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_71]];
// CHECK-NEXT:                     if [[V_71]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_70]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_70]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_70]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 32;
// CHECK-NEXT:                         [[V_69]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_69]];
// CHECK-NEXT:                         if [[V_69]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_68]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_68]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_68]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_202:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_202]];
// CHECK-NEXT:                         if [[V_202]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_203:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_203]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_203]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             34 => {
// CHECK-NEXT:                 acc = (acc * 4 + 30) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 30;
// CHECK-NEXT:                     [[V_73]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_73]];
// CHECK-NEXT:                     if [[V_73]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_72]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_72]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_72]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 31;
// CHECK-NEXT:                         [[V_71]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_71]];
// CHECK-NEXT:                         if [[V_71]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_70]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_70]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_70]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_204:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_204]];
// CHECK-NEXT:                         if [[V_204]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_205:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_205]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_205]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             33 => {
// CHECK-NEXT:                 acc = (acc * 3 + 29) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 29;
// CHECK-NEXT:                     [[V_75]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_75]];
// CHECK-NEXT:                     if [[V_75]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_74]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_74]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_74]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 30;
// CHECK-NEXT:                         [[V_73]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_73]];
// CHECK-NEXT:                         if [[V_73]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_72]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_72]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_72]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_206:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_206]];
// CHECK-NEXT:                         if [[V_206]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_207:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_207]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_207]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             32 => {
// CHECK-NEXT:                 acc = (acc * 2 + 28) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 28;
// CHECK-NEXT:                     [[V_77]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_77]];
// CHECK-NEXT:                     if [[V_77]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_76]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_76]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_76]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 29;
// CHECK-NEXT:                         [[V_75]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_75]];
// CHECK-NEXT:                         if [[V_75]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_74]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_74]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_74]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_208:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_208]];
// CHECK-NEXT:                         if [[V_208]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_209:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_209]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_209]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             31 => {
// CHECK-NEXT:                 acc = (acc * 8 + 27) % 1000003;
// CHECK-NEXT:                 if acc & 64 != 0 {
// CHECK-NEXT:                     __slate_state = 32usize;
// CHECK-NEXT:                     continue '__slate_dispatch;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 1 {
// CHECK-NEXT:                         acc = acc * 3 + 27;
// CHECK-NEXT:                         [[V_79]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_79]];
// CHECK-NEXT:                         if [[V_79]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_78]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_78]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_78]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         if acc % 13 == 2 {
// CHECK-NEXT:                             acc = acc * 3 + 28;
// CHECK-NEXT:                             [[V_77]] = steps + 1;
// CHECK-NEXT:                             steps = [[V_77]];
// CHECK-NEXT:                             if [[V_77]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 [[V_76]] = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_76]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe { (*[[V_76]] as i32) as usize }]
// CHECK-NEXT:                                     as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_210:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                             steps = [[V_210]];
// CHECK-NEXT:                             if [[V_210]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 let [[V_211:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_211]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe {
// CHECK-NEXT:                                     (*[[V_211]] as i32) as usize
// CHECK-NEXT:                                 }] as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             30 => {
// CHECK-NEXT:                 acc = (acc * 7 + 26) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 26;
// CHECK-NEXT:                     [[V_81]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_81]];
// CHECK-NEXT:                     if [[V_81]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_80]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_80]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_80]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 27;
// CHECK-NEXT:                         [[V_79]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_79]];
// CHECK-NEXT:                         if [[V_79]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_78]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_78]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_78]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_212:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_212]];
// CHECK-NEXT:                         if [[V_212]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_213:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_213]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_213]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             29 => {
// CHECK-NEXT:                 acc = (acc * 6 + 25) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 25;
// CHECK-NEXT:                     [[V_83]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_83]];
// CHECK-NEXT:                     if [[V_83]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_82]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_82]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_82]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 26;
// CHECK-NEXT:                         [[V_81]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_81]];
// CHECK-NEXT:                         if [[V_81]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_80]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_80]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_80]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_214:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_214]];
// CHECK-NEXT:                         if [[V_214]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_215:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_215]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_215]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             28 => {
// CHECK-NEXT:                 acc = (acc * 5 + 24) % 1000003;
// CHECK-NEXT:                 if acc & 1 != 0 {
// CHECK-NEXT:                     d = (acc as f64) / 3.0f64;
// CHECK-NEXT:                     acc = ((d * 2.0f64) as i64) % 1000003;
// CHECK-NEXT:                     [[V_1]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_1]];
// CHECK-NEXT:                     if [[V_1]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_0]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_0]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_0]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     loop {
// CHECK-NEXT:                         if acc > 1000 {
// CHECK-NEXT:                             acc /= 3;
// CHECK-NEXT:                             continue;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             if acc % 13 == 1 {
// CHECK-NEXT:                                 acc = acc * 3 + 24;
// CHECK-NEXT:                                 [[V_85]] = steps + 1;
// CHECK-NEXT:                                 steps = [[V_85]];
// CHECK-NEXT:                                 if [[V_85]] > 4000 {
// CHECK-NEXT:                                     __slate_state = 138usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     [[V_84]] = pc;
// CHECK-NEXT:                                     pc = unsafe { [[V_84]].add(1) };
// CHECK-NEXT:                                     __slate_state = table.0[unsafe { (*[[V_84]] as i32) as usize }]
// CHECK-NEXT:                                         as usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 if acc % 13 == 2 {
// CHECK-NEXT:                                     acc = acc * 3 + 25;
// CHECK-NEXT:                                     [[V_83]] = steps + 1;
// CHECK-NEXT:                                     steps = [[V_83]];
// CHECK-NEXT:                                     if [[V_83]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         [[V_82]] = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_82]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe { (*[[V_82]] as i32) as usize }]
// CHECK-NEXT:                                             as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     let [[V_216:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                     steps = [[V_216]];
// CHECK-NEXT:                                     if [[V_216]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         let [[V_217:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_217]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe {
// CHECK-NEXT:                                             (*[[V_217]] as i32) as usize
// CHECK-NEXT:                                         }] as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             27 => {
// CHECK-NEXT:                 acc = (acc * 4 + 23) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 23;
// CHECK-NEXT:                     [[V_87]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_87]];
// CHECK-NEXT:                     if [[V_87]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_86]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_86]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_86]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 24;
// CHECK-NEXT:                         [[V_85]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_85]];
// CHECK-NEXT:                         if [[V_85]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_84]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_84]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_84]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_218:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_218]];
// CHECK-NEXT:                         if [[V_218]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_219:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_219]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_219]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             26 => {
// CHECK-NEXT:                 acc = (acc * 3 + 22) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 22;
// CHECK-NEXT:                     [[V_89]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_89]];
// CHECK-NEXT:                     if [[V_89]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_88]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_88]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_88]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 23;
// CHECK-NEXT:                         [[V_87]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_87]];
// CHECK-NEXT:                         if [[V_87]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_86]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_86]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_86]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_220:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_220]];
// CHECK-NEXT:                         if [[V_220]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_221:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_221]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_221]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             25 => {
// CHECK-NEXT:                 acc = (acc * 2 + 21) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 21;
// CHECK-NEXT:                     [[V_91]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_91]];
// CHECK-NEXT:                     if [[V_91]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_90]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_90]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_90]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 22;
// CHECK-NEXT:                         [[V_89]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_89]];
// CHECK-NEXT:                         if [[V_89]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_88]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_88]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_88]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_222:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_222]];
// CHECK-NEXT:                         if [[V_222]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_223:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_223]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_223]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             24 => {
// CHECK-NEXT:                 acc = (acc * 8 + 20) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 20;
// CHECK-NEXT:                     [[V_93]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_93]];
// CHECK-NEXT:                     if [[V_93]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_92]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_92]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_92]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 21;
// CHECK-NEXT:                         [[V_91]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_91]];
// CHECK-NEXT:                         if [[V_91]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_90]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_90]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_90]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_224:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_224]];
// CHECK-NEXT:                         if [[V_224]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_225:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_225]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_225]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             23 => {
// CHECK-NEXT:                 acc = (acc * 7 + 19) % 1000003;
// CHECK-NEXT:                 if acc & 64 != 0 {
// CHECK-NEXT:                     __slate_state = 24usize;
// CHECK-NEXT:                     continue '__slate_dispatch;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 1 {
// CHECK-NEXT:                         acc = acc * 3 + 19;
// CHECK-NEXT:                         [[V_95]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_95]];
// CHECK-NEXT:                         if [[V_95]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_94]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_94]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_94]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         if acc % 13 == 2 {
// CHECK-NEXT:                             acc = acc * 3 + 20;
// CHECK-NEXT:                             [[V_93]] = steps + 1;
// CHECK-NEXT:                             steps = [[V_93]];
// CHECK-NEXT:                             if [[V_93]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 [[V_92]] = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_92]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe { (*[[V_92]] as i32) as usize }]
// CHECK-NEXT:                                     as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_226:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                             steps = [[V_226]];
// CHECK-NEXT:                             if [[V_226]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 let [[V_227:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_227]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe {
// CHECK-NEXT:                                     (*[[V_227]] as i32) as usize
// CHECK-NEXT:                                 }] as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             22 => {
// CHECK-NEXT:                 acc = (acc * 6 + 18) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 18;
// CHECK-NEXT:                     [[V_97]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_97]];
// CHECK-NEXT:                     if [[V_97]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_96]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_96]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_96]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 19;
// CHECK-NEXT:                         [[V_95]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_95]];
// CHECK-NEXT:                         if [[V_95]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_94]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_94]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_94]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_228:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_228]];
// CHECK-NEXT:                         if [[V_228]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_229:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_229]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_229]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             21 => {
// CHECK-NEXT:                 acc = (acc * 5 + 17) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 17;
// CHECK-NEXT:                     [[V_99]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_99]];
// CHECK-NEXT:                     if [[V_99]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_98]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_98]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_98]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 18;
// CHECK-NEXT:                         [[V_97]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_97]];
// CHECK-NEXT:                         if [[V_97]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_96]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_96]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_96]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_230:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_230]];
// CHECK-NEXT:                         if [[V_230]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_231:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_231]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_231]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             20 => {
// CHECK-NEXT:                 acc = (acc * 4 + 16) % 1000003;
// CHECK-NEXT:                 if acc & 1 != 0 {
// CHECK-NEXT:                     d = (acc as f64) / 3.0f64;
// CHECK-NEXT:                     acc = ((d * 2.0f64) as i64) % 1000003;
// CHECK-NEXT:                     [[V_1]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_1]];
// CHECK-NEXT:                     if [[V_1]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_0]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_0]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_0]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     loop {
// CHECK-NEXT:                         if acc > 1000 {
// CHECK-NEXT:                             acc /= 3;
// CHECK-NEXT:                             continue;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             if acc % 13 == 1 {
// CHECK-NEXT:                                 acc = acc * 3 + 16;
// CHECK-NEXT:                                 [[V_101]] = steps + 1;
// CHECK-NEXT:                                 steps = [[V_101]];
// CHECK-NEXT:                                 if [[V_101]] > 4000 {
// CHECK-NEXT:                                     __slate_state = 138usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     [[V_100]] = pc;
// CHECK-NEXT:                                     pc = unsafe { [[V_100]].add(1) };
// CHECK-NEXT:                                     __slate_state = table.0[unsafe {
// CHECK-NEXT:                                         (*[[V_100]] as i32) as usize
// CHECK-NEXT:                                     }] as usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 if acc % 13 == 2 {
// CHECK-NEXT:                                     acc = acc * 3 + 17;
// CHECK-NEXT:                                     [[V_99]] = steps + 1;
// CHECK-NEXT:                                     steps = [[V_99]];
// CHECK-NEXT:                                     if [[V_99]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         [[V_98]] = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_98]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe {
// CHECK-NEXT:                                             (*[[V_98]] as i32) as usize
// CHECK-NEXT:                                         }] as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     let [[V_232:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                     steps = [[V_232]];
// CHECK-NEXT:                                     if [[V_232]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         let [[V_233:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_233]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe {
// CHECK-NEXT:                                             (*[[V_233]] as i32) as usize
// CHECK-NEXT:                                         }] as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             19 => {
// CHECK-NEXT:                 acc = (acc * 3 + 15) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 15;
// CHECK-NEXT:                     [[V_103]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_103]];
// CHECK-NEXT:                     if [[V_103]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_102]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_102]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_102]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 16;
// CHECK-NEXT:                         [[V_101]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_101]];
// CHECK-NEXT:                         if [[V_101]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_100]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_100]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_100]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_234:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_234]];
// CHECK-NEXT:                         if [[V_234]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_235:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_235]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_235]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             18 => {
// CHECK-NEXT:                 acc = (acc * 2 + 14) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 14;
// CHECK-NEXT:                     [[V_105]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_105]];
// CHECK-NEXT:                     if [[V_105]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_104]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_104]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_104]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 15;
// CHECK-NEXT:                         [[V_103]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_103]];
// CHECK-NEXT:                         if [[V_103]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_102]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_102]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_102]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_236:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_236]];
// CHECK-NEXT:                         if [[V_236]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_237:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_237]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_237]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             17 => {
// CHECK-NEXT:                 acc = (acc * 8 + 13) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 13;
// CHECK-NEXT:                     [[V_107]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_107]];
// CHECK-NEXT:                     if [[V_107]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_106]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_106]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_106]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 14;
// CHECK-NEXT:                         [[V_105]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_105]];
// CHECK-NEXT:                         if [[V_105]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_104]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_104]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_104]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_238:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_238]];
// CHECK-NEXT:                         if [[V_238]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_239:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_239]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_239]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             16 => {
// CHECK-NEXT:                 acc = (acc * 7 + 12) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 12;
// CHECK-NEXT:                     [[V_109]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_109]];
// CHECK-NEXT:                     if [[V_109]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_108]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_108]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_108]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 13;
// CHECK-NEXT:                         [[V_107]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_107]];
// CHECK-NEXT:                         if [[V_107]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_106]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_106]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_106]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_240:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_240]];
// CHECK-NEXT:                         if [[V_240]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_241:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_241]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_241]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             15 => {
// CHECK-NEXT:                 acc = (acc * 6 + 11) % 1000003;
// CHECK-NEXT:                 if acc & 64 != 0 {
// CHECK-NEXT:                     __slate_state = 16usize;
// CHECK-NEXT:                     continue '__slate_dispatch;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 1 {
// CHECK-NEXT:                         acc = acc * 3 + 11;
// CHECK-NEXT:                         [[V_111]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_111]];
// CHECK-NEXT:                         if [[V_111]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_110]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_110]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_110]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         if acc % 13 == 2 {
// CHECK-NEXT:                             acc = acc * 3 + 12;
// CHECK-NEXT:                             [[V_109]] = steps + 1;
// CHECK-NEXT:                             steps = [[V_109]];
// CHECK-NEXT:                             if [[V_109]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 [[V_108]] = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_108]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe {
// CHECK-NEXT:                                     (*[[V_108]] as i32) as usize
// CHECK-NEXT:                                 }] as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_242:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                             steps = [[V_242]];
// CHECK-NEXT:                             if [[V_242]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 let [[V_243:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_243]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe {
// CHECK-NEXT:                                     (*[[V_243]] as i32) as usize
// CHECK-NEXT:                                 }] as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             14 => {
// CHECK-NEXT:                 acc = (acc * 5 + 10) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 10;
// CHECK-NEXT:                     [[V_113]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_113]];
// CHECK-NEXT:                     if [[V_113]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_112]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_112]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_112]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 11;
// CHECK-NEXT:                         [[V_111]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_111]];
// CHECK-NEXT:                         if [[V_111]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_110]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_110]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_110]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_244:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_244]];
// CHECK-NEXT:                         if [[V_244]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_245:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_245]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_245]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             13 => {
// CHECK-NEXT:                 acc = (acc * 4 + 9) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 9;
// CHECK-NEXT:                     [[V_115]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_115]];
// CHECK-NEXT:                     if [[V_115]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_114]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_114]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_114]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 10;
// CHECK-NEXT:                         [[V_113]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_113]];
// CHECK-NEXT:                         if [[V_113]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_112]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_112]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_112]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_246:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_246]];
// CHECK-NEXT:                         if [[V_246]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_247:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_247]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_247]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             12 => {
// CHECK-NEXT:                 acc = (acc * 3 + 8) % 1000003;
// CHECK-NEXT:                 if acc & 1 != 0 {
// CHECK-NEXT:                     d = (acc as f64) / 3.0f64;
// CHECK-NEXT:                     acc = ((d * 2.0f64) as i64) % 1000003;
// CHECK-NEXT:                     [[V_1]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_1]];
// CHECK-NEXT:                     if [[V_1]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_0]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_0]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_0]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     loop {
// CHECK-NEXT:                         if acc > 1000 {
// CHECK-NEXT:                             acc /= 3;
// CHECK-NEXT:                             continue;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             if acc % 13 == 1 {
// CHECK-NEXT:                                 acc = acc * 3 + 8;
// CHECK-NEXT:                                 [[V_117]] = steps + 1;
// CHECK-NEXT:                                 steps = [[V_117]];
// CHECK-NEXT:                                 if [[V_117]] > 4000 {
// CHECK-NEXT:                                     __slate_state = 138usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     [[V_116]] = pc;
// CHECK-NEXT:                                     pc = unsafe { [[V_116]].add(1) };
// CHECK-NEXT:                                     __slate_state = table.0[unsafe {
// CHECK-NEXT:                                         (*[[V_116]] as i32) as usize
// CHECK-NEXT:                                     }] as usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 if acc % 13 == 2 {
// CHECK-NEXT:                                     acc = acc * 3 + 9;
// CHECK-NEXT:                                     [[V_115]] = steps + 1;
// CHECK-NEXT:                                     steps = [[V_115]];
// CHECK-NEXT:                                     if [[V_115]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         [[V_114]] = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_114]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe {
// CHECK-NEXT:                                             (*[[V_114]] as i32) as usize
// CHECK-NEXT:                                         }] as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     let [[V_248:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                     steps = [[V_248]];
// CHECK-NEXT:                                     if [[V_248]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         let [[V_249:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_249]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe {
// CHECK-NEXT:                                             (*[[V_249]] as i32) as usize
// CHECK-NEXT:                                         }] as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             11 => {
// CHECK-NEXT:                 acc = (acc * 2 + 7) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 7;
// CHECK-NEXT:                     [[V_119]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_119]];
// CHECK-NEXT:                     if [[V_119]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_118]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_118]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_118]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 8;
// CHECK-NEXT:                         [[V_117]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_117]];
// CHECK-NEXT:                         if [[V_117]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_116]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_116]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_116]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_250:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_250]];
// CHECK-NEXT:                         if [[V_250]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_251:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_251]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_251]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             10 => {
// CHECK-NEXT:                 acc = (acc * 8 + 6) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 6;
// CHECK-NEXT:                     [[V_121]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_121]];
// CHECK-NEXT:                     if [[V_121]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_120]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_120]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_120]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 7;
// CHECK-NEXT:                         [[V_119]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_119]];
// CHECK-NEXT:                         if [[V_119]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_118]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_118]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_118]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_252:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_252]];
// CHECK-NEXT:                         if [[V_252]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_253:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_253]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_253]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             9 => {
// CHECK-NEXT:                 acc = (acc * 7 + 5) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 5;
// CHECK-NEXT:                     [[V_123]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_123]];
// CHECK-NEXT:                     if [[V_123]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_122]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_122]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_122]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 6;
// CHECK-NEXT:                         [[V_121]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_121]];
// CHECK-NEXT:                         if [[V_121]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_120]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_120]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_120]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_254:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_254]];
// CHECK-NEXT:                         if [[V_254]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_255:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_255]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_255]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             8 => {
// CHECK-NEXT:                 acc = (acc * 6 + 4) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 4;
// CHECK-NEXT:                     [[V_125]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_125]];
// CHECK-NEXT:                     if [[V_125]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_124]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_124]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_124]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 5;
// CHECK-NEXT:                         [[V_123]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_123]];
// CHECK-NEXT:                         if [[V_123]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_122]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_122]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_122]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_256:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_256]];
// CHECK-NEXT:                         if [[V_256]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_257:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_257]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_257]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             7 => {
// CHECK-NEXT:                 acc = (acc * 5 + 3) % 1000003;
// CHECK-NEXT:                 if acc & 64 != 0 {
// CHECK-NEXT:                     __slate_state = 8usize;
// CHECK-NEXT:                     continue '__slate_dispatch;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 1 {
// CHECK-NEXT:                         acc = acc * 3 + 3;
// CHECK-NEXT:                         [[V_127]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_127]];
// CHECK-NEXT:                         if [[V_127]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_126]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_126]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_126]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         if acc % 13 == 2 {
// CHECK-NEXT:                             acc = acc * 3 + 4;
// CHECK-NEXT:                             [[V_125]] = steps + 1;
// CHECK-NEXT:                             steps = [[V_125]];
// CHECK-NEXT:                             if [[V_125]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 [[V_124]] = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_124]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe {
// CHECK-NEXT:                                     (*[[V_124]] as i32) as usize
// CHECK-NEXT:                                 }] as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_258:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                             steps = [[V_258]];
// CHECK-NEXT:                             if [[V_258]] > 4000 {
// CHECK-NEXT:                                 __slate_state = 138usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 let [[V_259:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                 pc = unsafe { [[V_259]].add(1) };
// CHECK-NEXT:                                 __slate_state = table.0[unsafe {
// CHECK-NEXT:                                     (*[[V_259]] as i32) as usize
// CHECK-NEXT:                                 }] as usize;
// CHECK-NEXT:                                 continue '__slate_dispatch;
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             6 => {
// CHECK-NEXT:                 acc = (acc * 4 + 2) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 2;
// CHECK-NEXT:                     [[V_129]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_129]];
// CHECK-NEXT:                     if [[V_129]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_128]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_128]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_128]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 3;
// CHECK-NEXT:                         [[V_127]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_127]];
// CHECK-NEXT:                         if [[V_127]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_126]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_126]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_126]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_260:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_260]];
// CHECK-NEXT:                         if [[V_260]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_261:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_261]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_261]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             5 => {
// CHECK-NEXT:                 acc = (acc * 3 + 1) % 1000003;
// CHECK-NEXT:                 if acc % 13 == 1 {
// CHECK-NEXT:                     acc = acc * 3 + 1;
// CHECK-NEXT:                     [[V_131]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_131]];
// CHECK-NEXT:                     if [[V_131]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_130]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_130]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_130]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if acc % 13 == 2 {
// CHECK-NEXT:                         acc = acc * 3 + 2;
// CHECK-NEXT:                         [[V_129]] = steps + 1;
// CHECK-NEXT:                         steps = [[V_129]];
// CHECK-NEXT:                         if [[V_129]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             [[V_128]] = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_128]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_128]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         let [[V_262:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                         steps = [[V_262]];
// CHECK-NEXT:                         if [[V_262]] > 4000 {
// CHECK-NEXT:                             __slate_state = 138usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             let [[V_263:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                             pc = unsafe { [[V_263]].add(1) };
// CHECK-NEXT:                             __slate_state = table.0[unsafe { (*[[V_263]] as i32) as usize }]
// CHECK-NEXT:                                 as usize;
// CHECK-NEXT:                             continue '__slate_dispatch;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             4 => {
// CHECK-NEXT:                 acc = (acc * 2 + 0) % 1000003;
// CHECK-NEXT:                 if acc & 1 != 0 {
// CHECK-NEXT:                     d = (acc as f64) / 3.0f64;
// CHECK-NEXT:                     acc = ((d * 2.0f64) as i64) % 1000003;
// CHECK-NEXT:                     [[V_1]] = steps + 1;
// CHECK-NEXT:                     steps = [[V_1]];
// CHECK-NEXT:                     if [[V_1]] > 4000 {
// CHECK-NEXT:                         __slate_state = 138usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         [[V_0]] = pc;
// CHECK-NEXT:                         pc = unsafe { [[V_0]].add(1) };
// CHECK-NEXT:                         __slate_state = table.0[unsafe { (*[[V_0]] as i32) as usize }]
// CHECK-NEXT:                             as usize;
// CHECK-NEXT:                         continue '__slate_dispatch;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     loop {
// CHECK-NEXT:                         if acc > 1000 {
// CHECK-NEXT:                             acc /= 3;
// CHECK-NEXT:                             continue;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             if acc % 13 == 1 {
// CHECK-NEXT:                                 acc = acc * 3 + 0;
// CHECK-NEXT:                                 let [[V_264:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                 steps = [[V_264]];
// CHECK-NEXT:                                 if [[V_264]] > 4000 {
// CHECK-NEXT:                                     __slate_state = 138usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     let [[V_265:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                     pc = unsafe { [[V_265]].add(1) };
// CHECK-NEXT:                                     __slate_state = table.0[unsafe {
// CHECK-NEXT:                                         (*[[V_265]] as i32) as usize
// CHECK-NEXT:                                     }] as usize;
// CHECK-NEXT:                                     continue '__slate_dispatch;
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             } else {
// CHECK-NEXT:                                 if acc % 13 == 2 {
// CHECK-NEXT:                                     acc = acc * 3 + 1;
// CHECK-NEXT:                                     [[V_131]] = steps + 1;
// CHECK-NEXT:                                     steps = [[V_131]];
// CHECK-NEXT:                                     if [[V_131]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         [[V_130]] = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_130]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe {
// CHECK-NEXT:                                             (*[[V_130]] as i32) as usize
// CHECK-NEXT:                                         }] as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 } else {
// CHECK-NEXT:                                     let [[V_266:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                                     steps = [[V_266]];
// CHECK-NEXT:                                     if [[V_266]] > 4000 {
// CHECK-NEXT:                                         __slate_state = 138usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     } else {
// CHECK-NEXT:                                         let [[V_267:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                                         pc = unsafe { [[V_267]].add(1) };
// CHECK-NEXT:                                         __slate_state = table.0[unsafe {
// CHECK-NEXT:                                             (*[[V_267]] as i32) as usize
// CHECK-NEXT:                                         }] as usize;
// CHECK-NEXT:                                         continue '__slate_dispatch;
// CHECK-NEXT:                                     }
// CHECK-NEXT:                                 }
// CHECK-NEXT:                             }
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             446 => {
// CHECK-NEXT:                 let [[V_268:__v[0-9]+]]: i64 = steps + 1;
// CHECK-NEXT:                 steps = [[V_268]];
// CHECK-NEXT:                 if [[V_268]] > 4000 {
// CHECK-NEXT:                     __slate_state = 138usize;
// CHECK-NEXT:                     continue '__slate_dispatch;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     let [[V_269:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                     pc = unsafe { [[V_269]].add(1) };
// CHECK-NEXT:                     __slate_state = table.0[unsafe { (*[[V_269]] as i32) as usize }]
// CHECK-NEXT:                         as usize;
// CHECK-NEXT:                     continue '__slate_dispatch;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             _ => {
// CHECK-NEXT:                 unreachable!();
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { core::mem::zeroed() }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static table: __SlateAlign16<[*mut (); 67]> = __SlateAlign16(
// CHECK-NEXT:     [
// CHECK-NEXT:         4usize as *mut (),
// CHECK-NEXT:         5usize as *mut (),
// CHECK-NEXT:         6usize as *mut (),
// CHECK-NEXT:         7usize as *mut (),
// CHECK-NEXT:         8usize as *mut (),
// CHECK-NEXT:         9usize as *mut (),
// CHECK-NEXT:         10usize as *mut (),
// CHECK-NEXT:         11usize as *mut (),
// CHECK-NEXT:         12usize as *mut (),
// CHECK-NEXT:         13usize as *mut (),
// CHECK-NEXT:         14usize as *mut (),
// CHECK-NEXT:         15usize as *mut (),
// CHECK-NEXT:         16usize as *mut (),
// CHECK-NEXT:         17usize as *mut (),
// CHECK-NEXT:         18usize as *mut (),
// CHECK-NEXT:         19usize as *mut (),
// CHECK-NEXT:         20usize as *mut (),
// CHECK-NEXT:         21usize as *mut (),
// CHECK-NEXT:         22usize as *mut (),
// CHECK-NEXT:         23usize as *mut (),
// CHECK-NEXT:         24usize as *mut (),
// CHECK-NEXT:         25usize as *mut (),
// CHECK-NEXT:         26usize as *mut (),
// CHECK-NEXT:         27usize as *mut (),
// CHECK-NEXT:         28usize as *mut (),
// CHECK-NEXT:         29usize as *mut (),
// CHECK-NEXT:         30usize as *mut (),
// CHECK-NEXT:         31usize as *mut (),
// CHECK-NEXT:         32usize as *mut (),
// CHECK-NEXT:         33usize as *mut (),
// CHECK-NEXT:         34usize as *mut (),
// CHECK-NEXT:         35usize as *mut (),
// CHECK-NEXT:         36usize as *mut (),
// CHECK-NEXT:         37usize as *mut (),
// CHECK-NEXT:         38usize as *mut (),
// CHECK-NEXT:         39usize as *mut (),
// CHECK-NEXT:         40usize as *mut (),
// CHECK-NEXT:         41usize as *mut (),
// CHECK-NEXT:         42usize as *mut (),
// CHECK-NEXT:         43usize as *mut (),
// CHECK-NEXT:         44usize as *mut (),
// CHECK-NEXT:         45usize as *mut (),
// CHECK-NEXT:         46usize as *mut (),
// CHECK-NEXT:         47usize as *mut (),
// CHECK-NEXT:         48usize as *mut (),
// CHECK-NEXT:         49usize as *mut (),
// CHECK-NEXT:         50usize as *mut (),
// CHECK-NEXT:         51usize as *mut (),
// CHECK-NEXT:         52usize as *mut (),
// CHECK-NEXT:         53usize as *mut (),
// CHECK-NEXT:         54usize as *mut (),
// CHECK-NEXT:         55usize as *mut (),
// CHECK-NEXT:         56usize as *mut (),
// CHECK-NEXT:         57usize as *mut (),
// CHECK-NEXT:         58usize as *mut (),
// CHECK-NEXT:         59usize as *mut (),
// CHECK-NEXT:         60usize as *mut (),
// CHECK-NEXT:         61usize as *mut (),
// CHECK-NEXT:         62usize as *mut (),
// CHECK-NEXT:         63usize as *mut (),
// CHECK-NEXT:         64usize as *mut (),
// CHECK-NEXT:         65usize as *mut (),
// CHECK-NEXT:         66usize as *mut (),
// CHECK-NEXT:         67usize as *mut (),
// CHECK-NEXT:         68usize as *mut (),
// CHECK-NEXT:         69usize as *mut (),
// CHECK-NEXT:         138usize as *mut (),
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut code: __SlateAlign16<[u8; 512]> = __SlateAlign16([0u8; 512]);
// CHECK-NEXT:     for i in 0i32..511i32 {
// CHECK-NEXT:         code.0[i as usize] = ((i * 37 + 11) % 66) as u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     code.0[511] = 66;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%ld %ld\n".as_ptr(),
// CHECK-NEXT:             run(code.0.as_mut_ptr() as *const u8, 7i64),
// CHECK-NEXT:             run(code.0.as_mut_ptr().add(100) as *const u8, 12345i64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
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
