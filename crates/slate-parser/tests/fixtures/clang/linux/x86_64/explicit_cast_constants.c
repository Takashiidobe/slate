// SLATE-FILECHECK-ARGS --dump-ir --compact-ir -std=gnu11
// SLATE-FILECHECK-DEFINES IR

enum E { A = -1, B = 2 };
_Static_assert((unsigned char)(signed char)-1 == 255, "narrow");
_Static_assert((int)(enum E)B == 2, "enum");
_Static_assert((_Bool)(unsigned char)256 == 0, "bool");
_Static_assert((int)(float)16777217 == 16777216, "float");
_Static_assert((unsigned long)(int *)(unsigned char)256 == 0, "null");
_Static_assert((int)((unsigned char)257 ?: -1) == 1, "shared");

union U { int i; int *p; };
enum {
    INT_MEMBER = __builtin_constant_p((union U)1),
    POINTER_MEMBER = __builtin_constant_p((union U)(int *)0),
};
union U global = (union U)1;
_Static_assert(!INT_MEMBER && !POINTER_MEMBER, "union values");
_Static_assert(!__builtin_constant_p(((union U)1)), "wrapped");
_Static_assert(!__builtin_constant_p((void)42), "void");

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "x86_64-unknown-linux-gnu" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=8, align=8];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f80;
// IR-NEXT:         storage bool [size=1, align=1];
// IR-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NEXT:         storage i64, u64 [size=8, align=8];
// IR-NEXT:         storage i128, u128 [size=16, align=16];
// IR-NEXT:         storage bf16 [size=2, align=2];
// IR-NEXT:         storage f16 [size=2, align=2];
// IR-NEXT:         storage f32 [size=4, align=4];
// IR-NEXT:         storage f64 [size=8, align=8];
// IR-NEXT:         storage f80 [size=16, align=16];
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     type @type[[TYPE_E:[0-9]+]] E = enum : i32 {
// IR-NEXT:         %[[VALUE_A:[0-9]+]] A = const<i32>(-1);
// IR-NEXT:         %[[VALUE_B:[0-9]+]] B = const<i32>(2);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT:     type @type[[TYPE_U:[0-9]+]] U = union {
// IR-NEXT:         field0 i: i32;
// IR-NEXT:         field1 p: ptr<i32>;
// IR-NEXT:     } [size=8, align=8, offsets=[0, 0]];
// IR-NEXT:     type @type[[TYPE0:[0-9]+]] = enum : u32 {
// IR-NEXT:         %[[VALUE_INT_MEMBER:[0-9]+]] INT_MEMBER = const<i32>(0);
// IR-NEXT:         %[[VALUE_POINTER_MEMBER:[0-9]+]] POINTER_MEMBER = const<i32>(0);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT:     global %[[VALUE_global:[0-9]+]] global: @type[[TYPE_U]] [storage=static] = copy<@type[[TYPE_U]], reason=assign>(aggregate<@type[[TYPE_U]], zero_fill=false>(field0 = const<i32>(1))) [linkage=external];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
