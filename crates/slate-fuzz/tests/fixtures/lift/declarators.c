// INTERP-ARGS: -target x86_64-unknown-linux-gnu

struct Tree;
struct Forest { struct Tree *first; struct Forest *rest; };
struct Tree { struct Forest children; struct Forest pair[2]; const char *const *labels; int weight; };
struct Flex { short n; long long data[]; };
union Word { int i; float f; unsigned char bytes[3]; };
struct WithAnon { int k; union { int i; float f; }; struct { char x, y; } point; };
struct __attribute__((packed)) Packed { char c; int i; short s; };
struct __attribute__((packed, aligned(4))) PackedAligned { char c; int i; short s; };
#pragma pack(push, 2)
struct Pack2 { char c; long long l; int i; };
#pragma pack(pop)
struct Wide { _Alignas(32) char c; };
struct Bits { unsigned a : 3; int b : 5; char c; int : 0; _Bool flag : 1; long long ll : 40; };
struct __attribute__((packed)) PackedBits { char c; unsigned x : 7; unsigned y : 11; };
typedef int (*binary)(int, struct Tree *);

static struct Tree *nothing(binary callback, const volatile int *const *cursor) {
  (void)callback;
  (void)cursor;
  return 0;
}

int is_null(struct Tree *tree) { return tree == 0; }

int locals(void) {
  struct Tree tree;
  struct Flex *flex;
  union Word word;
  struct WithAnon anon;
  struct Packed packed;
  struct PackedAligned packed_aligned;
  struct Pack2 pack2;
  struct Wide wide;
  struct Bits bits;
  struct PackedBits packed_bits;
  int grid[3][4];
  int *row[2];
  int (*whole)[4];
  int (*table[2])(struct Forest *, ...);
  void (*(*handler)(int, void (*)(int)))(int);
  char (*(*menu)[3])(void);
  binary op = 0;
  return is_null(nothing(op, 0)) + 6;
}

// CHECK: @locals: return i32 7
// LIFT: #include <stdint.h>
// LIFT-NEXT: #include <stdio.h>
// LIFT-NEXT: #include <string.h>
// LIFT-NEXT: #pragma STDC FP_CONTRACT OFF
// LIFT-EMPTY:
// LIFT-NEXT: #if !defined(__x86_64__)
// LIFT-NEXT: #error lifted C targets x86_64-unknown-linux-gnu
// LIFT-NEXT: #endif
// LIFT-EMPTY:
// LIFT-NEXT: struct Tree_0;
// LIFT-NEXT: struct Forest_1;
// LIFT-NEXT: struct Flex_2;
// LIFT-NEXT: union Word_3;
// LIFT-NEXT: struct WithAnon_4;
// LIFT-NEXT: union type_5;
// LIFT-NEXT: struct type_6;
// LIFT-NEXT: struct Packed_7;
// LIFT-NEXT: struct PackedAligned_8;
// LIFT-NEXT: struct Pack2_9;
// LIFT-NEXT: struct Wide_10;
// LIFT-NEXT: struct Bits_11;
// LIFT-NEXT: struct PackedBits_12;
// LIFT-EMPTY:
// LIFT-NEXT: struct Forest_1 {
// LIFT-NEXT:     struct Tree_0 *first;
// LIFT-NEXT:     struct Forest_1 *rest;
// LIFT-NEXT: } __attribute__((aligned(8)));
// LIFT-NEXT: _Static_assert(sizeof(struct Forest_1) == 16, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct Forest_1) == 8, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Forest_1, first) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Forest_1, rest) == 8, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct Tree_0 {
// LIFT-NEXT:     struct Forest_1 children;
// LIFT-NEXT:     struct Forest_1 pair[2];
// LIFT-NEXT:     const int8_t *const *labels;
// LIFT-NEXT:     int32_t weight;
// LIFT-NEXT: } __attribute__((aligned(8)));
// LIFT-NEXT: _Static_assert(sizeof(struct Tree_0) == 64, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct Tree_0) == 8, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Tree_0, children) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Tree_0, pair) == 16, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Tree_0, labels) == 48, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Tree_0, weight) == 56, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct Flex_2 {
// LIFT-NEXT:     int16_t n;
// LIFT-NEXT:     int64_t data[];
// LIFT-NEXT: } __attribute__((aligned(8)));
// LIFT-NEXT: _Static_assert(sizeof(struct Flex_2) == 8, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct Flex_2) == 8, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Flex_2, n) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Flex_2, data) == 8, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: union Word_3 {
// LIFT-NEXT:     int32_t i;
// LIFT-NEXT:     float f;
// LIFT-NEXT:     uint8_t bytes[3];
// LIFT-NEXT: } __attribute__((aligned(4)));
// LIFT-NEXT: _Static_assert(sizeof(union Word_3) == 4, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(union Word_3) == 4, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(union Word_3, i) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(union Word_3, f) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(union Word_3, bytes) == 0, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: union type_5 {
// LIFT-NEXT:     int32_t i;
// LIFT-NEXT:     float f;
// LIFT-NEXT: } __attribute__((aligned(4)));
// LIFT-NEXT: _Static_assert(sizeof(union type_5) == 4, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(union type_5) == 4, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(union type_5, i) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(union type_5, f) == 0, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct type_6 {
// LIFT-NEXT:     int8_t x;
// LIFT-NEXT:     int8_t y;
// LIFT-NEXT: } __attribute__((aligned(1)));
// LIFT-NEXT: _Static_assert(sizeof(struct type_6) == 2, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct type_6) == 1, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct type_6, x) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct type_6, y) == 1, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct WithAnon_4 {
// LIFT-NEXT:     int32_t k;
// LIFT-NEXT:     union type_5 field1;
// LIFT-NEXT:     struct type_6 point;
// LIFT-NEXT: } __attribute__((aligned(4)));
// LIFT-NEXT: _Static_assert(sizeof(struct WithAnon_4) == 12, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct WithAnon_4) == 4, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct WithAnon_4, k) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct WithAnon_4, field1) == 4, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct WithAnon_4, point) == 8, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct Packed_7 {
// LIFT-NEXT:     int8_t c;
// LIFT-NEXT:     int32_t i __attribute__((packed));
// LIFT-NEXT:     int16_t s __attribute__((packed));
// LIFT-NEXT: } __attribute__((aligned(1)));
// LIFT-NEXT: _Static_assert(sizeof(struct Packed_7) == 7, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct Packed_7) == 1, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Packed_7, c) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Packed_7, i) == 1, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Packed_7, s) == 5, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct PackedAligned_8 {
// LIFT-NEXT:     int8_t c;
// LIFT-NEXT:     int32_t i __attribute__((packed));
// LIFT-NEXT:     int16_t s __attribute__((packed));
// LIFT-NEXT: } __attribute__((aligned(4)));
// LIFT-NEXT: _Static_assert(sizeof(struct PackedAligned_8) == 8, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct PackedAligned_8) == 4, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct PackedAligned_8, c) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct PackedAligned_8, i) == 1, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct PackedAligned_8, s) == 5, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct Pack2_9 {
// LIFT-NEXT:     int8_t c;
// LIFT-NEXT:     int64_t l __attribute__((packed, aligned(2)));
// LIFT-NEXT:     int32_t i __attribute__((packed, aligned(2)));
// LIFT-NEXT: } __attribute__((aligned(2)));
// LIFT-NEXT: _Static_assert(sizeof(struct Pack2_9) == 14, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct Pack2_9) == 2, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Pack2_9, c) == 0, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Pack2_9, l) == 2, "IR offset");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Pack2_9, i) == 10, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct Wide_10 {
// LIFT-NEXT:     int8_t c;
// LIFT-NEXT: } __attribute__((aligned(32)));
// LIFT-NEXT: _Static_assert(sizeof(struct Wide_10) == 32, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct Wide_10) == 32, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Wide_10, c) == 0, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct Bits_11 {
// LIFT-NEXT:     uint32_t a : 3;
// LIFT-NEXT:     int32_t b : 5;
// LIFT-NEXT:     int8_t c;
// LIFT-NEXT:     int32_t : 0;
// LIFT-NEXT:     _Bool flag : 1;
// LIFT-NEXT:     int64_t ll : 40;
// LIFT-NEXT: } __attribute__((aligned(8)));
// LIFT-NEXT: _Static_assert(sizeof(struct Bits_11) == 16, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct Bits_11) == 8, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct Bits_11, c) == 1, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct PackedBits_12 {
// LIFT-NEXT:     int8_t c;
// LIFT-NEXT:     uint32_t x : 7 __attribute__((packed));
// LIFT-NEXT:     uint32_t y : 11 __attribute__((packed));
// LIFT-NEXT: } __attribute__((aligned(1)));
// LIFT-NEXT: _Static_assert(sizeof(struct PackedBits_12) == 4, "IR size");
// LIFT-NEXT: _Static_assert(_Alignof(struct PackedBits_12) == 1, "IR alignment");
// LIFT-NEXT: _Static_assert(__builtin_offsetof(struct PackedBits_12, c) == 0, "IR offset");
// LIFT-EMPTY:
// LIFT-NEXT: struct Tree_0 *nothing(int32_t (*callback_15)(int32_t, struct Tree_0 *), const volatile int32_t *const *cursor_16);
// LIFT-NEXT: int32_t is_null(struct Tree_0 *tree_18);
// LIFT-NEXT: int32_t locals(void);
// LIFT-EMPTY:
// LIFT-NEXT: struct Tree_0 *nothing(int32_t (*callback_15)(int32_t, struct Tree_0 *), const volatile int32_t *const *cursor_16) {
// LIFT-NEXT:     int32_t (*t1)(int32_t, struct Tree_0 *) = callback_15;
// LIFT-NEXT:     const volatile int32_t *const *t2 = cursor_16;
// LIFT-NEXT:     return ((void *)0);
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t is_null(struct Tree_0 *tree_18) {
// LIFT-NEXT:     struct Tree_0 *t1 = tree_18;
// LIFT-NEXT:     _Bool t2 = (_Bool)(t1 == ((void *)0));
// LIFT-NEXT:     int32_t t3 = (int32_t)t2;
// LIFT-NEXT:     return t3;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int32_t locals(void) {
// LIFT-NEXT:     struct Tree_0 tree_20;
// LIFT-NEXT:     struct Flex_2 *flex_21;
// LIFT-NEXT:     union Word_3 word_22;
// LIFT-NEXT:     struct WithAnon_4 anon_23;
// LIFT-NEXT:     struct Packed_7 packed_24;
// LIFT-NEXT:     struct PackedAligned_8 packed_aligned_25;
// LIFT-NEXT:     struct Pack2_9 pack2_26;
// LIFT-NEXT:     struct Wide_10 wide_27;
// LIFT-NEXT:     struct Bits_11 bits_28;
// LIFT-NEXT:     struct PackedBits_12 packed_bits_29;
// LIFT-NEXT:     _Alignas(16) int32_t grid_30[3][4];
// LIFT-NEXT:     _Alignas(16) int32_t *row_31[2];
// LIFT-NEXT:     int32_t (*whole_32)[4];
// LIFT-NEXT:     _Alignas(16) int32_t (*table_33[2])(struct Forest_1 *, ...);
// LIFT-NEXT:     void (*(*handler_34)(int32_t, void (*)(int32_t)))(int32_t);
// LIFT-NEXT:     int8_t (*(*menu_35)[3])(void);
// LIFT-NEXT:     int32_t (*op_36)(int32_t, struct Tree_0 *) = ((void *)0);
// LIFT-NEXT:     int32_t (*t1)(int32_t, struct Tree_0 *) = op_36;
// LIFT-NEXT:     struct Tree_0 *t2 = nothing(t1, ((void *)0));
// LIFT-NEXT:     int32_t t3 = is_null(t2);
// LIFT-NEXT:     int32_t t4 = (int32_t)(t3 + ((int32_t)6));
// LIFT-NEXT:     return t4;
// LIFT-NEXT: }
// LIFT-EMPTY:
// LIFT-NEXT: int main(int argc, char **argv) {
// LIFT-NEXT:     const char *only = argc > 1 ? argv[1] : 0;
// LIFT-NEXT:     (void)only;
// LIFT-NEXT:     if (!only || !strcmp(only, "locals")) {
// LIFT-NEXT:         printf("@locals: return i32 %lld\n", (long long)locals());
// LIFT-NEXT:     }
// LIFT-NEXT:     return 0;
// LIFT-NEXT: }
