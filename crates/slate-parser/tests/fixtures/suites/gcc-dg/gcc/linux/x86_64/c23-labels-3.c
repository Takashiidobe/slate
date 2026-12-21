/* Tests for labels before declarations and at ends of compound statements
 * in combination with attributes. */
/* { dg-do compile } */
/* { dg-options "-std=c23 -Wall" } */

int f(void) 
{ 
	goto b;
	a: int i = 0;
	aa: __attribute__((unused)) int u = 0; int v = 0;	/* { dg-warning "GNU-style attribute between label and declaration appertains to the label" } */
           goto c;
	{ c: }
	b: goto a;
	return i + u + v;
        d: __attribute__((unused)) (void)0;
        e: __attribute__((unused))
}

int g(void) 
{ 
	goto b;
	a: int i = 0;
	[[maybe_unused]] aa: int u = 0; int v = 0;
           goto c;
	{ c: }
	b: goto a;
	return i + u + v;
        [[maybe_unused]] d: (void)0;
        [[maybe_unused]] e:
}

void h(void)
{
	[[maybe_unused]] a: [[maybe_unused]] b: [[maybe_unused]] int x;

	if (1)
		[[maybe_unused]] c: [[maybe_unused]] d: (void)0;
}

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
// DEFAULT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         goto %[[VALUE_b:[0-9]+]];
// DEFAULT-NEXT:         label %[[VALUE_a:[0-9]+]] a:
// DEFAULT-NEXT:             let %[[VALUE_i:[0-9]+]] i: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         label %[[VALUE_aa:[0-9]+]] aa:
// DEFAULT-NEXT:             let %[[VALUE_u:[0-9]+]] u: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_v:[0-9]+]] v: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         goto %[[VALUE_c:[0-9]+]];
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             label %[[VALUE_c]] c:
// DEFAULT-NEXT:                 ;
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         label %[[VALUE_b]] b:
// DEFAULT-NEXT:             goto %[[VALUE_a]];
// DEFAULT-NEXT:         return add<i32, overflow=ub>(add<i32, overflow=ub>(read<i32>(%[[VALUE_i]]), read<i32>(%[[VALUE_u]])), read<i32>(%[[VALUE_v]]));
// DEFAULT-NEXT:         label %[[VALUE_d:[0-9]+]] d:
// DEFAULT-NEXT:             const<i32>(0);
// DEFAULT-NEXT:         label %[[VALUE_e:[0-9]+]] e:
// DEFAULT-NEXT:             ;
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_g:[0-9]+]] @g() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         goto %[[VALUE_b_2:[0-9]+]];
// DEFAULT-NEXT:         label %[[VALUE_a_2:[0-9]+]] a:
// DEFAULT-NEXT:             let %[[VALUE_i_2:[0-9]+]] i: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         label %[[VALUE_aa_2:[0-9]+]] aa:
// DEFAULT-NEXT:             let %[[VALUE_u_2:[0-9]+]] u: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         let %[[VALUE_v_2:[0-9]+]] v: i32 [storage=automatic] = const<i32>(0);
// DEFAULT-NEXT:         goto %[[VALUE_c_2:[0-9]+]];
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             label %[[VALUE_c_2]] c:
// DEFAULT-NEXT:                 ;
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         label %[[VALUE_b_2]] b:
// DEFAULT-NEXT:             goto %[[VALUE_a_2]];
// DEFAULT-NEXT:         return add<i32, overflow=ub>(add<i32, overflow=ub>(read<i32>(%[[VALUE_i_2]]), read<i32>(%[[VALUE_u_2]])), read<i32>(%[[VALUE_v_2]]));
// DEFAULT-NEXT:         label %[[VALUE_d_2:[0-9]+]] d:
// DEFAULT-NEXT:             const<i32>(0);
// DEFAULT-NEXT:         label %[[VALUE_e_2:[0-9]+]] e:
// DEFAULT-NEXT:             ;
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_h:[0-9]+]] @h() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         label %[[VALUE_a_3:[0-9]+]] a:
// DEFAULT-NEXT:             label %[[VALUE_b_3:[0-9]+]] b:
// DEFAULT-NEXT:                 let %[[VALUE_x:[0-9]+]] x: i32 [storage=automatic];
// DEFAULT-NEXT:         if ne<i32>(const<i32>(1), const<i32>(0)) [folded=true]
// DEFAULT-NEXT:             label %[[VALUE_c_3:[0-9]+]] c:
// DEFAULT-NEXT:                 label %[[VALUE_d_3:[0-9]+]] d:
// DEFAULT-NEXT:                     const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
