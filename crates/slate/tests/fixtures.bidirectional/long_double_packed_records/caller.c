#include <stdio.h>

#include "long_double_packed_records.h"

int caller_main(void) {
    struct one_double one_double = {1.5};
    printf("take_one_double %.2Lf\n", take_one_double(1.25L, one_double, 3));
    one_double = give_one_double(2.0L, one_double);
    printf("give_one_double %.2f\n", (double)(one_double.a));
    printf("spill_one_double %.2Lf\n", spill_one_double(1.0L, 2, 3, 4, 5, 6, 7, 8, one_double, one_double, 9));
    struct aligned_double aligned_double = {2.5};
    printf("take_aligned_double %.2Lf\n", take_aligned_double(1.25L, aligned_double, 3));
    aligned_double = give_aligned_double(2.0L, aligned_double);
    printf("give_aligned_double %.2f\n", (double)(aligned_double.a));
    printf("spill_aligned_double %.2Lf\n", spill_aligned_double(1.0L, 2, 3, 4, 5, 6, 7, 8, aligned_double, aligned_double, 9));
    struct one_float one_float = {3.5f};
    printf("take_one_float %.2Lf\n", take_one_float(1.25L, one_float, 3));
    one_float = give_one_float(2.0L, one_float);
    printf("give_one_float %.2f\n", (double)(one_float.a));
    printf("spill_one_float %.2Lf\n", spill_one_float(1.0L, 2, 3, 4, 5, 6, 7, 8, one_float, one_float, 9));
    struct double_char double_char = {4.5, 5};
    printf("take_double_char %.2Lf\n", take_double_char(1.25L, double_char, 3));
    double_char = give_double_char(2.0L, double_char);
    printf("give_double_char %.2f\n", (double)(double_char.a + double_char.b));
    printf("spill_double_char %.2Lf\n", spill_double_char(1.0L, 2, 3, 4, 5, 6, 7, 8, double_char, double_char, 9));
    struct double_float double_float = {4.5, 5.5f};
    printf("take_double_float %.2Lf\n", take_double_float(1.25L, double_float, 3));
    double_float = give_double_float(2.0L, double_float);
    printf("give_double_float %.2f\n", (double)(double_float.a + double_float.b));
    printf("spill_double_float %.2Lf\n", spill_double_float(1.0L, 2, 3, 4, 5, 6, 7, 8, double_float, double_float, 9));
    struct ints_double ints_double = {6, 7, 8.5};
    printf("take_ints_double %.2Lf\n", take_ints_double(1.25L, ints_double, 3));
    ints_double = give_ints_double(2.0L, ints_double);
    printf("give_ints_double %.2f\n", (double)(ints_double.a + ints_double.b + ints_double.c));
    printf("spill_ints_double %.2Lf\n", spill_ints_double(1.0L, 2, 3, 4, 5, 6, 7, 8, ints_double, ints_double, 9));
    struct aligned_ints_double aligned_ints_double = {6, 7, 8.5};
    printf("take_aligned_ints_double %.2Lf\n", take_aligned_ints_double(1.25L, aligned_ints_double, 3));
    aligned_ints_double = give_aligned_ints_double(2.0L, aligned_ints_double);
    printf("give_aligned_ints_double %.2f\n", (double)(aligned_ints_double.a + aligned_ints_double.b + aligned_ints_double.c));
    printf("spill_aligned_ints_double %.2Lf\n", spill_aligned_ints_double(1.0L, 2, 3, 4, 5, 6, 7, 8, aligned_ints_double, aligned_ints_double, 9));
    struct three_floats three_floats = {1.5f, 2.5f, 3.5f};
    printf("take_three_floats %.2Lf\n", take_three_floats(1.25L, three_floats, 3));
    three_floats = give_three_floats(2.0L, three_floats);
    printf("give_three_floats %.2f\n", (double)(three_floats.a + three_floats.b + three_floats.c));
    printf("spill_three_floats %.2Lf\n", spill_three_floats(1.0L, 2, 3, 4, 5, 6, 7, 8, three_floats, three_floats, 9));
    struct two_doubles two_doubles = {1.5, 2.5};
    printf("take_two_doubles %.2Lf\n", take_two_doubles(1.25L, two_doubles, 3));
    two_doubles = give_two_doubles(2.0L, two_doubles);
    printf("give_two_doubles %.2f\n", (double)(two_doubles.a + two_doubles.b));
    printf("spill_two_doubles %.2Lf\n", spill_two_doubles(1.0L, 2, 3, 4, 5, 6, 7, 8, two_doubles, two_doubles, 9));
    union complex_or_double complex_or_double = {.b = 9.5};
    printf("take_complex_or_double %.2Lf\n", take_complex_or_double(1.25L, complex_or_double, 3));
    complex_or_double = give_complex_or_double(2.0L, complex_or_double);
    printf("give_complex_or_double %.2f\n", (double)(complex_or_double.b));
    printf("spill_complex_or_double %.2Lf\n", spill_complex_or_double(1.0L, 2, 3, 4, 5, 6, 7, 8, complex_or_double, complex_or_double, 9));
    return 0;
}
