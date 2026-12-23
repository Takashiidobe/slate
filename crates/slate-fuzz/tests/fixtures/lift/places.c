// INTERP-ARGS: -target x86_64-unknown-linux-gnu

struct Bits { unsigned a : 3; int b : 5; unsigned c : 9; long long d : 20; };
union BitsBytes { struct Bits bits; unsigned char bytes[8]; };
struct __attribute__((packed)) Packed { char tag; unsigned x : 7; unsigned y : 11; };
union PackedBytes { struct Packed packed; unsigned char bytes[4]; };
struct Point { int x; int y; };
struct Shape { struct Point corners[2]; int sides; };

int bitfield_layout(void) {
  union BitsBytes u = {0};
  u.bits.a = 5;
  u.bits.b = -3;
  u.bits.c = 300;
  u.bits.d = -2;
  int sum = 0;
  for (int i = 0; i < 8; i++)
    sum = sum * 3 + u.bytes[i];
  return sum + u.bits.b + (int)u.bits.d;
}

int packed_bitfield_layout(void) {
  union PackedBytes u = {0};
  u.packed.tag = 1;
  u.packed.x = 100;
  u.packed.y = 2000;
  return u.bytes[0] + u.bytes[1] * 7 + u.bytes[2] * 31 + u.bytes[3] * 101;
}

int alias_writes(void) {
  int x = 1;
  int *p = &x;
  int *q = p;
  *p += 10;
  *q *= 3;
  return x;
}

int copy_then_mutate(void) {
  struct Shape a = {{{1, 2}, {3, 4}}, 4};
  struct Shape b = a;
  a.corners[1].y = 40;
  struct Point *corner = &b.corners[0];
  corner->x = 100;
  return a.corners[1].y + b.corners[1].y + b.corners[0].x + a.corners[0].x;
}

int array_of_structs(void) {
  struct Point points[3] = {[1] = {5, 6}};
  struct Point *end = points + 3;
  int total = 0;
  for (struct Point *p = points; p < end; p++)
    total += p->x * 10 + p->y;
  return total + (int)(end - points);
}

int range_designator(void) {
  int values[6] = {[1 ... 4] = 7, [2] = 1};
  return values[0] + values[1] + values[2] + values[3] + values[4] + values[5];
}

int nested_zero_fill(void) {
  struct Shape shape = {{[1] = {.y = 9}}};
  return shape.corners[0].x + shape.corners[1].x + shape.corners[1].y + shape.sides;
}

int pointer_to_array(void) {
  int grid[2][3] = {{1, 2, 3}, {4, 5, 6}};
  int (*row)[3] = &grid[1];
  (*row)[2] = 60;
  return grid[1][2] + (*row)[0];
}

int compound_literal_copy(void) {
  struct Point p = (struct Point){.y = 8};
  return p.x + p.y;
}

// CHECK: @bitfield_layout: return i32 633361
// CHECK-NEXT: @packed_bitfield_layout: return i32 8196
// CHECK-NEXT: @alias_writes: return i32 33
// CHECK-NEXT: @copy_then_mutate: return i32 145
// CHECK-NEXT: @array_of_structs: return i32 59
// CHECK-NEXT: @range_designator: return i32 22
// CHECK-NEXT: @nested_zero_fill: return i32 9
// CHECK-NEXT: @pointer_to_array: return i32 64
// CHECK-NEXT: @compound_literal_copy: return i32 8
// LIFT: #include <stdint.h>
// LIFT-NEXT: #include <stdio.h>
// LIFT-NEXT: #include <string.h>
// LIFT-NEXT: #pragma STDC FP_CONTRACT OFF
// LIFT-EMPTY:
// LIFT-NEXT: #if !defined(__x86_64__)
// LIFT-NEXT: #error lifted C targets x86_64-unknown-linux-gnu
// LIFT-NEXT: #endif
// LIFT-EMPTY:
// LIFT-NEXT: struct Bits_0;
// LIFT-NEXT: union BitsBytes_1;
// LIFT-NEXT: struct Packed_2;
// LIFT-NEXT: union PackedBytes_3;
// LIFT-NEXT: struct Point_4;
// LIFT-NEXT: struct Shape_5;
// LIFT-EMPTY:
// LIFT-NEXT: struct Bits_0 {
// LIFT-NEXT:     uint32_t a : 3;
// LIFT-NEXT:     int32_t b : 5;
// LIFT-NEXT:     uint32_t c : 9;
// LIFT-NEXT:     int64_t d : 20;
// LIFT-NEXT: } __attribute__((aligned(8)));
// LIFT-NEXT: _Static_assert(sizeof(struct Bits_0) == 8, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct Bits_0) == 8, "IR alignment");
// LIFT-EMPTY:
// LIFT-NEXT: union BitsBytes_1 {
// LIFT-NEXT:     struct Bits_0 bits;
// LIFT-NEXT:     uint8_t bytes[8];
// LIFT-NEXT: } __attribute__((aligned(8)));
// LIFT-NEXT: _Static_assert(sizeof(union BitsBytes_1) == 8, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(union BitsBytes_1) == 8, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(union BitsBytes_1, bits) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(union BitsBytes_1, bytes) == 0, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct Packed_2 {
// LIFT-NEXT:     int8_t tag;
// LIFT-NEXT:     uint32_t x : 7 __attribute__((packed));
// LIFT-NEXT:     uint32_t y : 11 __attribute__((packed));
// LIFT-NEXT: } __attribute__((aligned(1)));
// LIFT-NEXT: _Static_assert(sizeof(struct Packed_2) == 4, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct Packed_2) == 1, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Packed_2, tag) == 0, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: union PackedBytes_3 {
// LIFT-NEXT:     struct Packed_2 packed;
// LIFT-NEXT:     uint8_t bytes[4];
// LIFT-NEXT: } __attribute__((aligned(1)));
// LIFT-NEXT: _Static_assert(sizeof(union PackedBytes_3) == 4, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(union PackedBytes_3) == 1, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(union PackedBytes_3, packed) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(union PackedBytes_3, bytes) == 0, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct Point_4 {
// LIFT-NEXT:     int32_t x;
// LIFT-NEXT:     int32_t y;
// LIFT-NEXT: } __attribute__((aligned(4)));
// LIFT-NEXT: _Static_assert(sizeof(struct Point_4) == 8, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct Point_4) == 4, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Point_4, x) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Point_4, y) == 4, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct Shape_5 {
// LIFT-NEXT:     struct Point_4 corners[2];
// LIFT-NEXT:     int32_t sides;
// LIFT-NEXT: } __attribute__((aligned(4)));
// LIFT-NEXT: _Static_assert(sizeof(struct Shape_5) == 20, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct Shape_5) == 4, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Shape_5, corners) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Shape_5, sides) == 16, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: int32_t bitfield_layout(void);
// LIFT-NEXT: int32_t packed_bitfield_layout(void);
// LIFT-NEXT: int32_t alias_writes(void);
// LIFT-NEXT: int32_t copy_then_mutate(void);
// LIFT-NEXT: int32_t array_of_structs(void);
// LIFT-NEXT: int32_t range_designator(void);
// LIFT-NEXT: int32_t nested_zero_fill(void);
// LIFT-NEXT: int32_t pointer_to_array(void);
// LIFT-NEXT: int32_t compound_literal_copy(void);
// LIFT-EMPTY:
// LIFT-NEXT: int32_t bitfield_layout(void) {
// LIFT-NEXT:     union BitsBytes_1 u_7;
// LIFT-NEXT:     struct Bits_0 t1 = {};
// LIFT-NEXT:     u_7.bits = t1;
// LIFT-NEXT:     uint32_t t2 = (uint32_t)((int32_t)0);
// LIFT-NEXT:     u_7.bits.a = t2;
// LIFT-NEXT:     uint32_t t3 = (uint32_t)((int32_t)5);
// LIFT-NEXT:     u_7.bits.a = t3;
// LIFT-NEXT:     int32_t t4 = (int32_t)(-((int32_t)3));
// LIFT-NEXT:     u_7.bits.b = t4;
// LIFT-NEXT:     uint32_t t5 = (uint32_t)((int32_t)300);
// LIFT-NEXT:     u_7.bits.c = t5;
// LIFT-NEXT:     int32_t t6 = (int32_t)(-((int32_t)2));
// LIFT-NEXT:     int64_t t7 = (int64_t)t6;
// LIFT-NEXT:     u_7.bits.d = t7;
// LIFT-NEXT:     int32_t sum_8 = ((int32_t)0);
// LIFT-NEXT:     {
// LIFT-NEXT:         int32_t i_9 = ((int32_t)0);
// LIFT-NEXT:         for (; ({
// LIFT-NEXT:             int32_t t8 = i_9;
// LIFT-NEXT:             _Bool t9 = (_Bool)(t8 < ((int32_t)8));
// LIFT-NEXT:             t9;
// LIFT-NEXT:         });
// LIFT-NEXT:         ({
// LIFT-NEXT:             int32_t t10 = i_9;
// LIFT-NEXT:             int32_t t11 = (int32_t)(t10 + ((int32_t)1));
// LIFT-NEXT:             i_9 = t11;
// LIFT-NEXT:             (void)0;
// LIFT-NEXT:         })) {
// LIFT-NEXT:             int32_t t12 = sum_8;
// LIFT-NEXT:             int32_t t13 = (int32_t)(t12 * ((int32_t)3));
// LIFT-NEXT:             uint8_t *t14 = u_7.bytes;
// LIFT-NEXT:             int32_t t15 = i_9;
// LIFT-NEXT:             uint8_t *t16 = t14 + t15;
// LIFT-NEXT:             uint8_t t17 = (*t16);
// LIFT-NEXT:             uint32_t t18 = (uint32_t)t17;
// LIFT-NEXT:             int32_t t19 = (int32_t)t18;
// LIFT-NEXT:             int32_t t20 = (int32_t)(t13 + t19);
// LIFT-NEXT:             sum_8 = t20;
// LIFT-NEXT:             slate_lift_continue_34: ;
// LIFT-NEXT:         }
// LIFT-NEXT:         slate_lift_break_34: ;
// LIFT-NEXT:     }
// LIFT-NEXT:     int32_t t21 = sum_8;
// LIFT-NEXT:     int32_t t22 = u_7.bits.b;
// LIFT-NEXT:     int32_t t23 = (int32_t)(t21 + t22);
// LIFT-NEXT:     int64_t t24 = u_7.bits.d;
// LIFT-NEXT:     int32_t t25 = (int32_t)t24;
// LIFT-NEXT:     int32_t t26 = (int32_t)(t23 + t25);
// LIFT-NEXT:     return t26;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t packed_bitfield_layout(void) {
// LIFT-NEXT:     union PackedBytes_3 u_11;
// LIFT-NEXT:     struct Packed_2 t1 = {};
// LIFT-NEXT:     u_11.packed = t1;
// LIFT-NEXT:     int8_t t2 = (int8_t)((int32_t)0);
// LIFT-NEXT:     u_11.packed.tag = t2;
// LIFT-NEXT:     int8_t t3 = (int8_t)((int32_t)1);
// LIFT-NEXT:     u_11.packed.tag = t3;
// LIFT-NEXT:     uint32_t t4 = (uint32_t)((int32_t)100);
// LIFT-NEXT:     u_11.packed.x = t4;
// LIFT-NEXT:     uint32_t t5 = (uint32_t)((int32_t)2000);
// LIFT-NEXT:     u_11.packed.y = t5;
// LIFT-NEXT:     uint8_t *t6 = u_11.bytes;
// LIFT-NEXT:     uint8_t *t7 = t6 + ((int32_t)0);
// LIFT-NEXT:     uint8_t t8 = (*t7);
// LIFT-NEXT:     uint32_t t9 = (uint32_t)t8;
// LIFT-NEXT:     int32_t t10 = (int32_t)t9;
// LIFT-NEXT:     uint8_t *t11 = u_11.bytes;
// LIFT-NEXT:     uint8_t *t12 = t11 + ((int32_t)1);
// LIFT-NEXT:     uint8_t t13 = (*t12);
// LIFT-NEXT:     uint32_t t14 = (uint32_t)t13;
// LIFT-NEXT:     int32_t t15 = (int32_t)t14;
// LIFT-NEXT:     int32_t t16 = (int32_t)(t15 * ((int32_t)7));
// LIFT-NEXT:     int32_t t17 = (int32_t)(t10 + t16);
// LIFT-NEXT:     uint8_t *t18 = u_11.bytes;
// LIFT-NEXT:     uint8_t *t19 = t18 + ((int32_t)2);
// LIFT-NEXT:     uint8_t t20 = (*t19);
// LIFT-NEXT:     uint32_t t21 = (uint32_t)t20;
// LIFT-NEXT:     int32_t t22 = (int32_t)t21;
// LIFT-NEXT:     int32_t t23 = (int32_t)(t22 * ((int32_t)31));
// LIFT-NEXT:     int32_t t24 = (int32_t)(t17 + t23);
// LIFT-NEXT:     uint8_t *t25 = u_11.bytes;
// LIFT-NEXT:     uint8_t *t26 = t25 + ((int32_t)3);
// LIFT-NEXT:     uint8_t t27 = (*t26);
// LIFT-NEXT:     uint32_t t28 = (uint32_t)t27;
// LIFT-NEXT:     int32_t t29 = (int32_t)t28;
// LIFT-NEXT:     int32_t t30 = (int32_t)(t29 * ((int32_t)101));
// LIFT-NEXT:     int32_t t31 = (int32_t)(t24 + t30);
// LIFT-NEXT:     return t31;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t alias_writes(void) {
// LIFT-NEXT:     int32_t x_13 = ((int32_t)1);
// LIFT-NEXT:     int32_t *t1 = &x_13;
// LIFT-NEXT:     int32_t *p_14 = t1;
// LIFT-NEXT:     int32_t *t2 = p_14;
// LIFT-NEXT:     int32_t *q_15 = t2;
// LIFT-NEXT:     int32_t *t3 = p_14;
// LIFT-NEXT:     int32_t t4 = (*t3);
// LIFT-NEXT:     int32_t t5 = (int32_t)(t4 + ((int32_t)10));
// LIFT-NEXT:     (*t3) = t5;
// LIFT-NEXT:     int32_t *t6 = q_15;
// LIFT-NEXT:     int32_t t7 = (*t6);
// LIFT-NEXT:     int32_t t8 = (int32_t)(t7 * ((int32_t)3));
// LIFT-NEXT:     (*t6) = t8;
// LIFT-NEXT:     int32_t t9 = x_13;
// LIFT-NEXT:     return t9;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t copy_then_mutate(void) {
// LIFT-NEXT:     struct Shape_5 a_17;
// LIFT-NEXT:     a_17.corners[0].x = ((int32_t)1);
// LIFT-NEXT:     a_17.corners[0].y = ((int32_t)2);
// LIFT-NEXT:     a_17.corners[1].x = ((int32_t)3);
// LIFT-NEXT:     a_17.corners[1].y = ((int32_t)4);
// LIFT-NEXT:     a_17.sides = ((int32_t)4);
// LIFT-NEXT:     struct Shape_5 t1 = a_17;
// LIFT-NEXT:     struct Shape_5 b_18 = t1;
// LIFT-NEXT:     struct Point_4 *t2 = a_17.corners;
// LIFT-NEXT:     struct Point_4 *t3 = t2 + ((int32_t)1);
// LIFT-NEXT:     (*t3).y = ((int32_t)40);
// LIFT-NEXT:     struct Point_4 *t4 = b_18.corners;
// LIFT-NEXT:     struct Point_4 *t5 = t4 + ((int32_t)0);
// LIFT-NEXT:     struct Point_4 *t6 = &(*t5);
// LIFT-NEXT:     struct Point_4 *corner_19 = t6;
// LIFT-NEXT:     struct Point_4 *t7 = corner_19;
// LIFT-NEXT:     (*t7).x = ((int32_t)100);
// LIFT-NEXT:     struct Point_4 *t8 = a_17.corners;
// LIFT-NEXT:     struct Point_4 *t9 = t8 + ((int32_t)1);
// LIFT-NEXT:     int32_t t10 = (*t9).y;
// LIFT-NEXT:     struct Point_4 *t11 = b_18.corners;
// LIFT-NEXT:     struct Point_4 *t12 = t11 + ((int32_t)1);
// LIFT-NEXT:     int32_t t13 = (*t12).y;
// LIFT-NEXT:     int32_t t14 = (int32_t)(t10 + t13);
// LIFT-NEXT:     struct Point_4 *t15 = b_18.corners;
// LIFT-NEXT:     struct Point_4 *t16 = t15 + ((int32_t)0);
// LIFT-NEXT:     int32_t t17 = (*t16).x;
// LIFT-NEXT:     int32_t t18 = (int32_t)(t14 + t17);
// LIFT-NEXT:     struct Point_4 *t19 = a_17.corners;
// LIFT-NEXT:     struct Point_4 *t20 = t19 + ((int32_t)0);
// LIFT-NEXT:     int32_t t21 = (*t20).x;
// LIFT-NEXT:     int32_t t22 = (int32_t)(t18 + t21);
// LIFT-NEXT:     return t22;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t array_of_structs(void) {
// LIFT-NEXT:     _Alignas(16) struct Point_4 points_21[3] = {};
// LIFT-NEXT:     points_21[1].x = ((int32_t)5);
// LIFT-NEXT:     points_21[1].y = ((int32_t)6);
// LIFT-NEXT:     struct Point_4 *t1 = points_21;
// LIFT-NEXT:     struct Point_4 *t2 = t1 + ((int32_t)3);
// LIFT-NEXT:     struct Point_4 *end_22 = t2;
// LIFT-NEXT:     int32_t total_23 = ((int32_t)0);
// LIFT-NEXT:     {
// LIFT-NEXT:         struct Point_4 *t3 = points_21;
// LIFT-NEXT:         struct Point_4 *p_24 = t3;
// LIFT-NEXT:         for (; ({
// LIFT-NEXT:             struct Point_4 *t4 = p_24;
// LIFT-NEXT:             struct Point_4 *t5 = end_22;
// LIFT-NEXT:             _Bool t6 = (_Bool)(t4 < t5);
// LIFT-NEXT:             t6;
// LIFT-NEXT:         });
// LIFT-NEXT:         ({
// LIFT-NEXT:             struct Point_4 *t7 = p_24;
// LIFT-NEXT:             struct Point_4 *t8 = t7 + ((int32_t)1);
// LIFT-NEXT:             p_24 = t8;
// LIFT-NEXT:             (void)0;
// LIFT-NEXT:         })) {
// LIFT-NEXT:             int32_t t9 = total_23;
// LIFT-NEXT:             struct Point_4 *t10 = p_24;
// LIFT-NEXT:             int32_t t11 = (*t10).x;
// LIFT-NEXT:             int32_t t12 = (int32_t)(t11 * ((int32_t)10));
// LIFT-NEXT:             struct Point_4 *t13 = p_24;
// LIFT-NEXT:             int32_t t14 = (*t13).y;
// LIFT-NEXT:             int32_t t15 = (int32_t)(t12 + t14);
// LIFT-NEXT:             int32_t t16 = (int32_t)(t9 + t15);
// LIFT-NEXT:             total_23 = t16;
// LIFT-NEXT:             slate_lift_continue_35: ;
// LIFT-NEXT:         }
// LIFT-NEXT:         slate_lift_break_35: ;
// LIFT-NEXT:     }
// LIFT-NEXT:     int32_t t17 = total_23;
// LIFT-NEXT:     struct Point_4 *t18 = end_22;
// LIFT-NEXT:     struct Point_4 *t19 = points_21;
// LIFT-NEXT:     int64_t t20 = (int64_t)(t18 - t19);
// LIFT-NEXT:     int32_t t21 = (int32_t)t20;
// LIFT-NEXT:     int32_t t22 = (int32_t)(t17 + t21);
// LIFT-NEXT:     return t22;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t range_designator(void) {
// LIFT-NEXT:     _Alignas(16) int32_t values_26[6] = {};
// LIFT-NEXT:     values_26[1] = ((int32_t)7);
// LIFT-NEXT:     values_26[2] = ((int32_t)1);
// LIFT-NEXT:     for (uint64_t t1 = 3; t1 <= 4; t1++) {
// LIFT-NEXT:         values_26[t1] = ((int32_t)7);
// LIFT-NEXT:     }
// LIFT-NEXT:     int32_t *t2 = values_26;
// LIFT-NEXT:     int32_t *t3 = t2 + ((int32_t)0);
// LIFT-NEXT:     int32_t t4 = (*t3);
// LIFT-NEXT:     int32_t *t5 = values_26;
// LIFT-NEXT:     int32_t *t6 = t5 + ((int32_t)1);
// LIFT-NEXT:     int32_t t7 = (*t6);
// LIFT-NEXT:     int32_t t8 = (int32_t)(t4 + t7);
// LIFT-NEXT:     int32_t *t9 = values_26;
// LIFT-NEXT:     int32_t *t10 = t9 + ((int32_t)2);
// LIFT-NEXT:     int32_t t11 = (*t10);
// LIFT-NEXT:     int32_t t12 = (int32_t)(t8 + t11);
// LIFT-NEXT:     int32_t *t13 = values_26;
// LIFT-NEXT:     int32_t *t14 = t13 + ((int32_t)3);
// LIFT-NEXT:     int32_t t15 = (*t14);
// LIFT-NEXT:     int32_t t16 = (int32_t)(t12 + t15);
// LIFT-NEXT:     int32_t *t17 = values_26;
// LIFT-NEXT:     int32_t *t18 = t17 + ((int32_t)4);
// LIFT-NEXT:     int32_t t19 = (*t18);
// LIFT-NEXT:     int32_t t20 = (int32_t)(t16 + t19);
// LIFT-NEXT:     int32_t *t21 = values_26;
// LIFT-NEXT:     int32_t *t22 = t21 + ((int32_t)5);
// LIFT-NEXT:     int32_t t23 = (*t22);
// LIFT-NEXT:     int32_t t24 = (int32_t)(t20 + t23);
// LIFT-NEXT:     return t24;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t nested_zero_fill(void) {
// LIFT-NEXT:     struct Shape_5 shape_28 = {};
// LIFT-NEXT:     shape_28.corners[1].y = ((int32_t)9);
// LIFT-NEXT:     struct Point_4 *t1 = shape_28.corners;
// LIFT-NEXT:     struct Point_4 *t2 = t1 + ((int32_t)0);
// LIFT-NEXT:     int32_t t3 = (*t2).x;
// LIFT-NEXT:     struct Point_4 *t4 = shape_28.corners;
// LIFT-NEXT:     struct Point_4 *t5 = t4 + ((int32_t)1);
// LIFT-NEXT:     int32_t t6 = (*t5).x;
// LIFT-NEXT:     int32_t t7 = (int32_t)(t3 + t6);
// LIFT-NEXT:     struct Point_4 *t8 = shape_28.corners;
// LIFT-NEXT:     struct Point_4 *t9 = t8 + ((int32_t)1);
// LIFT-NEXT:     int32_t t10 = (*t9).y;
// LIFT-NEXT:     int32_t t11 = (int32_t)(t7 + t10);
// LIFT-NEXT:     int32_t t12 = shape_28.sides;
// LIFT-NEXT:     int32_t t13 = (int32_t)(t11 + t12);
// LIFT-NEXT:     return t13;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t pointer_to_array(void) {
// LIFT-NEXT:     _Alignas(16) int32_t grid_30[2][3];
// LIFT-NEXT:     grid_30[0][0] = ((int32_t)1);
// LIFT-NEXT:     grid_30[0][1] = ((int32_t)2);
// LIFT-NEXT:     grid_30[0][2] = ((int32_t)3);
// LIFT-NEXT:     grid_30[1][0] = ((int32_t)4);
// LIFT-NEXT:     grid_30[1][1] = ((int32_t)5);
// LIFT-NEXT:     grid_30[1][2] = ((int32_t)6);
// LIFT-NEXT:     int32_t (*t1)[3] = grid_30;
// LIFT-NEXT:     int32_t (*t2)[3] = t1 + ((int32_t)1);
// LIFT-NEXT:     int32_t (*t3)[3] = &(*t2);
// LIFT-NEXT:     int32_t (*row_31)[3] = t3;
// LIFT-NEXT:     int32_t (*t4)[3] = row_31;
// LIFT-NEXT:     int32_t *t5 = (*t4);
// LIFT-NEXT:     int32_t *t6 = t5 + ((int32_t)2);
// LIFT-NEXT:     (*t6) = ((int32_t)60);
// LIFT-NEXT:     int32_t (*t7)[3] = grid_30;
// LIFT-NEXT:     int32_t (*t8)[3] = t7 + ((int32_t)1);
// LIFT-NEXT:     int32_t *t9 = (*t8);
// LIFT-NEXT:     int32_t *t10 = t9 + ((int32_t)2);
// LIFT-NEXT:     int32_t t11 = (*t10);
// LIFT-NEXT:     int32_t (*t12)[3] = row_31;
// LIFT-NEXT:     int32_t *t13 = (*t12);
// LIFT-NEXT:     int32_t *t14 = t13 + ((int32_t)0);
// LIFT-NEXT:     int32_t t15 = (*t14);
// LIFT-NEXT:     int32_t t16 = (int32_t)(t11 + t15);
// LIFT-NEXT:     return t16;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t compound_literal_copy(void) {
// LIFT-NEXT:     struct Point_4 v_36 = {};
// LIFT-NEXT:     v_36.y = ((int32_t)8);
// LIFT-NEXT:     struct Point_4 t1 = v_36;
// LIFT-NEXT:     struct Point_4 p_33 = t1;
// LIFT-NEXT:     int32_t t2 = p_33.x;
// LIFT-NEXT:     int32_t t3 = p_33.y;
// LIFT-NEXT:     int32_t t4 = (int32_t)(t2 + t3);
// LIFT-NEXT:     return t4;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int main(int argc, char **argv) {
// LIFT-NEXT:     const char *only = argc > 1 ? argv[1] : 0;
// LIFT-NEXT:     (void)only;
// LIFT-NEXT:     if (!only || !strcmp(only, "bitfield_layout")) {
// LIFT-NEXT:         printf("@bitfield_layout: return i32 %lld\n", (long long)bitfield_layout());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "packed_bitfield_layout")) {
// LIFT-NEXT:         printf("@packed_bitfield_layout: return i32 %lld\n", (long long)packed_bitfield_layout());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "alias_writes")) {
// LIFT-NEXT:         printf("@alias_writes: return i32 %lld\n", (long long)alias_writes());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "copy_then_mutate")) {
// LIFT-NEXT:         printf("@copy_then_mutate: return i32 %lld\n", (long long)copy_then_mutate());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "array_of_structs")) {
// LIFT-NEXT:         printf("@array_of_structs: return i32 %lld\n", (long long)array_of_structs());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "range_designator")) {
// LIFT-NEXT:         printf("@range_designator: return i32 %lld\n", (long long)range_designator());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "nested_zero_fill")) {
// LIFT-NEXT:         printf("@nested_zero_fill: return i32 %lld\n", (long long)nested_zero_fill());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "pointer_to_array")) {
// LIFT-NEXT:         printf("@pointer_to_array: return i32 %lld\n", (long long)pointer_to_array());
// LIFT-NEXT:     }
// LIFT-NEXT:     if (!only || !strcmp(only, "compound_literal_copy")) {
// LIFT-NEXT:         printf("@compound_literal_copy: return i32 %lld\n", (long long)compound_literal_copy());
// LIFT-NEXT:     }
// LIFT-NEXT:     return 0;
// LIFT-NEXT: }
