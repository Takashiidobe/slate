/* PR c/52577 */
/* { dg-do compile } */
/* { dg-options "-Wunused" } */

typedef int V __attribute__((vector_size (sizeof (int) * 4)));

void
f1 (V *p)
{
  V mask = { 1, 2, 3, 0 };
  *p = __builtin_shuffle (*p, mask);
}

void
f2 (V *p, V *q)
{
  V mask = { 1, 2, 3, 0 };
  *p = __builtin_shuffle (*p, *q, mask);
}

void
f3 (V *p, V *mask)
{
  V a = { 1, 2, 3, 0 };
  *p = __builtin_shuffle (a, *mask);
}

void
f4 (V *p, V *mask)
{
  V a = { 1, 2, 3, 0 };
  V b = { 2, 3, 4, 1 };
  *p = __builtin_shuffle (a, b, *mask);
}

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
// DEFAULT-NEXT:     type @type[[TYPE_V:[0-9]+]] V = vector<i32, 4>;
// DEFAULT-NEXT:     fn %[[VALUE_f1:[0-9]+]] @f1(%[[VALUE_p:[0-9]+]] p: ptr<vector<i32, 4>> [c="V *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(V *)"] {
// DEFAULT-NEXT:         let %[[VALUE_mask:[0-9]+]] mask: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(2), index2 = const<i32>(3), index3 = const<i32>(0)) [c="V"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p]])), shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_mask]]) [c="V"])>(read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p]]))) [c="V"]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f2:[0-9]+]] @f2(%[[VALUE_p_2:[0-9]+]] p: ptr<vector<i32, 4>> [c="V *"], %[[VALUE_q:[0-9]+]] q: ptr<vector<i32, 4>> [c="V *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(V *, V *)"] {
// DEFAULT-NEXT:         let %[[VALUE_mask_2:[0-9]+]] mask: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(2), index2 = const<i32>(3), index3 = const<i32>(0)) [c="V"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_2]])), shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(%[[VALUE_mask_2]]) [c="V"])>(read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_2]]))) [c="V"], read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_q]]))) [c="V"]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f3:[0-9]+]] @f3(%[[VALUE_p_3:[0-9]+]] p: ptr<vector<i32, 4>> [c="V *"], %[[VALUE_mask_3:[0-9]+]] mask: ptr<vector<i32, 4>> [c="V *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(V *, V *)"] {
// DEFAULT-NEXT:         let %[[VALUE_a:[0-9]+]] a: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(2), index2 = const<i32>(3), index3 = const<i32>(0)) [c="V"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_3]])), shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_mask_3]]))) [c="V"])>(read<vector<i32, 4>>(%[[VALUE_a]]) [c="V"]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f4:[0-9]+]] @f4(%[[VALUE_p_4:[0-9]+]] p: ptr<vector<i32, 4>> [c="V *"], %[[VALUE_mask_4:[0-9]+]] mask: ptr<vector<i32, 4>> [c="V *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(V *, V *)"] {
// DEFAULT-NEXT:         let %[[VALUE_a_2:[0-9]+]] a: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(2), index2 = const<i32>(3), index3 = const<i32>(0)) [c="V"];
// DEFAULT-NEXT:         let %[[VALUE_b:[0-9]+]] b: vector<i32, 4> [storage=automatic] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(2), index1 = const<i32>(3), index2 = const<i32>(4), index3 = const<i32>(1)) [c="V"];
// DEFAULT-NEXT:         write<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_p_4]])), shuffle<vector<i32, 4>, mask=dynamic(read<vector<i32, 4>>(deref(read<ptr<vector<i32, 4>>>(%[[VALUE_mask_4]]))) [c="V"])>(read<vector<i32, 4>>(%[[VALUE_a_2]]) [c="V"], read<vector<i32, 4>>(%[[VALUE_b]]) [c="V"]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
