struct Node { struct Node *next; int value; };
struct Pair { short x; long long y; };
union Word { unsigned u; unsigned char b[4]; };

int total;
static int helper(void) { return 7; }
int (*fp)(void) = helper;
struct Node node = {&node, 3};
int arr[4] = {1, 2, 3, 4};
int *mid = &arr[1];
int *end = arr + 4;
char buf[] = "abc";
const char *msg = "hi";
static const struct Pair table[3] = {[0 ... 1] = {1, 2}, [2] = {.y = 5}};
union Word word = {.u = 0x01020304u};
double d = 1.5;
float f = -0.25f;
_Bool flag = 1;

static void add(int v) { total += v; }
static void set(int v) { total = v; }

int cross_function_writes(void) {
  set(3);
  add(4);
  add(5);
  return total;
}

static int first(void) { static int n; return ++n; }
static int second(void) { static int n = 10; return ++n; }

int static_locals(void) {
  first();
  first();
  second();
  return first() * 100 + second();
}

int address_constants(void) {
  *mid += 10;
  return node.next->next->value + arr[1] + (int)(end - mid) * 100;
}

int string_data(void) {
  buf[1] = 'X';
  char local[] = "hey";
  return buf[1] + msg[1] + local[2];
}

int const_table(void) {
  return table[0].x + table[1].y * 10 + table[2].x * 100 + (int)table[2].y * 1000;
}

int union_and_floats(void) {
  return word.b[0] + (int)(d * 4) + (int)(f * -8) + flag;
}

int function_pointer(void) {
  return fp == helper;
}

int after_writes(void) {
  return total + arr[1] + buf[1];
}

// CHECK: @helper: return i32 7
// CHECK-NEXT: @cross_function_writes: return i32 12
// CHECK-NEXT: @first: return i32 1
// CHECK-NEXT: @second: return i32 11
// CHECK-NEXT: @static_locals: return i32 312
// CHECK-NEXT: @address_constants: return i32 315
// CHECK-NEXT: @string_data: return i32 314
// CHECK-NEXT: @const_table: return i32 5021
// CHECK-NEXT: @union_and_floats: return i32 13
// CHECK-NEXT: @function_pointer: return i32 1
// CHECK-NEXT: @after_writes: return i32 100
// LIFT: #include <stdint.h>
// LIFT-NEXT: #include <stdio.h>
// LIFT-NEXT: #include <string.h>
// LIFT-NEXT: #pragma STDC FP_CONTRACT OFF
// LIFT-EMPTY:
// LIFT-NEXT: #if !defined(__x86_64__)
// LIFT-NEXT: #error lifted C targets x86_64-unknown-linux-gnu
// LIFT-NEXT: #endif
// LIFT-EMPTY:
// LIFT-NEXT: struct Node_0;
// LIFT-NEXT: struct Pair_1;
// LIFT-NEXT: union Word_2;
// LIFT-EMPTY:
// LIFT-NEXT: struct Node_0 {
// LIFT-NEXT:     struct Node_0 *next;
// LIFT-NEXT:     int32_t value;
// LIFT-NEXT: } __attribute__((aligned(8)));
// LIFT-NEXT: _Static_assert(sizeof(struct Node_0) == 16, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct Node_0) == 8, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Node_0, next) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Node_0, value) == 8, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct Pair_1 {
// LIFT-NEXT:     int16_t x;
// LIFT-NEXT:     int64_t y;
// LIFT-NEXT: } __attribute__((aligned(8)));
// LIFT-NEXT: _Static_assert(sizeof(struct Pair_1) == 16, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct Pair_1) == 8, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Pair_1, x) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Pair_1, y) == 8, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: union Word_2 {
// LIFT-NEXT:     uint32_t u;
// LIFT-NEXT:     uint8_t b[4];
// LIFT-NEXT: } __attribute__((aligned(4)));
// LIFT-NEXT: _Static_assert(sizeof(union Word_2) == 4, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(union Word_2) == 4, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(union Word_2, u) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(union Word_2, b) == 0, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: int32_t helper(void);
// LIFT-NEXT: void add(int32_t v_18);
// LIFT-NEXT: void set(int32_t v_20);
// LIFT-NEXT: int32_t cross_function_writes(void);
// LIFT-NEXT: int32_t first(void);
// LIFT-NEXT: int32_t second(void);
// LIFT-NEXT: int32_t static_locals(void);
// LIFT-NEXT: int32_t address_constants(void);
// LIFT-NEXT: int32_t string_data(void);
// LIFT-NEXT: int32_t const_table(void);
// LIFT-NEXT: int32_t union_and_floats(void);
// LIFT-NEXT: int32_t function_pointer(void);
// LIFT-NEXT: int32_t after_writes(void);
// LIFT-EMPTY:
// LIFT-NEXT: static int32_t total_3;
// LIFT-NEXT: static int32_t (*fp_5)(void);
// LIFT-NEXT: static struct Node_0 node_6;
// LIFT-NEXT: static _Alignas(16) int32_t arr_7[4];
// LIFT-NEXT: static int32_t *mid_8;
// LIFT-NEXT: static int32_t *end_9;
// LIFT-NEXT: static int8_t buf_10[4];
// LIFT-NEXT: static int8_t str34_34[3];
// LIFT-NEXT: static const int8_t *msg_11;
// LIFT-NEXT: static _Alignas(16) const struct Pair_1 table_12[3];
// LIFT-NEXT: static union Word_2 word_13;
// LIFT-NEXT: static double d_14;
// LIFT-NEXT: static float f_15;
// LIFT-NEXT: static _Bool flag_16;
// LIFT-NEXT: static int32_t n_23;
// LIFT-NEXT: static int32_t n_25;
// LIFT-EMPTY:
// LIFT-NEXT: static int32_t total_3;
// LIFT-NEXT: static const int32_t slate_lift_init_3;
// LIFT-NEXT: static int32_t (*fp_5)(void) = helper;
// LIFT-NEXT: static int32_t (*const slate_lift_init_5)(void) = helper;
// LIFT-NEXT: static struct Node_0 node_6 = {.next = (&node_6), .value = ((int32_t)3)};
// LIFT-NEXT: static const struct Node_0 slate_lift_init_6 = {.next = (&node_6), .value = ((int32_t)3)};
// LIFT-NEXT: static _Alignas(16) int32_t arr_7[4] = {[0] = ((int32_t)1), [1] = ((int32_t)2), [2] = ((int32_t)3), [3] = ((int32_t)4)};
// LIFT-NEXT: static const int32_t slate_lift_init_7[4] = {[0] = ((int32_t)1), [1] = ((int32_t)2), [2] = ((int32_t)3), [3] = ((int32_t)4)};
// LIFT-NEXT: static int32_t *mid_8 = (&(*(arr_7 + ((int32_t)1))));
// LIFT-NEXT: static int32_t *const slate_lift_init_8 = (&(*(arr_7 + ((int32_t)1))));
// LIFT-NEXT: static int32_t *end_9 = (arr_7 + ((int32_t)4));
// LIFT-NEXT: static int32_t *const slate_lift_init_9 = (arr_7 + ((int32_t)4));
// LIFT-NEXT: static int8_t buf_10[4] = {97, 98, 99, 0};
// LIFT-NEXT: static const int8_t slate_lift_init_10[4] = {97, 98, 99, 0};
// LIFT-NEXT: static int8_t str34_34[3] = {104, 105, 0};
// LIFT-NEXT: static const int8_t slate_lift_init_34[3] = {104, 105, 0};
// LIFT-NEXT: static const int8_t *msg_11 = ((const int8_t *)(str34_34));
// LIFT-NEXT: static const int8_t *const slate_lift_init_11 = ((const int8_t *)(str34_34));
// LIFT-NEXT: static _Alignas(16) const struct Pair_1 table_12[3] = {[0 ... 1] = {.x = ((int16_t)(((int32_t)1))), .y = ((int64_t)(((int32_t)2)))}, [2] = {.y = ((int64_t)(((int32_t)5)))}};
// LIFT-NEXT: static union Word_2 word_13 = {.u = ((uint32_t)16909060)};
// LIFT-NEXT: static const union Word_2 slate_lift_init_13 = {.u = ((uint32_t)16909060)};
// LIFT-NEXT: static double d_14 = ((double)(0x1.8000000000000p0));
// LIFT-NEXT: static const double slate_lift_init_14 = ((double)(0x1.8000000000000p0));
// LIFT-NEXT: static float f_15 = ((float)(-((float)(0x1.0000000000000p-2))));
// LIFT-NEXT: static const float slate_lift_init_15 = ((float)(-((float)(0x1.0000000000000p-2))));
// LIFT-NEXT: static _Bool flag_16 = ((_Bool)(((int32_t)1) != ((int32_t)0)));
// LIFT-NEXT: static const _Bool slate_lift_init_16 = ((_Bool)(((int32_t)1) != ((int32_t)0)));
// LIFT-NEXT: static int32_t n_23;
// LIFT-NEXT: static const int32_t slate_lift_init_23;
// LIFT-NEXT: static int32_t n_25 = ((int32_t)10);
// LIFT-NEXT: static const int32_t slate_lift_init_25 = ((int32_t)10);
// LIFT-EMPTY:
// LIFT-NEXT: static void slate_lift_reset(void) {
// LIFT-NEXT:     memcpy((void *)&total_3, &slate_lift_init_3, sizeof total_3);
// LIFT-NEXT:     memcpy((void *)&fp_5, &slate_lift_init_5, sizeof fp_5);
// LIFT-NEXT:     memcpy((void *)&node_6, &slate_lift_init_6, sizeof node_6);
// LIFT-NEXT:     memcpy((void *)&arr_7, &slate_lift_init_7, sizeof arr_7);
// LIFT-NEXT:     memcpy((void *)&mid_8, &slate_lift_init_8, sizeof mid_8);
// LIFT-NEXT:     memcpy((void *)&end_9, &slate_lift_init_9, sizeof end_9);
// LIFT-NEXT:     memcpy((void *)&buf_10, &slate_lift_init_10, sizeof buf_10);
// LIFT-NEXT:     memcpy((void *)&str34_34, &slate_lift_init_34, sizeof str34_34);
// LIFT-NEXT:     memcpy((void *)&msg_11, &slate_lift_init_11, sizeof msg_11);
// LIFT-NEXT:     memcpy((void *)&word_13, &slate_lift_init_13, sizeof word_13);
// LIFT-NEXT:     memcpy((void *)&d_14, &slate_lift_init_14, sizeof d_14);
// LIFT-NEXT:     memcpy((void *)&f_15, &slate_lift_init_15, sizeof f_15);
// LIFT-NEXT:     memcpy((void *)&flag_16, &slate_lift_init_16, sizeof flag_16);
// LIFT-NEXT:     memcpy((void *)&n_23, &slate_lift_init_23, sizeof n_23);
// LIFT-NEXT:     memcpy((void *)&n_25, &slate_lift_init_25, sizeof n_25);
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t helper(void) {
// LIFT-NEXT:     return ((int32_t)7);
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: void add(int32_t v_18) {
// LIFT-NEXT:     int32_t t1 = total_3;
// LIFT-NEXT:     int32_t t2 = v_18;
// LIFT-NEXT:     int32_t t3 = (int32_t)(t1 + t2);
// LIFT-NEXT:     total_3 = t3;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: void set(int32_t v_20) {
// LIFT-NEXT:     int32_t t1 = v_20;
// LIFT-NEXT:     total_3 = t1;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t cross_function_writes(void) {
// LIFT-NEXT:     set(((int32_t)3));
// LIFT-NEXT:     add(((int32_t)4));
// LIFT-NEXT:     add(((int32_t)5));
// LIFT-NEXT:     int32_t t1 = total_3;
// LIFT-NEXT:     return t1;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t first(void) {
// LIFT-NEXT:     int32_t t1 = n_23;
// LIFT-NEXT:     int32_t v_35 = t1;
// LIFT-NEXT:     int32_t t2 = v_35;
// LIFT-NEXT:     int32_t t3 = (int32_t)(t2 + ((int32_t)1));
// LIFT-NEXT:     int32_t v_36 = t3;
// LIFT-NEXT:     int32_t t4 = v_36;
// LIFT-NEXT:     n_23 = t4;
// LIFT-NEXT:     int32_t t5 = v_36;
// LIFT-NEXT:     return t5;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t second(void) {
// LIFT-NEXT:     int32_t t1 = n_25;
// LIFT-NEXT:     int32_t v_37 = t1;
// LIFT-NEXT:     int32_t t2 = v_37;
// LIFT-NEXT:     int32_t t3 = (int32_t)(t2 + ((int32_t)1));
// LIFT-NEXT:     int32_t v_38 = t3;
// LIFT-NEXT:     int32_t t4 = v_38;
// LIFT-NEXT:     n_25 = t4;
// LIFT-NEXT:     int32_t t5 = v_38;
// LIFT-NEXT:     return t5;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t static_locals(void) {
// LIFT-NEXT:     first();
// LIFT-NEXT:     first();
// LIFT-NEXT:     second();
// LIFT-NEXT:     int32_t t1 = first();
// LIFT-NEXT:     int32_t t2 = (int32_t)(t1 * ((int32_t)100));
// LIFT-NEXT:     int32_t t3 = second();
// LIFT-NEXT:     int32_t t4 = (int32_t)(t2 + t3);
// LIFT-NEXT:     return t4;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t address_constants(void) {
// LIFT-NEXT:     int32_t *t1 = mid_8;
// LIFT-NEXT:     int32_t t2 = (*t1);
// LIFT-NEXT:     int32_t t3 = (int32_t)(t2 + ((int32_t)10));
// LIFT-NEXT:     (*t1) = t3;
// LIFT-NEXT:     struct Node_0 *t4 = node_6.next;
// LIFT-NEXT:     struct Node_0 *t5 = (*t4).next;
// LIFT-NEXT:     int32_t t6 = (*t5).value;
// LIFT-NEXT:     int32_t *t7 = arr_7;
// LIFT-NEXT:     int32_t *t8 = t7 + ((int32_t)1);
// LIFT-NEXT:     int32_t t9 = (*t8);
// LIFT-NEXT:     int32_t t10 = (int32_t)(t6 + t9);
// LIFT-NEXT:     int32_t *t11 = end_9;
// LIFT-NEXT:     int32_t *t12 = mid_8;
// LIFT-NEXT:     int64_t t13 = (int64_t)(t11 - t12);
// LIFT-NEXT:     int32_t t14 = (int32_t)t13;
// LIFT-NEXT:     int32_t t15 = (int32_t)(t14 * ((int32_t)100));
// LIFT-NEXT:     int32_t t16 = (int32_t)(t10 + t15);
// LIFT-NEXT:     return t16;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t string_data(void) {
// LIFT-NEXT:     int8_t t1 = (int8_t)((int32_t)88);
// LIFT-NEXT:     int8_t *t2 = buf_10;
// LIFT-NEXT:     int8_t *t3 = t2 + ((int32_t)1);
// LIFT-NEXT:     (*t3) = t1;
// LIFT-NEXT:     int8_t local_29[4];
// LIFT-NEXT:     local_29[0] = 104;
// LIFT-NEXT:     local_29[1] = 101;
// LIFT-NEXT:     local_29[2] = 121;
// LIFT-NEXT:     local_29[3] = 0;
// LIFT-NEXT:     int8_t *t4 = buf_10;
// LIFT-NEXT:     int8_t *t5 = t4 + ((int32_t)1);
// LIFT-NEXT:     int8_t t6 = (*t5);
// LIFT-NEXT:     int32_t t7 = (int32_t)t6;
// LIFT-NEXT:     const int8_t *t8 = msg_11;
// LIFT-NEXT:     const int8_t *t9 = t8 + ((int32_t)1);
// LIFT-NEXT:     int8_t t10 = (*t9);
// LIFT-NEXT:     int32_t t11 = (int32_t)t10;
// LIFT-NEXT:     int32_t t12 = (int32_t)(t7 + t11);
// LIFT-NEXT:     int8_t *t13 = local_29;
// LIFT-NEXT:     int8_t *t14 = t13 + ((int32_t)2);
// LIFT-NEXT:     int8_t t15 = (*t14);
// LIFT-NEXT:     int32_t t16 = (int32_t)t15;
// LIFT-NEXT:     int32_t t17 = (int32_t)(t12 + t16);
// LIFT-NEXT:     return t17;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t const_table(void) {
// LIFT-NEXT:     const struct Pair_1 *t1 = table_12;
// LIFT-NEXT:     const struct Pair_1 *t2 = t1 + ((int32_t)0);
// LIFT-NEXT:     int16_t t3 = (*t2).x;
// LIFT-NEXT:     int32_t t4 = (int32_t)t3;
// LIFT-NEXT:     int64_t t5 = (int64_t)t4;
// LIFT-NEXT:     const struct Pair_1 *t6 = table_12;
// LIFT-NEXT:     const struct Pair_1 *t7 = t6 + ((int32_t)1);
// LIFT-NEXT:     int64_t t8 = (*t7).y;
// LIFT-NEXT:     int64_t t9 = (int64_t)((int32_t)10);
// LIFT-NEXT:     int64_t t10 = (int64_t)(t8 * t9);
// LIFT-NEXT:     int64_t t11 = (int64_t)(t5 + t10);
// LIFT-NEXT:     const struct Pair_1 *t12 = table_12;
// LIFT-NEXT:     const struct Pair_1 *t13 = t12 + ((int32_t)2);
// LIFT-NEXT:     int16_t t14 = (*t13).x;
// LIFT-NEXT:     int32_t t15 = (int32_t)t14;
// LIFT-NEXT:     int32_t t16 = (int32_t)(t15 * ((int32_t)100));
// LIFT-NEXT:     int64_t t17 = (int64_t)t16;
// LIFT-NEXT:     int64_t t18 = (int64_t)(t11 + t17);
// LIFT-NEXT:     const struct Pair_1 *t19 = table_12;
// LIFT-NEXT:     const struct Pair_1 *t20 = t19 + ((int32_t)2);
// LIFT-NEXT:     int64_t t21 = (*t20).y;
// LIFT-NEXT:     int32_t t22 = (int32_t)t21;
// LIFT-NEXT:     int32_t t23 = (int32_t)(t22 * ((int32_t)1000));
// LIFT-NEXT:     int64_t t24 = (int64_t)t23;
// LIFT-NEXT:     int64_t t25 = (int64_t)(t18 + t24);
// LIFT-NEXT:     int32_t t26 = (int32_t)t25;
// LIFT-NEXT:     return t26;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t union_and_floats(void) {
// LIFT-NEXT:     uint8_t *t1 = word_13.b;
// LIFT-NEXT:     uint8_t *t2 = t1 + ((int32_t)0);
// LIFT-NEXT:     uint8_t t3 = (*t2);
// LIFT-NEXT:     uint32_t t4 = (uint32_t)t3;
// LIFT-NEXT:     int32_t t5 = (int32_t)t4;
// LIFT-NEXT:     double t6 = d_14;
// LIFT-NEXT:     double t7 = (double)((int32_t)4);
// LIFT-NEXT:     double t8 = (double)(t6 * t7);
// LIFT-NEXT:     int32_t t9 = (int32_t)t8;
// LIFT-NEXT:     int32_t t10 = (int32_t)(t5 + t9);
// LIFT-NEXT:     float t11 = f_15;
// LIFT-NEXT:     int32_t t12 = (int32_t)(-((int32_t)8));
// LIFT-NEXT:     float t13 = (float)t12;
// LIFT-NEXT:     float t14 = (float)(t11 * t13);
// LIFT-NEXT:     int32_t t15 = (int32_t)t14;
// LIFT-NEXT:     int32_t t16 = (int32_t)(t10 + t15);
// LIFT-NEXT:     _Bool t17 = flag_16;
// LIFT-NEXT:     int32_t t18 = (int32_t)t17;
// LIFT-NEXT:     int32_t t19 = (int32_t)(t16 + t18);
// LIFT-NEXT:     return t19;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t function_pointer(void) {
// LIFT-NEXT:     int32_t (*t1)(void) = fp_5;
// LIFT-NEXT:     int32_t (*t2)(void) = helper;
// LIFT-NEXT:     _Bool t3 = (_Bool)(t1 == t2);
// LIFT-NEXT:     int32_t t4 = (int32_t)t3;
// LIFT-NEXT:     return t4;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t after_writes(void) {
// LIFT-NEXT:     int32_t t1 = total_3;
// LIFT-NEXT:     int32_t *t2 = arr_7;
// LIFT-NEXT:     int32_t *t3 = t2 + ((int32_t)1);
// LIFT-NEXT:     int32_t t4 = (*t3);
// LIFT-NEXT:     int32_t t5 = (int32_t)(t1 + t4);
// LIFT-NEXT:     int8_t *t6 = buf_10;
// LIFT-NEXT:     int8_t *t7 = t6 + ((int32_t)1);
// LIFT-NEXT:     int8_t t8 = (*t7);
// LIFT-NEXT:     int32_t t9 = (int32_t)t8;
// LIFT-NEXT:     int32_t t10 = (int32_t)(t5 + t9);
// LIFT-NEXT:     return t10;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int main(int argc, char **argv) {
// LIFT-NEXT:     const char *only = argc > 1 ? argv[1] : 0;
// LIFT-NEXT:     (void)only;
// LIFT-NEXT:     if (!only || !strcmp(only, "helper")) {
// LIFT-NEXT:         slate_lift_reset();
// LIFT-NEXT:         printf("@helper: return i32 %lld\n", (long long)helper());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "cross_function_writes")) {
// LIFT-NEXT:         slate_lift_reset();
// LIFT-NEXT:         printf("@cross_function_writes: return i32 %lld\n", (long long)cross_function_writes());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "first")) {
// LIFT-NEXT:         slate_lift_reset();
// LIFT-NEXT:         printf("@first: return i32 %lld\n", (long long)first());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "second")) {
// LIFT-NEXT:         slate_lift_reset();
// LIFT-NEXT:         printf("@second: return i32 %lld\n", (long long)second());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "static_locals")) {
// LIFT-NEXT:         slate_lift_reset();
// LIFT-NEXT:         printf("@static_locals: return i32 %lld\n", (long long)static_locals());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "address_constants")) {
// LIFT-NEXT:         slate_lift_reset();
// LIFT-NEXT:         printf("@address_constants: return i32 %lld\n", (long long)address_constants());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "string_data")) {
// LIFT-NEXT:         slate_lift_reset();
// LIFT-NEXT:         printf("@string_data: return i32 %lld\n", (long long)string_data());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "const_table")) {
// LIFT-NEXT:         slate_lift_reset();
// LIFT-NEXT:         printf("@const_table: return i32 %lld\n", (long long)const_table());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "union_and_floats")) {
// LIFT-NEXT:         slate_lift_reset();
// LIFT-NEXT:         printf("@union_and_floats: return i32 %lld\n", (long long)union_and_floats());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "function_pointer")) {
// LIFT-NEXT:         slate_lift_reset();
// LIFT-NEXT:         printf("@function_pointer: return i32 %lld\n", (long long)function_pointer());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "after_writes")) {
// LIFT-NEXT:         slate_lift_reset();
// LIFT-NEXT:         printf("@after_writes: return i32 %lld\n", (long long)after_writes());
// LIFT-NEXT:     }
// LIFT-NEXT:     return 0;
// LIFT-NEXT: }
