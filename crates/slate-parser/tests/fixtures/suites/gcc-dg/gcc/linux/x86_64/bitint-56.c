/* PR tree-optimization/112941 */
/* { dg-do compile { target bitint } } */
/* { dg-options "-std=c23 -O2" } */

#if __BITINT_MAXWIDTH__ >= 4096
void
f1 (_BitInt(4096) *p, int r, _BitInt(115) s, _BitInt(128) t, _BitInt(231) u)
{
  p[0] *= (unsigned _BitInt(2048)) r;
  p[1] *= (unsigned _BitInt(2048)) s;
  p[2] *= (unsigned _BitInt(2048)) t;
  p[3] *= (unsigned _BitInt(2048)) u;
}

void
f2 (_BitInt(4094) *p, int r, _BitInt(115) s, _BitInt(128) t, _BitInt(231) u)
{
  p[0] /= (unsigned _BitInt(2048)) r;
  p[1] /= (unsigned _BitInt(2048)) s;
  p[2] /= (unsigned _BitInt(2048)) t;
  p[3] /= (unsigned _BitInt(2048)) u;
}

void
f3 (_BitInt(4096) *p, int r, _BitInt(115) s, _BitInt(128) t, _BitInt(231) u)
{
  p[0] *= (unsigned _BitInt(2110)) r;
  p[1] *= (unsigned _BitInt(2110)) s;
  p[2] *= (unsigned _BitInt(2110)) t;
  p[3] *= (unsigned _BitInt(2110)) u;
}

void
f4 (_BitInt(4094) *p, int r, _BitInt(115) s, _BitInt(128) t, _BitInt(231) u)
{
  p[0] /= (unsigned _BitInt(2110)) r;
  p[1] /= (unsigned _BitInt(2110)) s;
  p[2] /= (unsigned _BitInt(2110)) t;
  p[3] /= (unsigned _BitInt(2110)) u;
}

void
f5 (unsigned _BitInt(4096) *p, int r, _BitInt(115) s, _BitInt(128) t, _BitInt(231) u)
{
  p[0] *= (unsigned _BitInt(2048)) r;
  p[1] *= (unsigned _BitInt(2048)) s;
  p[2] *= (unsigned _BitInt(2048)) t;
  p[3] *= (unsigned _BitInt(2048)) u;
}

void
f6 (unsigned _BitInt(4094) *p, int r, _BitInt(115) s, _BitInt(128) t, _BitInt(231) u)
{
  p[0] /= (unsigned _BitInt(2048)) r;
  p[1] /= (unsigned _BitInt(2048)) s;
  p[2] /= (unsigned _BitInt(2048)) t;
  p[3] /= (unsigned _BitInt(2048)) u;
}

void
f7 (unsigned _BitInt(4096) *p, int r, _BitInt(115) s, _BitInt(128) t, _BitInt(231) u)
{
  p[0] *= (unsigned _BitInt(2110)) r;
  p[1] *= (unsigned _BitInt(2110)) s;
  p[2] *= (unsigned _BitInt(2110)) t;
  p[3] *= (unsigned _BitInt(2110)) u;
}

void
f8 (unsigned _BitInt(4094) *p, int r, _BitInt(115) s, _BitInt(128) t, _BitInt(231) u)
{
  p[0] /= (unsigned _BitInt(2110)) r;
  p[1] /= (unsigned _BitInt(2110)) s;
  p[2] /= (unsigned _BitInt(2110)) t;
  p[3] /= (unsigned _BitInt(2110)) u;
}

#if __SIZEOF_INT128__
void
f9 (_BitInt(4096) *p, __int128 r)
{
  p[0] *= (unsigned _BitInt(2048)) r;
}

void
f10 (_BitInt(4094) *p, __int128 r)
{
  p[0] /= (unsigned _BitInt(2048)) r;
}

void
f11 (_BitInt(4096) *p, __int128 r)
{
  p[0] *= (unsigned _BitInt(2110)) r;
}

void
f12 (_BitInt(4094) *p, __int128 r)
{
  p[0] /= (unsigned _BitInt(2110)) r;
}

void
f13 (unsigned _BitInt(4096) *p, __int128 r)
{
  p[0] *= (unsigned _BitInt(2048)) r;
}

void
f14 (unsigned _BitInt(4094) *p, __int128 r)
{
  p[0] /= (unsigned _BitInt(2048)) r;
}

void
f15 (unsigned _BitInt(4096) *p, __int128 r)
{
  p[0] *= (unsigned _BitInt(2110)) r;
}

void
f16 (unsigned _BitInt(4094) *p, __int128 r)
{
  p[0] /= (unsigned _BitInt(2110)) r;
}
#endif
#else
int i;
#endif

// SLATE-FILECHECK-STD DEFAULT c23
// SLATE-FILECHECK-DEFINES DEFAULT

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
// DEFAULT-NEXT:     fn %[[VALUE_f1:[0-9]+]] @f1(%[[VALUE_p:[0-9]+]] p: ptr<i4096b>, %[[VALUE_r:[0-9]+]] r: i32, %[[VALUE_s:[0-9]+]] s: i115b, %[[VALUE_t:[0-9]+]] t: i128b, %[[VALUE_u:[0-9]+]] u: i231b) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<i4096b, result=new>(deref(ptr_offset<ptr<i4096b>, subtract=false, element=i4096b, overflow=ub>(read<ptr<i4096b>>(%[[VALUE_p]]), const<i32>(0))), mul<i4096b, overflow=ub>(old<i4096b>, reinterpret<i4096b, reason=usual_arith, fits=unknown>(widen<u4096b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i32>(%[[VALUE_r]])))))));
// DEFAULT-NEXT:         update<i4096b, result=new>(deref(ptr_offset<ptr<i4096b>, subtract=false, element=i4096b, overflow=ub>(read<ptr<i4096b>>(%[[VALUE_p]]), const<i32>(1))), mul<i4096b, overflow=ub>(old<i4096b>, reinterpret<i4096b, reason=usual_arith, fits=unknown>(widen<u4096b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i115b>(%[[VALUE_s]])))))));
// DEFAULT-NEXT:         update<i4096b, result=new>(deref(ptr_offset<ptr<i4096b>, subtract=false, element=i4096b, overflow=ub>(read<ptr<i4096b>>(%[[VALUE_p]]), const<i32>(2))), mul<i4096b, overflow=ub>(old<i4096b>, reinterpret<i4096b, reason=usual_arith, fits=unknown>(widen<u4096b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i128b>(%[[VALUE_t]])))))));
// DEFAULT-NEXT:         update<i4096b, result=new>(deref(ptr_offset<ptr<i4096b>, subtract=false, element=i4096b, overflow=ub>(read<ptr<i4096b>>(%[[VALUE_p]]), const<i32>(3))), mul<i4096b, overflow=ub>(old<i4096b>, reinterpret<i4096b, reason=usual_arith, fits=unknown>(widen<u4096b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i231b>(%[[VALUE_u]])))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f2:[0-9]+]] @f2(%[[VALUE_p_2:[0-9]+]] p: ptr<i4094b>, %[[VALUE_r_2:[0-9]+]] r: i32, %[[VALUE_s_2:[0-9]+]] s: i115b, %[[VALUE_t_2:[0-9]+]] t: i128b, %[[VALUE_u_2:[0-9]+]] u: i231b) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<i4094b, result=new>(deref(ptr_offset<ptr<i4094b>, subtract=false, element=i4094b, overflow=ub>(read<ptr<i4094b>>(%[[VALUE_p_2]]), const<i32>(0))), div<i4094b, by_zero=ub, min_by_neg_one=ub>(old<i4094b>, reinterpret<i4094b, reason=usual_arith, fits=unknown>(widen<u4094b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i32>(%[[VALUE_r_2]])))))));
// DEFAULT-NEXT:         update<i4094b, result=new>(deref(ptr_offset<ptr<i4094b>, subtract=false, element=i4094b, overflow=ub>(read<ptr<i4094b>>(%[[VALUE_p_2]]), const<i32>(1))), div<i4094b, by_zero=ub, min_by_neg_one=ub>(old<i4094b>, reinterpret<i4094b, reason=usual_arith, fits=unknown>(widen<u4094b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i115b>(%[[VALUE_s_2]])))))));
// DEFAULT-NEXT:         update<i4094b, result=new>(deref(ptr_offset<ptr<i4094b>, subtract=false, element=i4094b, overflow=ub>(read<ptr<i4094b>>(%[[VALUE_p_2]]), const<i32>(2))), div<i4094b, by_zero=ub, min_by_neg_one=ub>(old<i4094b>, reinterpret<i4094b, reason=usual_arith, fits=unknown>(widen<u4094b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i128b>(%[[VALUE_t_2]])))))));
// DEFAULT-NEXT:         update<i4094b, result=new>(deref(ptr_offset<ptr<i4094b>, subtract=false, element=i4094b, overflow=ub>(read<ptr<i4094b>>(%[[VALUE_p_2]]), const<i32>(3))), div<i4094b, by_zero=ub, min_by_neg_one=ub>(old<i4094b>, reinterpret<i4094b, reason=usual_arith, fits=unknown>(widen<u4094b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i231b>(%[[VALUE_u_2]])))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f3:[0-9]+]] @f3(%[[VALUE_p_3:[0-9]+]] p: ptr<i4096b>, %[[VALUE_r_3:[0-9]+]] r: i32, %[[VALUE_s_3:[0-9]+]] s: i115b, %[[VALUE_t_3:[0-9]+]] t: i128b, %[[VALUE_u_3:[0-9]+]] u: i231b) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<i4096b, result=new>(deref(ptr_offset<ptr<i4096b>, subtract=false, element=i4096b, overflow=ub>(read<ptr<i4096b>>(%[[VALUE_p_3]]), const<i32>(0))), mul<i4096b, overflow=ub>(old<i4096b>, reinterpret<i4096b, reason=usual_arith, fits=unknown>(widen<u4096b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i32>(%[[VALUE_r_3]])))))));
// DEFAULT-NEXT:         update<i4096b, result=new>(deref(ptr_offset<ptr<i4096b>, subtract=false, element=i4096b, overflow=ub>(read<ptr<i4096b>>(%[[VALUE_p_3]]), const<i32>(1))), mul<i4096b, overflow=ub>(old<i4096b>, reinterpret<i4096b, reason=usual_arith, fits=unknown>(widen<u4096b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i115b>(%[[VALUE_s_3]])))))));
// DEFAULT-NEXT:         update<i4096b, result=new>(deref(ptr_offset<ptr<i4096b>, subtract=false, element=i4096b, overflow=ub>(read<ptr<i4096b>>(%[[VALUE_p_3]]), const<i32>(2))), mul<i4096b, overflow=ub>(old<i4096b>, reinterpret<i4096b, reason=usual_arith, fits=unknown>(widen<u4096b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i128b>(%[[VALUE_t_3]])))))));
// DEFAULT-NEXT:         update<i4096b, result=new>(deref(ptr_offset<ptr<i4096b>, subtract=false, element=i4096b, overflow=ub>(read<ptr<i4096b>>(%[[VALUE_p_3]]), const<i32>(3))), mul<i4096b, overflow=ub>(old<i4096b>, reinterpret<i4096b, reason=usual_arith, fits=unknown>(widen<u4096b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i231b>(%[[VALUE_u_3]])))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f4:[0-9]+]] @f4(%[[VALUE_p_4:[0-9]+]] p: ptr<i4094b>, %[[VALUE_r_4:[0-9]+]] r: i32, %[[VALUE_s_4:[0-9]+]] s: i115b, %[[VALUE_t_4:[0-9]+]] t: i128b, %[[VALUE_u_4:[0-9]+]] u: i231b) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<i4094b, result=new>(deref(ptr_offset<ptr<i4094b>, subtract=false, element=i4094b, overflow=ub>(read<ptr<i4094b>>(%[[VALUE_p_4]]), const<i32>(0))), div<i4094b, by_zero=ub, min_by_neg_one=ub>(old<i4094b>, reinterpret<i4094b, reason=usual_arith, fits=unknown>(widen<u4094b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i32>(%[[VALUE_r_4]])))))));
// DEFAULT-NEXT:         update<i4094b, result=new>(deref(ptr_offset<ptr<i4094b>, subtract=false, element=i4094b, overflow=ub>(read<ptr<i4094b>>(%[[VALUE_p_4]]), const<i32>(1))), div<i4094b, by_zero=ub, min_by_neg_one=ub>(old<i4094b>, reinterpret<i4094b, reason=usual_arith, fits=unknown>(widen<u4094b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i115b>(%[[VALUE_s_4]])))))));
// DEFAULT-NEXT:         update<i4094b, result=new>(deref(ptr_offset<ptr<i4094b>, subtract=false, element=i4094b, overflow=ub>(read<ptr<i4094b>>(%[[VALUE_p_4]]), const<i32>(2))), div<i4094b, by_zero=ub, min_by_neg_one=ub>(old<i4094b>, reinterpret<i4094b, reason=usual_arith, fits=unknown>(widen<u4094b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i128b>(%[[VALUE_t_4]])))))));
// DEFAULT-NEXT:         update<i4094b, result=new>(deref(ptr_offset<ptr<i4094b>, subtract=false, element=i4094b, overflow=ub>(read<ptr<i4094b>>(%[[VALUE_p_4]]), const<i32>(3))), div<i4094b, by_zero=ub, min_by_neg_one=ub>(old<i4094b>, reinterpret<i4094b, reason=usual_arith, fits=unknown>(widen<u4094b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i231b>(%[[VALUE_u_4]])))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f5:[0-9]+]] @f5(%[[VALUE_p_5:[0-9]+]] p: ptr<u4096b>, %[[VALUE_r_5:[0-9]+]] r: i32, %[[VALUE_s_5:[0-9]+]] s: i115b, %[[VALUE_t_5:[0-9]+]] t: i128b, %[[VALUE_u_5:[0-9]+]] u: i231b) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u4096b, result=new>(deref(ptr_offset<ptr<u4096b>, subtract=false, element=u4096b, overflow=ub>(read<ptr<u4096b>>(%[[VALUE_p_5]]), const<i32>(0))), mul<u4096b, overflow=wrap>(old<u4096b>, widen<u4096b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i32>(%[[VALUE_r_5]]))))));
// DEFAULT-NEXT:         update<u4096b, result=new>(deref(ptr_offset<ptr<u4096b>, subtract=false, element=u4096b, overflow=ub>(read<ptr<u4096b>>(%[[VALUE_p_5]]), const<i32>(1))), mul<u4096b, overflow=wrap>(old<u4096b>, widen<u4096b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i115b>(%[[VALUE_s_5]]))))));
// DEFAULT-NEXT:         update<u4096b, result=new>(deref(ptr_offset<ptr<u4096b>, subtract=false, element=u4096b, overflow=ub>(read<ptr<u4096b>>(%[[VALUE_p_5]]), const<i32>(2))), mul<u4096b, overflow=wrap>(old<u4096b>, widen<u4096b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i128b>(%[[VALUE_t_5]]))))));
// DEFAULT-NEXT:         update<u4096b, result=new>(deref(ptr_offset<ptr<u4096b>, subtract=false, element=u4096b, overflow=ub>(read<ptr<u4096b>>(%[[VALUE_p_5]]), const<i32>(3))), mul<u4096b, overflow=wrap>(old<u4096b>, widen<u4096b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i231b>(%[[VALUE_u_5]]))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f6:[0-9]+]] @f6(%[[VALUE_p_6:[0-9]+]] p: ptr<u4094b>, %[[VALUE_r_6:[0-9]+]] r: i32, %[[VALUE_s_6:[0-9]+]] s: i115b, %[[VALUE_t_6:[0-9]+]] t: i128b, %[[VALUE_u_6:[0-9]+]] u: i231b) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u4094b, result=new>(deref(ptr_offset<ptr<u4094b>, subtract=false, element=u4094b, overflow=ub>(read<ptr<u4094b>>(%[[VALUE_p_6]]), const<i32>(0))), div<u4094b, by_zero=ub>(old<u4094b>, widen<u4094b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i32>(%[[VALUE_r_6]]))))));
// DEFAULT-NEXT:         update<u4094b, result=new>(deref(ptr_offset<ptr<u4094b>, subtract=false, element=u4094b, overflow=ub>(read<ptr<u4094b>>(%[[VALUE_p_6]]), const<i32>(1))), div<u4094b, by_zero=ub>(old<u4094b>, widen<u4094b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i115b>(%[[VALUE_s_6]]))))));
// DEFAULT-NEXT:         update<u4094b, result=new>(deref(ptr_offset<ptr<u4094b>, subtract=false, element=u4094b, overflow=ub>(read<ptr<u4094b>>(%[[VALUE_p_6]]), const<i32>(2))), div<u4094b, by_zero=ub>(old<u4094b>, widen<u4094b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i128b>(%[[VALUE_t_6]]))))));
// DEFAULT-NEXT:         update<u4094b, result=new>(deref(ptr_offset<ptr<u4094b>, subtract=false, element=u4094b, overflow=ub>(read<ptr<u4094b>>(%[[VALUE_p_6]]), const<i32>(3))), div<u4094b, by_zero=ub>(old<u4094b>, widen<u4094b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i231b>(%[[VALUE_u_6]]))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f7:[0-9]+]] @f7(%[[VALUE_p_7:[0-9]+]] p: ptr<u4096b>, %[[VALUE_r_7:[0-9]+]] r: i32, %[[VALUE_s_7:[0-9]+]] s: i115b, %[[VALUE_t_7:[0-9]+]] t: i128b, %[[VALUE_u_7:[0-9]+]] u: i231b) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u4096b, result=new>(deref(ptr_offset<ptr<u4096b>, subtract=false, element=u4096b, overflow=ub>(read<ptr<u4096b>>(%[[VALUE_p_7]]), const<i32>(0))), mul<u4096b, overflow=wrap>(old<u4096b>, widen<u4096b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i32>(%[[VALUE_r_7]]))))));
// DEFAULT-NEXT:         update<u4096b, result=new>(deref(ptr_offset<ptr<u4096b>, subtract=false, element=u4096b, overflow=ub>(read<ptr<u4096b>>(%[[VALUE_p_7]]), const<i32>(1))), mul<u4096b, overflow=wrap>(old<u4096b>, widen<u4096b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i115b>(%[[VALUE_s_7]]))))));
// DEFAULT-NEXT:         update<u4096b, result=new>(deref(ptr_offset<ptr<u4096b>, subtract=false, element=u4096b, overflow=ub>(read<ptr<u4096b>>(%[[VALUE_p_7]]), const<i32>(2))), mul<u4096b, overflow=wrap>(old<u4096b>, widen<u4096b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i128b>(%[[VALUE_t_7]]))))));
// DEFAULT-NEXT:         update<u4096b, result=new>(deref(ptr_offset<ptr<u4096b>, subtract=false, element=u4096b, overflow=ub>(read<ptr<u4096b>>(%[[VALUE_p_7]]), const<i32>(3))), mul<u4096b, overflow=wrap>(old<u4096b>, widen<u4096b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i231b>(%[[VALUE_u_7]]))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f8:[0-9]+]] @f8(%[[VALUE_p_8:[0-9]+]] p: ptr<u4094b>, %[[VALUE_r_8:[0-9]+]] r: i32, %[[VALUE_s_8:[0-9]+]] s: i115b, %[[VALUE_t_8:[0-9]+]] t: i128b, %[[VALUE_u_8:[0-9]+]] u: i231b) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u4094b, result=new>(deref(ptr_offset<ptr<u4094b>, subtract=false, element=u4094b, overflow=ub>(read<ptr<u4094b>>(%[[VALUE_p_8]]), const<i32>(0))), div<u4094b, by_zero=ub>(old<u4094b>, widen<u4094b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i32>(%[[VALUE_r_8]]))))));
// DEFAULT-NEXT:         update<u4094b, result=new>(deref(ptr_offset<ptr<u4094b>, subtract=false, element=u4094b, overflow=ub>(read<ptr<u4094b>>(%[[VALUE_p_8]]), const<i32>(1))), div<u4094b, by_zero=ub>(old<u4094b>, widen<u4094b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i115b>(%[[VALUE_s_8]]))))));
// DEFAULT-NEXT:         update<u4094b, result=new>(deref(ptr_offset<ptr<u4094b>, subtract=false, element=u4094b, overflow=ub>(read<ptr<u4094b>>(%[[VALUE_p_8]]), const<i32>(2))), div<u4094b, by_zero=ub>(old<u4094b>, widen<u4094b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i128b>(%[[VALUE_t_8]]))))));
// DEFAULT-NEXT:         update<u4094b, result=new>(deref(ptr_offset<ptr<u4094b>, subtract=false, element=u4094b, overflow=ub>(read<ptr<u4094b>>(%[[VALUE_p_8]]), const<i32>(3))), div<u4094b, by_zero=ub>(old<u4094b>, widen<u4094b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i231b>(%[[VALUE_u_8]]))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f9:[0-9]+]] @f9(%[[VALUE_p_9:[0-9]+]] p: ptr<i4096b>, %[[VALUE_r_9:[0-9]+]] r: i128) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<i4096b, result=new>(deref(ptr_offset<ptr<i4096b>, subtract=false, element=i4096b, overflow=ub>(read<ptr<i4096b>>(%[[VALUE_p_9]]), const<i32>(0))), mul<i4096b, overflow=ub>(old<i4096b>, reinterpret<i4096b, reason=usual_arith, fits=unknown>(widen<u4096b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i128>(%[[VALUE_r_9]])))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f10:[0-9]+]] @f10(%[[VALUE_p_10:[0-9]+]] p: ptr<i4094b>, %[[VALUE_r_10:[0-9]+]] r: i128) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<i4094b, result=new>(deref(ptr_offset<ptr<i4094b>, subtract=false, element=i4094b, overflow=ub>(read<ptr<i4094b>>(%[[VALUE_p_10]]), const<i32>(0))), div<i4094b, by_zero=ub, min_by_neg_one=ub>(old<i4094b>, reinterpret<i4094b, reason=usual_arith, fits=unknown>(widen<u4094b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i128>(%[[VALUE_r_10]])))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f11:[0-9]+]] @f11(%[[VALUE_p_11:[0-9]+]] p: ptr<i4096b>, %[[VALUE_r_11:[0-9]+]] r: i128) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<i4096b, result=new>(deref(ptr_offset<ptr<i4096b>, subtract=false, element=i4096b, overflow=ub>(read<ptr<i4096b>>(%[[VALUE_p_11]]), const<i32>(0))), mul<i4096b, overflow=ub>(old<i4096b>, reinterpret<i4096b, reason=usual_arith, fits=unknown>(widen<u4096b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i128>(%[[VALUE_r_11]])))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f12:[0-9]+]] @f12(%[[VALUE_p_12:[0-9]+]] p: ptr<i4094b>, %[[VALUE_r_12:[0-9]+]] r: i128) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<i4094b, result=new>(deref(ptr_offset<ptr<i4094b>, subtract=false, element=i4094b, overflow=ub>(read<ptr<i4094b>>(%[[VALUE_p_12]]), const<i32>(0))), div<i4094b, by_zero=ub, min_by_neg_one=ub>(old<i4094b>, reinterpret<i4094b, reason=usual_arith, fits=unknown>(widen<u4094b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i128>(%[[VALUE_r_12]])))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f13:[0-9]+]] @f13(%[[VALUE_p_13:[0-9]+]] p: ptr<u4096b>, %[[VALUE_r_13:[0-9]+]] r: i128) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u4096b, result=new>(deref(ptr_offset<ptr<u4096b>, subtract=false, element=u4096b, overflow=ub>(read<ptr<u4096b>>(%[[VALUE_p_13]]), const<i32>(0))), mul<u4096b, overflow=wrap>(old<u4096b>, widen<u4096b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i128>(%[[VALUE_r_13]]))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f14:[0-9]+]] @f14(%[[VALUE_p_14:[0-9]+]] p: ptr<u4094b>, %[[VALUE_r_14:[0-9]+]] r: i128) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u4094b, result=new>(deref(ptr_offset<ptr<u4094b>, subtract=false, element=u4094b, overflow=ub>(read<ptr<u4094b>>(%[[VALUE_p_14]]), const<i32>(0))), div<u4094b, by_zero=ub>(old<u4094b>, widen<u4094b, reason=usual_arith>(reinterpret<u2048b, reason=explicit, fits=unknown>(widen<i2048b, reason=explicit>(read<i128>(%[[VALUE_r_14]]))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f15:[0-9]+]] @f15(%[[VALUE_p_15:[0-9]+]] p: ptr<u4096b>, %[[VALUE_r_15:[0-9]+]] r: i128) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u4096b, result=new>(deref(ptr_offset<ptr<u4096b>, subtract=false, element=u4096b, overflow=ub>(read<ptr<u4096b>>(%[[VALUE_p_15]]), const<i32>(0))), mul<u4096b, overflow=wrap>(old<u4096b>, widen<u4096b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i128>(%[[VALUE_r_15]]))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f16:[0-9]+]] @f16(%[[VALUE_p_16:[0-9]+]] p: ptr<u4094b>, %[[VALUE_r_16:[0-9]+]] r: i128) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         update<u4094b, result=new>(deref(ptr_offset<ptr<u4094b>, subtract=false, element=u4094b, overflow=ub>(read<ptr<u4094b>>(%[[VALUE_p_16]]), const<i32>(0))), div<u4094b, by_zero=ub>(old<u4094b>, widen<u4094b, reason=usual_arith>(reinterpret<u2110b, reason=explicit, fits=unknown>(widen<i2110b, reason=explicit>(read<i128>(%[[VALUE_r_16]]))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
