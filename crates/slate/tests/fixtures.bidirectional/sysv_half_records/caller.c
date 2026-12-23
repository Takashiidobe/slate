#include <stdio.h>

#include "sysv_half_records.h"

int caller_main(void) {
    {
        half1 v;
        v.a = 11;
        printf("half1 %d", read_half1(1, v, 2));
        printf(" %d", spill_half1(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_half1(v), 9));
        v = next_half1(v);
        printf(" %d\n", (int)v.a * 1);
    }
    {
        half3 v;
        v.a[0] = 11;
        v.a[1] = 12;
        v.a[2] = 13;
        printf("half3 %d", read_half3(1, v, 2));
        printf(" %d", spill_half3(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_half3(v), 9));
        v = next_half3(v);
        printf(" %d\n", (int)v.a[0] * 1
           + (int)v.a[1] * 2
           + (int)v.a[2] * 3);
    }
    {
        half4 v;
        v.a[0] = 11;
        v.a[1] = 12;
        v.a[2] = 13;
        v.a[3] = 14;
        printf("half4 %d", read_half4(1, v, 2));
        printf(" %d", spill_half4(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_half4(v), 9));
        v = next_half4(v);
        printf(" %d\n", (int)v.a[0] * 1
           + (int)v.a[1] * 2
           + (int)v.a[2] * 3
           + (int)v.a[3] * 4);
    }
    {
        half5 v;
        v.a[0] = 11;
        v.a[1] = 12;
        v.a[2] = 13;
        v.a[3] = 14;
        v.a[4] = 15;
        printf("half5 %d", read_half5(1, v, 2));
        printf(" %d", spill_half5(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_half5(v), 9));
        v = next_half5(v);
        printf(" %d\n", (int)v.a[0] * 1
           + (int)v.a[1] * 2
           + (int)v.a[2] * 3
           + (int)v.a[3] * 4
           + (int)v.a[4] * 5);
    }
    {
        half8 v;
        v.a[0] = 11;
        v.a[1] = 12;
        v.a[2] = 13;
        v.a[3] = 14;
        v.a[4] = 15;
        v.a[5] = 16;
        v.a[6] = 17;
        v.a[7] = 18;
        printf("half8 %d", read_half8(1, v, 2));
        printf(" %d", spill_half8(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_half8(v), 9));
        v = next_half8(v);
        printf(" %d\n", (int)v.a[0] * 1
           + (int)v.a[1] * 2
           + (int)v.a[2] * 3
           + (int)v.a[3] * 4
           + (int)v.a[4] * 5
           + (int)v.a[5] * 6
           + (int)v.a[6] * 7
           + (int)v.a[7] * 8);
    }
    {
        half_float v;
        v.a = 11;
        v.b = 12;
        printf("half_float %d", read_half_float(1, v, 2));
        printf(" %d", spill_half_float(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_half_float(v), 9));
        v = next_half_float(v);
        printf(" %d\n", (int)v.a * 1
           + (int)v.b * 2);
    }
    {
        long_half v;
        v.a = 11;
        v.b = 12;
        printf("long_half %d", read_long_half(1, v, 2));
        printf(" %d", spill_long_half(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_long_half(v), 9));
        v = next_long_half(v);
        printf(" %d\n", (int)v.a * 1
           + (int)v.b * 2);
    }
    {
        half_long v;
        v.a = 11;
        v.b = 12;
        printf("half_long %d", read_half_long(1, v, 2));
        printf(" %d", spill_half_long(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_half_long(v), 9));
        v = next_half_long(v);
        printf(" %d\n", (int)v.a * 1
           + (int)v.b * 2);
    }
    {
        half_short v;
        v.a = 11;
        v.b = 12;
        printf("half_short %d", read_half_short(1, v, 2));
        printf(" %d", spill_half_short(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_half_short(v), 9));
        v = next_half_short(v);
        printf(" %d\n", (int)v.a * 1
           + (int)v.b * 2);
    }
    {
        quad v;
        v.a = 11;
        printf("quad %d", read_quad(1, v, 2));
        printf(" %d", spill_quad(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_quad(v), 9));
        v = next_quad(v);
        printf(" %d\n", (int)v.a * 1);
    }
    {
        brain1 v;
        set_brain(&v.a, 11);
        printf("brain1 %d", read_brain1(1, v, 2));
        printf(" %d", spill_brain1(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_brain1(v), 9));
        v = next_brain1(v);
        printf(" %d\n", brain(&v.a) * 1);
    }
    {
        brain3 v;
        set_brain(&v.a[0], 11);
        set_brain(&v.a[1], 12);
        set_brain(&v.a[2], 13);
        printf("brain3 %d", read_brain3(1, v, 2));
        printf(" %d", spill_brain3(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_brain3(v), 9));
        v = next_brain3(v);
        printf(" %d\n", brain(&v.a[0]) * 1
           + brain(&v.a[1]) * 2
           + brain(&v.a[2]) * 3);
    }
    {
        brain_long v;
        set_brain(&v.a, 11);
        v.b = 12;
        printf("brain_long %d", read_brain_long(1, v, 2));
        printf(" %d", spill_brain_long(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_brain_long(v), 9));
        v = next_brain_long(v);
        printf(" %d\n", brain(&v.a) * 1
           + (int)v.b * 2);
    }
    {
        long_brain v;
        v.a = 11;
        set_brain(&v.b[0], 12);
        set_brain(&v.b[1], 13);
        printf("long_brain %d", read_long_brain(1, v, 2));
        printf(" %d", spill_long_brain(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_long_brain(v), 9));
        v = next_long_brain(v);
        printf(" %d\n", (int)v.a * 1
           + brain(&v.b[0]) * 2
           + brain(&v.b[1]) * 3);
    }
    {
        brain_double v;
        set_brain(&v.a[0], 11);
        set_brain(&v.a[1], 12);
        v.b = 13;
        printf("brain_double %d", read_brain_double(1, v, 2));
        printf(" %d", spill_brain_double(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_brain_double(v), 9));
        v = next_brain_double(v);
        printf(" %d\n", brain(&v.a[0]) * 1
           + brain(&v.a[1]) * 2
           + (int)v.b * 3);
    }
    {
        brain7 v;
        set_brain(&v.a[0], 11);
        set_brain(&v.a[1], 12);
        set_brain(&v.a[2], 13);
        set_brain(&v.a[3], 14);
        set_brain(&v.a[4], 15);
        set_brain(&v.a[5], 16);
        set_brain(&v.a[6], 17);
        printf("brain7 %d", read_brain7(1, v, 2));
        printf(" %d", spill_brain7(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, v, next_brain7(v), 9));
        v = next_brain7(v);
        printf(" %d\n", brain(&v.a[0]) * 1
           + brain(&v.a[1]) * 2
           + brain(&v.a[2]) * 3
           + brain(&v.a[3]) * 4
           + brain(&v.a[4]) * 5
           + brain(&v.a[5]) * 6
           + brain(&v.a[6]) * 7);
    }
    return 0;
}
