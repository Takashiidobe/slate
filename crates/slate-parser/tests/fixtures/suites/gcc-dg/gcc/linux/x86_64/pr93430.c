/* PR target/93430 */
/* { dg-do compile } */
/* { dg-options "-O2" } */
/* { dg-additional-options "-mavx -mno-avx2" { target avx } } */

typedef double V __attribute__((vector_size (4 * sizeof (double))));
typedef long long VI __attribute__((vector_size (4 * sizeof (long long))));

#if __SIZEOF_DOUBLE__ == __SIZEOF_LONG_LONG__
void
foo (V *x, V *y)
{
  y[0] = __builtin_shuffle (x[0], x[0], (VI) { 0, 0, 0, 0 });
}

void
bar (V *x, V *y)
{
  y[0] = __builtin_shuffle (x[0], x[0], (VI) { 1, 1, 1, 1 });
}

void
baz (V *x, V *y)
{
  y[0] = __builtin_shuffle (x[0], x[0], (VI) { 2, 2, 2, 2 });
}

void
qux (V *x, V *y)
{
  y[0] = __builtin_shuffle (x[0], x[0], (VI) { 3, 3, 3, 3 });
}
#endif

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
// DEFAULT-NEXT:     type @type[[TYPE_V:[0-9]+]] V = vector<f64, 4>;
// DEFAULT-NEXT:     type @type[[TYPE_VI:[0-9]+]] VI = vector<i64, 4>;
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo(%[[VALUE_x:[0-9]+]] x: ptr<vector<f64, 4>> [c="V *"], %[[VALUE_y:[0-9]+]] y: ptr<vector<f64, 4>> [c="V *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(V *, V *)"] {
// DEFAULT-NEXT:         write<vector<f64, 4>>(deref(ptr_offset<ptr<vector<f64, 4>>, subtract=false, element=vector<f64, 4>, overflow=ub>(read<ptr<vector<f64, 4>>>(%[[VALUE_y]]), const<i32>(0))), shuffle<vector<f64, 4>, mask=dynamic(read<vector<i64, 4>>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<vector<i64, 4>, zero_fill=false>(index0 = widen<i64, reason=assign>(const<i32>(0)), index1 = widen<i64, reason=assign>(const<i32>(0)), index2 = widen<i64, reason=assign>(const<i32>(0)), index3 = widen<i64, reason=assign>(const<i32>(0)))) [c="VI"])>(read<vector<f64, 4>>(deref(ptr_offset<ptr<vector<f64, 4>>, subtract=false, element=vector<f64, 4>, overflow=ub>(read<ptr<vector<f64, 4>>>(%[[VALUE_x]]), const<i32>(0)))) [c="V"], read<vector<f64, 4>>(deref(ptr_offset<ptr<vector<f64, 4>>, subtract=false, element=vector<f64, 4>, overflow=ub>(read<ptr<vector<f64, 4>>>(%[[VALUE_x]]), const<i32>(0)))) [c="V"]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_bar:[0-9]+]] @bar(%[[VALUE_x_2:[0-9]+]] x: ptr<vector<f64, 4>> [c="V *"], %[[VALUE_y_2:[0-9]+]] y: ptr<vector<f64, 4>> [c="V *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(V *, V *)"] {
// DEFAULT-NEXT:         write<vector<f64, 4>>(deref(ptr_offset<ptr<vector<f64, 4>>, subtract=false, element=vector<f64, 4>, overflow=ub>(read<ptr<vector<f64, 4>>>(%[[VALUE_y_2]]), const<i32>(0))), shuffle<vector<f64, 4>, mask=dynamic(read<vector<i64, 4>>(compound_literal %[[VALUE1:[0-9]+]] [storage=automatic] = aggregate<vector<i64, 4>, zero_fill=false>(index0 = widen<i64, reason=assign>(const<i32>(1)), index1 = widen<i64, reason=assign>(const<i32>(1)), index2 = widen<i64, reason=assign>(const<i32>(1)), index3 = widen<i64, reason=assign>(const<i32>(1)))) [c="VI"])>(read<vector<f64, 4>>(deref(ptr_offset<ptr<vector<f64, 4>>, subtract=false, element=vector<f64, 4>, overflow=ub>(read<ptr<vector<f64, 4>>>(%[[VALUE_x_2]]), const<i32>(0)))) [c="V"], read<vector<f64, 4>>(deref(ptr_offset<ptr<vector<f64, 4>>, subtract=false, element=vector<f64, 4>, overflow=ub>(read<ptr<vector<f64, 4>>>(%[[VALUE_x_2]]), const<i32>(0)))) [c="V"]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_baz:[0-9]+]] @baz(%[[VALUE_x_3:[0-9]+]] x: ptr<vector<f64, 4>> [c="V *"], %[[VALUE_y_3:[0-9]+]] y: ptr<vector<f64, 4>> [c="V *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(V *, V *)"] {
// DEFAULT-NEXT:         write<vector<f64, 4>>(deref(ptr_offset<ptr<vector<f64, 4>>, subtract=false, element=vector<f64, 4>, overflow=ub>(read<ptr<vector<f64, 4>>>(%[[VALUE_y_3]]), const<i32>(0))), shuffle<vector<f64, 4>, mask=dynamic(read<vector<i64, 4>>(compound_literal %[[VALUE2:[0-9]+]] [storage=automatic] = aggregate<vector<i64, 4>, zero_fill=false>(index0 = widen<i64, reason=assign>(const<i32>(2)), index1 = widen<i64, reason=assign>(const<i32>(2)), index2 = widen<i64, reason=assign>(const<i32>(2)), index3 = widen<i64, reason=assign>(const<i32>(2)))) [c="VI"])>(read<vector<f64, 4>>(deref(ptr_offset<ptr<vector<f64, 4>>, subtract=false, element=vector<f64, 4>, overflow=ub>(read<ptr<vector<f64, 4>>>(%[[VALUE_x_3]]), const<i32>(0)))) [c="V"], read<vector<f64, 4>>(deref(ptr_offset<ptr<vector<f64, 4>>, subtract=false, element=vector<f64, 4>, overflow=ub>(read<ptr<vector<f64, 4>>>(%[[VALUE_x_3]]), const<i32>(0)))) [c="V"]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_qux:[0-9]+]] @qux(%[[VALUE_x_4:[0-9]+]] x: ptr<vector<f64, 4>> [c="V *"], %[[VALUE_y_4:[0-9]+]] y: ptr<vector<f64, 4>> [c="V *"]) -> void [linkage=external] [fallthrough=ret_void] [c="void(V *, V *)"] {
// DEFAULT-NEXT:         write<vector<f64, 4>>(deref(ptr_offset<ptr<vector<f64, 4>>, subtract=false, element=vector<f64, 4>, overflow=ub>(read<ptr<vector<f64, 4>>>(%[[VALUE_y_4]]), const<i32>(0))), shuffle<vector<f64, 4>, mask=dynamic(read<vector<i64, 4>>(compound_literal %[[VALUE3:[0-9]+]] [storage=automatic] = aggregate<vector<i64, 4>, zero_fill=false>(index0 = widen<i64, reason=assign>(const<i32>(3)), index1 = widen<i64, reason=assign>(const<i32>(3)), index2 = widen<i64, reason=assign>(const<i32>(3)), index3 = widen<i64, reason=assign>(const<i32>(3)))) [c="VI"])>(read<vector<f64, 4>>(deref(ptr_offset<ptr<vector<f64, 4>>, subtract=false, element=vector<f64, 4>, overflow=ub>(read<ptr<vector<f64, 4>>>(%[[VALUE_x_4]]), const<i32>(0)))) [c="V"], read<vector<f64, 4>>(deref(ptr_offset<ptr<vector<f64, 4>>, subtract=false, element=vector<f64, 4>, overflow=ub>(read<ptr<vector<f64, 4>>>(%[[VALUE_x_4]]), const<i32>(0)))) [c="V"]) [c="V"]) [c="V"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
