#include "arm_member_alignment.h"

int caller_main(void) {
    over_aligned over_aligned_value = {11, 12, 13};
    printf("over_aligned %d\n", take_over_aligned(1, over_aligned_value, 7));
    printf("over_aligned_soft %d\n", take_over_aligned_soft(1, over_aligned_value, 7));
    wide_packed wide_packed_value = {11, 12};
    printf("wide_packed %d\n", take_wide_packed(1, wide_packed_value, 7));
    printf("wide_packed_soft %d\n", take_wide_packed_soft(1, wide_packed_value, 7));
    wide_member_packed wide_member_packed_value = {11, 12};
    printf("wide_member_packed %d\n", take_wide_member_packed(1, wide_member_packed_value, 7));
    printf("wide_member_packed_soft %d\n", take_wide_member_packed_soft(1, wide_member_packed_value, 7));
    raised_member raised_member_value = {11, 12};
    printf("raised_member %d\n", take_raised_member(1, raised_member_value, 7));
    printf("raised_member_soft %d\n", take_raised_member_soft(1, raised_member_value, 7));
    wide_union wide_union_value = {11};
    printf("wide_union %d\n", take_wide_union(1, wide_union_value, 7));
    printf("wide_union_soft %d\n", take_wide_union_soft(1, wide_union_value, 7));
    nested nested_value = {{11, 12}, 13};
    printf("nested %d\n", take_nested(1, nested_value, 7));
    printf("nested_soft %d\n", take_nested_soft(1, nested_value, 7));
    padded_float padded_float_value = {11};
    printf("padded_float %d\n", take_padded_float(1, padded_float_value, 7));
    printf("padded_float_soft %d\n", take_padded_float_soft(1, padded_float_value, 7));
    padded_double padded_double_value = {11};
    printf("padded_double %d\n", take_padded_double(1, padded_double_value, 7));
    printf("padded_double_soft %d\n", take_padded_double_soft(1, padded_double_value, 7));
    packed_bits packed_bits_value = {11, 12};
    printf("packed_bits %d\n", take_packed_bits(1, packed_bits_value, 7));
    printf("packed_bits_soft %d\n", take_packed_bits_soft(1, packed_bits_value, 7));
    wide_bits wide_bits_value = {.a = 11, .b = 12};
    printf("wide_bits %d\n", take_wide_bits(1, wide_bits_value, 7));
    printf("wide_bits_soft %d\n", take_wide_bits_soft(1, wide_bits_value, 7));
    return 0;
}
