/* { dg-do run } */
/* { dg-require-effective-target lto } */
/* { dg-options "-O2 -flto" } */

typedef int *A;

void* foo(void* a, void *b, void *c, void *d)
{
	*(A**)a = c;

	typedef enum E *B;
	enum E { E1 = -1, E2 = 0, E3 = 1, MAX = __INT_MAX__ };
	{
		*(B**)b = d;
	}

	return *(A**)a;
}

int main()
{
	A *a, b, c;
	if (&c != (A*)foo(&a, &a, &b, &c))
		__builtin_abort();
}



// SLATE-FILECHECK-STD DEFAULT gnu23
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
// DEFAULT-NEXT:     type @type[[TYPE_A:[0-9]+]] A = ptr<i32>;
// DEFAULT-NEXT:     type @type[[TYPE_E:[0-9]+]] E = enum : i32 {
// DEFAULT-NEXT:         %[[VALUE_E1:[0-9]+]] E1 = const<i32>(-1);
// DEFAULT-NEXT:         %[[VALUE_E2:[0-9]+]] E2 = const<i32>(0);
// DEFAULT-NEXT:         %[[VALUE_E3:[0-9]+]] E3 = const<i32>(1);
// DEFAULT-NEXT:         %[[VALUE_MAX:[0-9]+]] MAX = const<i32>(2147483647);
// DEFAULT-NEXT:     } [size=4, align=4];
// DEFAULT-NEXT:     type @type[[TYPE_B:[0-9]+]] B = ptr<@type[[TYPE_E]]>;
// DEFAULT-NEXT:     fn %[[VALUE_foo:[0-9]+]] @foo(%[[VALUE_a:[0-9]+]] a: ptr<void>, %[[VALUE_b:[0-9]+]] b: ptr<void>, %[[VALUE_c:[0-9]+]] c: ptr<void>, %[[VALUE_d:[0-9]+]] d: ptr<void>) -> ptr<void> [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         write<ptr<ptr<i32>>>(deref(pointer_cast<ptr<ptr<ptr<i32>>>, reason=explicit>(read<ptr<void>>(%[[VALUE_a]]))), pointer_cast<ptr<ptr<i32>>, reason=assign>(read<ptr<void>>(%[[VALUE_c]])) [c="A *"]) [c="A *"];
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             write<ptr<ptr<@type[[TYPE_E]]>>>(deref(pointer_cast<ptr<ptr<ptr<@type[[TYPE_E]]>>>, reason=explicit>(read<ptr<void>>(%[[VALUE_b]]))), pointer_cast<ptr<ptr<@type[[TYPE_E]]>>, reason=assign>(read<ptr<void>>(%[[VALUE_d]])) [c="B *"]) [c="B *"];
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return pointer_cast<ptr<void>, reason=return>(read<ptr<ptr<i32>>>(deref(pointer_cast<ptr<ptr<ptr<i32>>>, reason=explicit>(read<ptr<void>>(%[[VALUE_a]])))) [c="A *"]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_abort:[0-9]+]] @__builtin_abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_a_2:[0-9]+]] a: ptr<ptr<i32>> [storage=automatic] [c="A *"];
// DEFAULT-NEXT:         let %[[VALUE_b_2:[0-9]+]] b: ptr<i32> [storage=automatic] [c="A"];
// DEFAULT-NEXT:         let %[[VALUE_c_2:[0-9]+]] c: ptr<i32> [storage=automatic] [c="A"];
// DEFAULT-NEXT:         if ne<ptr<ptr<i32>>>(addr_of<ptr<ptr<i32>>>(%[[VALUE_c_2]]) [c="A *"], pointer_cast<ptr<ptr<i32>>, reason=explicit>(call<ptr<void>, signature=fn(ptr<void>, ptr<void>, ptr<void>, ptr<void>) -> ptr<void>>(%[[VALUE_foo]], pointer_cast<ptr<void>, reason=arg>(addr_of<ptr<ptr<ptr<i32>>>>(%[[VALUE_a_2]]) [c="A **"]), pointer_cast<ptr<void>, reason=arg>(addr_of<ptr<ptr<ptr<i32>>>>(%[[VALUE_a_2]]) [c="A **"]), pointer_cast<ptr<void>, reason=arg>(addr_of<ptr<ptr<i32>>>(%[[VALUE_b_2]]) [c="A *"]), pointer_cast<ptr<void>, reason=arg>(addr_of<ptr<ptr<i32>>>(%[[VALUE_c_2]]) [c="A *"]))) [c="A *"])
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE___builtin_abort]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
