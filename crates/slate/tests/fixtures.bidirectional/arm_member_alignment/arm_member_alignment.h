#include <stdio.h>

typedef struct __attribute__((aligned(8))) {
    int a;
    int b;
    int c;
} over_aligned;

typedef struct __attribute__((packed)) {
    char a;
    long long b;
} wide_packed;

typedef struct {
    char a;
    long long b __attribute__((packed));
} wide_member_packed;

typedef struct {
    int a __attribute__((aligned(8)));
    int b;
} raised_member;

typedef union __attribute__((aligned(16))) {
    long long a;
    short c;
} wide_union;

typedef struct __attribute__((packed)) {
    struct { long long x; int y; } in;
    char t;
} nested;

typedef struct __attribute__((aligned(32))) {
    float a;
} padded_float;

typedef struct __attribute__((aligned(16), packed)) {
    double a;
} padded_double;

typedef struct __attribute__((packed)) {
    long long a : 20;
    int b;
} packed_bits;

typedef struct __attribute__((aligned(32))) {
    int a : 9;
    long long : 0;
    int b;
} wide_bits;

#define SOFT __attribute__((pcs("aapcs")))

int take_over_aligned(int lead, over_aligned value, int tail);
SOFT int take_over_aligned_soft(int lead, over_aligned value, int tail);
int take_wide_packed(int lead, wide_packed value, int tail);
SOFT int take_wide_packed_soft(int lead, wide_packed value, int tail);
int take_wide_member_packed(int lead, wide_member_packed value, int tail);
SOFT int take_wide_member_packed_soft(int lead, wide_member_packed value, int tail);
int take_raised_member(int lead, raised_member value, int tail);
SOFT int take_raised_member_soft(int lead, raised_member value, int tail);
int take_wide_union(int lead, wide_union value, int tail);
SOFT int take_wide_union_soft(int lead, wide_union value, int tail);
int take_nested(int lead, nested value, int tail);
SOFT int take_nested_soft(int lead, nested value, int tail);
int take_padded_float(double lead, padded_float value, int tail);
SOFT int take_padded_float_soft(double lead, padded_float value, int tail);
int take_padded_double(double lead, padded_double value, int tail);
SOFT int take_padded_double_soft(double lead, padded_double value, int tail);
int take_packed_bits(int lead, packed_bits value, int tail);
SOFT int take_packed_bits_soft(int lead, packed_bits value, int tail);
int take_wide_bits(int lead, wide_bits value, int tail);
SOFT int take_wide_bits_soft(int lead, wide_bits value, int tail);
