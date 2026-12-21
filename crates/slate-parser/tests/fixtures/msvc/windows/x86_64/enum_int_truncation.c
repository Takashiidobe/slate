// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir /std:c17

enum Wide { WIDE = 17077966095238714961ull };
_Static_assert(sizeof(WIDE) == 4, "enumerators are int");
_Static_assert(WIDE == 1088312913, "wide values truncate");
_Static_assert(sizeof(enum Wide) == 4 && __alignof(enum Wide) == 4, "the enum is int");

enum Positive { POSITIVE = 2147483647 };
_Static_assert((enum Positive)0 - 1 < 0, "the underlying type is signed");

enum Unsigned { ALL_ONES = 0xFFFFFFFFu, AFTER };
_Static_assert(ALL_ONES == -1 && AFTER == 0, "unsigned values wrap");

enum Next { MAX = 0x7FFFFFFF, WRAPPED };
_Static_assert(WRAPPED == -2147483647 - 1, "the implicit successor wraps");

enum Early { HIGH = 0x100000000ll, LOW = HIGH + 1 };
_Static_assert(LOW == 1, "later initializers see the truncated value");

int wide(void) { return WIDE; }
long long after(void) { return (enum Positive)-1; }

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "x86_64-pc-windows-msvc" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=8, align=8];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f64;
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
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = lock_prefix;
// IR-NEXT:     type @type[[TYPE_Wide:[0-9]+]] Wide = enum : i32 {
// IR-NEXT:         %[[VALUE_WIDE:[0-9]+]] WIDE = const<i32>(1088312913);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT:     type @type[[TYPE_Positive:[0-9]+]] Positive = enum : i32 {
// IR-NEXT:         %[[VALUE_POSITIVE:[0-9]+]] POSITIVE = const<i32>(2147483647);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT:     type @type[[TYPE_Unsigned:[0-9]+]] Unsigned = enum : i32 {
// IR-NEXT:         %[[VALUE_ALL_ONES:[0-9]+]] ALL_ONES = const<i32>(-1);
// IR-NEXT:         %[[VALUE_AFTER:[0-9]+]] AFTER = const<i32>(0);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT:     type @type[[TYPE_Next:[0-9]+]] Next = enum : i32 {
// IR-NEXT:         %[[VALUE_MAX:[0-9]+]] MAX = const<i32>(2147483647);
// IR-NEXT:         %[[VALUE_WRAPPED:[0-9]+]] WRAPPED = const<i32>(-2147483648);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT:     type @type[[TYPE_Early:[0-9]+]] Early = enum : i32 {
// IR-NEXT:         %[[VALUE_HIGH:[0-9]+]] HIGH = const<i32>(0);
// IR-NEXT:         %[[VALUE_LOW:[0-9]+]] LOW = const<i32>(1);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT:     fn %[[VALUE_wide:[0-9]+]] @wide() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return const<i32>(1088312913);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_after:[0-9]+]] @after() -> i64 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return widen<i64, reason=return>(enum_to_int<i32, reason=promotion>(int_to_enum<@type[[TYPE_Positive]], reason=explicit>(neg<i32, overflow=ub>(const<i32>(1)))));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
