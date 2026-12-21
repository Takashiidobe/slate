/* { dg-do compile } */
/* PR tree-optimization/123382 */

#define BS_VEC(type, num) type __attribute__((vector_size(num * sizeof(type))))

typedef BS_VEC(short, 4) v4s;
void f(int l, v4s *a, bool *b)
{
  for(int i =0;i < l; i++)
  {
    v4s t = a[i];
    if (b[i])
      t = __builtin_shufflevector(t, t, 3,3,2,3);
    else
      t = __builtin_shuffle(t, t, t);
    a[i] = t;
  }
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
// DEFAULT-NEXT:     type @type[[TYPE_v4s:[0-9]+]] v4s = vector<i16, 4>;
// DEFAULT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_l:[0-9]+]] l: i32, %[[VALUE_a:[0-9]+]] a: ptr<vector<i16, 4>> [c="v4s *"], %[[VALUE_b:[0-9]+]] b: ptr<bool>) -> void [linkage=external] [fallthrough=ret_void] [c="void(int, v4s *, _Bool *)"] {
// DEFAULT-NEXT:         for %[[VALUE0:[0-9]+]]
// DEFAULT-NEXT:             init:
// DEFAULT-NEXT:                 let %[[VALUE_i:[0-9]+]] i: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:             condition: lt<i32>(read<i32>(%[[VALUE_i]]), read<i32>(%[[VALUE_l]]))
// DEFAULT-NEXT:             increment: {
// DEFAULT-NEXT:                 update<i32, result=new>(%[[VALUE_i]], add<i32, overflow=ub>(old<i32>, const<i32>(1)));
// DEFAULT-NEXT:                 yield void;
// DEFAULT-NEXT:             }
// DEFAULT-NEXT:             body:
// DEFAULT-NEXT:                 {
// DEFAULT-NEXT:                     let %[[VALUE_t:[0-9]+]] t: vector<i16, 4> [storage=automatic] = read<vector<i16, 4>>(deref(ptr_offset<ptr<vector<i16, 4>>, subtract=false, element=vector<i16, 4>, overflow=ub>(read<ptr<vector<i16, 4>>>(%[[VALUE_a]]), read<i32>(%[[VALUE_i]])))) [c="v4s"] [c="v4s"];
// DEFAULT-NEXT:                     if read<bool>(deref(ptr_offset<ptr<bool>, subtract=false, element=bool, overflow=ub>(read<ptr<bool>>(%[[VALUE_b]]), read<i32>(%[[VALUE_i]]))))
// DEFAULT-NEXT:                         write<vector<i16, 4>>(%[[VALUE_t]], shuffle<vector<i16, 4>, mask=[3, 3, 2, 3]>(read<vector<i16, 4>>(%[[VALUE_t]]) [c="v4s"], read<vector<i16, 4>>(%[[VALUE_t]]) [c="v4s"]) [c="v4s"]) [c="v4s"];
// DEFAULT-NEXT:                     else
// DEFAULT-NEXT:                         write<vector<i16, 4>>(%[[VALUE_t]], shuffle<vector<i16, 4>, mask=dynamic(read<vector<i16, 4>>(%[[VALUE_t]]) [c="v4s"])>(read<vector<i16, 4>>(%[[VALUE_t]]) [c="v4s"], read<vector<i16, 4>>(%[[VALUE_t]]) [c="v4s"]) [c="v4s"]) [c="v4s"];
// DEFAULT-NEXT:                     write<vector<i16, 4>>(deref(ptr_offset<ptr<vector<i16, 4>>, subtract=false, element=vector<i16, 4>, overflow=ub>(read<ptr<vector<i16, 4>>>(%[[VALUE_a]]), read<i32>(%[[VALUE_i]]))), read<vector<i16, 4>>(%[[VALUE_t]]) [c="v4s"]) [c="v4s"];
// DEFAULT-NEXT:                 }
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
