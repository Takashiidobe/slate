// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir -std=c17

// cl types decimal literals in C90 order (int, long, unsigned long, long long,
// unsigned long long) and keeps an ll literal signed, wrapping; #if uses the same types.

_Static_assert(_Generic(2147483647, int: 1, default: 0), "2147483647 is int");
_Static_assert(_Generic(2147483648, unsigned long: 1, default: 0), "2147483648 is unsigned long");
_Static_assert(_Generic(4294967295, unsigned long: 1, default: 0), "4294967295 is unsigned long");
_Static_assert(_Generic(4294967296, long long: 1, default: 0), "4294967296 is long long");
_Static_assert(_Generic(9223372036854775807, long long: 1, default: 0), "9223372036854775807 is long long");
_Static_assert(_Generic(9223372036854775808, unsigned long long: 1, default: 0), "9223372036854775808 is unsigned long long");
_Static_assert(_Generic(18446744073709551615, unsigned long long: 1, default: 0), "18446744073709551615 is unsigned long long");
_Static_assert(_Generic(2147483648l, unsigned long: 1, default: 0), "2147483648l is unsigned long");
_Static_assert(_Generic(4294967296l, long long: 1, default: 0), "4294967296l is long long");
_Static_assert(_Generic(9223372036854775808l, unsigned long long: 1, default: 0), "9223372036854775808l is unsigned long long");
_Static_assert(_Generic(2147483648ll, long long: 1, default: 0), "2147483648ll is long long");
_Static_assert(_Generic(9223372036854775808ll, long long: 1, default: 0), "9223372036854775808ll is long long");
_Static_assert(_Generic(10069470684980172271ll, long long: 1, default: 0), "10069470684980172271ll is long long");
_Static_assert(_Generic(18446744073709551615ll, long long: 1, default: 0), "18446744073709551615ll is long long");
_Static_assert(_Generic(0x7fffffff, int: 1, default: 0), "0x7fffffff is int");
_Static_assert(_Generic(0x80000000, unsigned int: 1, default: 0), "0x80000000 is unsigned int");
_Static_assert(_Generic(0x100000000, long long: 1, default: 0), "0x100000000 is long long");
_Static_assert(_Generic(0x8000000000000000, unsigned long long: 1, default: 0), "0x8000000000000000 is unsigned long long");
_Static_assert(_Generic(0x8000000000000000ll, long long: 1, default: 0), "0x8000000000000000ll is long long");
_Static_assert(_Generic(017777777777, int: 1, default: 0), "017777777777 is int");
_Static_assert(_Generic(020000000000, unsigned int: 1, default: 0), "020000000000 is unsigned int");
_Static_assert(_Generic(01000000000000000000000, unsigned long long: 1, default: 0), "01000000000000000000000 is unsigned long long");
_Static_assert(_Generic(2147483648u, unsigned int: 1, default: 0), "2147483648u is unsigned int");
_Static_assert(_Generic(4294967296u, unsigned long long: 1, default: 0), "4294967296u is unsigned long long");
_Static_assert(_Generic(9223372036854775808ul, unsigned long long: 1, default: 0), "9223372036854775808ul is unsigned long long");
_Static_assert(_Generic(9223372036854775808ull, unsigned long long: 1, default: 0), "9223372036854775808ull is unsigned long long");
_Static_assert(_Generic(4294967296ul, unsigned long long: 1, default: 0), "4294967296ul is unsigned long long");
_Static_assert(_Generic(0x80000000l, unsigned long: 1, default: 0), "0x80000000l is unsigned long");
_Static_assert(_Generic(0x100000000l, long long: 1, default: 0), "0x100000000l is long long");
_Static_assert(_Generic(0xffffffffffffffffl, unsigned long long: 1, default: 0), "0xffffffffffffffffl is unsigned long long");
_Static_assert(_Generic(0x8000000000000000u, unsigned long long: 1, default: 0), "0x8000000000000000u is unsigned long long");
_Static_assert(_Generic(0x80000000u, unsigned int: 1, default: 0), "0x80000000u is unsigned int");
_Static_assert(_Generic(0xffffffffffffffffll, long long: 1, default: 0), "0xffffffffffffffffll is long long");
_Static_assert(_Generic(0xffffffffffffffffull, unsigned long long: 1, default: 0), "0xffffffffffffffffull is unsigned long long");
_Static_assert(_Generic(0100000000000, long long: 1, default: 0), "0100000000000 is long long");
_Static_assert(_Generic(01777777777777777777777, unsigned long long: 1, default: 0), "01777777777777777777777 is unsigned long long");
_Static_assert(_Generic(4294967295l, unsigned long: 1, default: 0), "4294967295l is unsigned long");
_Static_assert(_Generic(4294967295u, unsigned int: 1, default: 0), "4294967295u is unsigned int");
_Static_assert(_Generic(2147483648ul, unsigned long: 1, default: 0), "2147483648ul is unsigned long");
_Static_assert(_Generic(9223372036854775807ll, long long: 1, default: 0), "9223372036854775807ll is long long");
_Static_assert(_Generic(9223372036854775808LL, long long: 1, default: 0), "9223372036854775808LL is long long");
_Static_assert(_Generic(1844674407370955161lu, unsigned long long: 1, default: 0), "1844674407370955161lu is unsigned long long");
_Static_assert(_Generic(2147483648ull, unsigned long long: 1, default: 0), "2147483648ull is unsigned long long");
_Static_assert(_Generic(0x7fffffffffffffff, long long: 1, default: 0), "0x7fffffffffffffff is long long");
_Static_assert(_Generic(0x7fffffffffffffffll, long long: 1, default: 0), "0x7fffffffffffffffll is long long");
_Static_assert(_Generic(0x80000000ll, long long: 1, default: 0), "0x80000000ll is long long");
_Static_assert(_Generic(0x80000000ull, unsigned long long: 1, default: 0), "0x80000000ull is unsigned long long");
_Static_assert(_Generic(9223372036854775808LLU, unsigned long long: 1, default: 0), "9223372036854775808LLU is unsigned long long");

_Static_assert(2147483648 - 2147483649 > 0, "2147483648 is unsigned");
_Static_assert(-2147483648 > 0, "negating unsigned long stays positive");
_Static_assert(10069470684980172271ll == -8377273388729379345ll, "ll wraps");
_Static_assert(0x8000000000000000ll < 0, "hex ll wraps");
_Static_assert(!((L'\x7fff') < (10069470684980172271ll)), "wrapped ll compares signed");

#if 2147483648 - 2147483649 < 0
#error "#if: 2147483648 is unsigned long"
#endif
#if 0x80000000 - 0x80000001 < 0
#error "#if: 0x80000000 is unsigned int"
#endif
#if 2147483647 - 2147483648 < 0
#error "#if: unsigned long operand makes the difference unsigned"
#endif
#if 4294967296 - 4294967297 > 0
#error "#if: 4294967296 is long long"
#endif
#if !(0x8000000000000000ll < 0)
#error "#if: ll wraps"
#endif

long long negated = -2147483648;
long long wrapped = 10069470684980172271ll;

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
// IR-NEXT:     global %[[VALUE_negated:[0-9]+]] negated: i64 [storage=static] = reinterpret<i64>(widen<u64>(neg<u32>(const<u32>(2147483648)))) [linkage=external];
// IR-NEXT:     global %[[VALUE_wrapped:[0-9]+]] wrapped: i64 [storage=static] = const<i64>(-8377273388729379345) [linkage=external];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
