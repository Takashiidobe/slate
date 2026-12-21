/* { dg-do compile } */
/* { dg-options "-O2 -fdump-tree-forwprop3" } */

typedef int v4si __attribute__((vector_size(16)));
typedef short v8hi __attribute__((vector_size(16)));

typedef union {
  v4si s;
  v8hi h;
} int128;

int128 concat (int128 a, int128 b) {
  int128 x, y, res;
  v4si zero = { 0, 0, 0, 0 };
  v4si sel0 = { 3, 4, 5, 6 };
  v8hi sel1 = { 0, 1, 10, 11, 12, 13, 14, 15 };
  x.s = __builtin_shuffle (a.s, zero, sel0);
  y.s = __builtin_shuffle (zero, b.s, sel0);
  res.h = __builtin_shuffle (x.h, y.h, sel1);
  return res;
}

/* { dg-final { scan-tree-dump-times "VEC_PERM_EXPR" 1 "forwprop3" } } */

// SLATE-FILECHECK-FLAVOR gcc
// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-STD DEFAULT gnu23

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: module {
// DEFAULT-NEXT:     target "x86_64-unknown-linux-gnu" {
// DEFAULT-NEXT:         endian = little;
// DEFAULT-NEXT:         pointer [size=8, align=8];
// DEFAULT-NEXT:         stack_alignment = 16;
// DEFAULT-NEXT:         long_double = f80;
// DEFAULT-NEXT:         storage bool [size=1, align=1];
// DEFAULT-NEXT:         storage i8, u8 [size=1, align=1];
// DEFAULT-NEXT:         storage i16, u16 [size=2, align=2];
// DEFAULT-NEXT:         storage i32, u32 [size=4, align=4];
// DEFAULT-NEXT:         storage i64, u64 [size=8, align=8];
// DEFAULT-NEXT:         storage i128, u128 [size=16, align=16];
// DEFAULT-NEXT:         storage bf16 [size=2, align=2];
// DEFAULT-NEXT:         storage f16 [size=2, align=2];
// DEFAULT-NEXT:         storage f32 [size=4, align=4];
// DEFAULT-NEXT:         storage f64 [size=8, align=8];
// DEFAULT-NEXT:         storage f80 [size=16, align=16];
// DEFAULT-NEXT:         storage f128 [size=16, align=16];
// DEFAULT-NEXT:         storage d32 [size=4, align=4];
// DEFAULT-NEXT:         storage d64 [size=8, align=8];
// DEFAULT-NEXT:         storage d128 [size=16, align=16];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     atomic_layout = unchanged;
// DEFAULT-NEXT:     alloca [padding=8, align=16];
// DEFAULT-NEXT:     type @type[[TYPE_v4si:[0-9]+]] v4si = vector<i32, 4>;
// DEFAULT-NEXT:     type @type[[TYPE_v8hi:[0-9]+]] v8hi = vector<i16, 8>;
// DEFAULT-NEXT:     type @type[[TYPE0:[0-9]+]] = union {
// DEFAULT-NEXT:         field0 s: vector<i32, 4> [c="v4si"];
// DEFAULT-NEXT:         field1 h: vector<i16, 8> [c="v8hi"];
// DEFAULT-NEXT:     } [size=16, align=16, offsets=[0, 0]];
// DEFAULT-NEXT:     type @type[[TYPE_int128:[0-9]+]] int128 = @type[[TYPE0]];
// DEFAULT-NEXT:     fn %[[VALUE_concat:[0-9]+]] @concat(%[[VALUE_a:[0-9]+]] a: @type[[TYPE0]] [c="int128"], %[[VALUE_b:[0-9]+]] b: @type[[TYPE0]] [c="int128"]) -> @type[[TYPE0]] [linkage=external] [abi=sysv64(native_c, native_c) -> native_c] [fallthrough=ub_if_used] [c="int128(int128, int128)"] {
// DEFAULT-NEXT:         let %[[VALUE_x:[0-9]+]] x: @type[[TYPE0]] [storage=automatic] [c="int128"];
// DEFAULT-NEXT:         let %[[VALUE_y:[0-9]+]] y: @type[[TYPE0]] [storage=automatic] [c="int128"];
// DEFAULT-NEXT:         let %[[VALUE_res:[0-9]+]] res: @type[[TYPE0]] [storage=automatic] [c="int128"];
// DEFAULT-NEXT:         let %[[VALUE_zero:[0-9]+]] zero: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(0), index2 = const<i32>(0), index3 = const<i32>(0)) [c="v4si"];
// DEFAULT-NEXT:         let %[[VALUE_sel0:[0-9]+]] sel0: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(3), index1 = const<i32>(4), index2 = const<i32>(5), index3 = const<i32>(6)) [c="v4si"];
// DEFAULT-NEXT:         let %[[VALUE_sel1:[0-9]+]] sel1: vector<i16, 8> [storage=automatic] = aggregate<vector<i16, 8>, zero_fill=false>(index0 = truncate<i16, reason=assign, fits=always>(const<i32>(0)), index1 = truncate<i16, reason=assign, fits=always>(const<i32>(1)), index2 = truncate<i16, reason=assign, fits=always>(const<i32>(10)), index3 = truncate<i16, reason=assign, fits=always>(const<i32>(11)), index4 = truncate<i16, reason=assign, fits=always>(const<i32>(12)), index5 = truncate<i16, reason=assign, fits=always>(const<i32>(13)), index6 = truncate<i16, reason=assign, fits=always>(const<i32>(14)), index7 = truncate<i16, reason=assign, fits=always>(const<i32>(15))) [c="v8hi"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(field0(%[[VALUE_x]]), shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel0]]) [c="v4si"])>(read<vector<i32, 4>>(field0(%[[VALUE_a]])) [c="v4si"], read<vector<i32, 4>>(%[[VALUE_zero]]) [c="v4si"]) [c="v4si"]) [c="v4si"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(field0(%[[VALUE_y]]), shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_sel0]]) [c="v4si"])>(read<vector<i32, 4>>(%[[VALUE_zero]]) [c="v4si"], read<vector<i32, 4>>(field0(%[[VALUE_b]])) [c="v4si"]) [c="v4si"]) [c="v4si"];
// DEFAULT-NEXT:         write<vector<i16, 8>>(field1(%[[VALUE_res]]), shuffle<vector<i16, 8>, mask=dynamic(read<vector<i16, 8>>(%[[VALUE_sel1]]) [c="v8hi"])>(read<vector<i16, 8>>(field1(%[[VALUE_x]])) [c="v8hi"], read<vector<i16, 8>>(field1(%[[VALUE_y]])) [c="v8hi"]) [c="v8hi"]) [c="v8hi"];
// DEFAULT-NEXT:         return copy<@type[[TYPE0]], reason=return>(read<@type[[TYPE0]]>(%[[VALUE_res]]) [c="int128"]) [c="int128"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
