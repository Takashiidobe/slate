#if defined(_MSC_VER)
int msc_ver = _MSC_VER;
#elif defined(__clang__)
int clang_major = __clang_major__;
#elif defined(__GNUC__)
int gnuc = __GNUC__;
#endif
unsigned long sizeof_long = sizeof(long);
unsigned long sizeof_long_double = sizeof(long double);
unsigned long sizeof_va_list = sizeof(__builtin_va_list);
unsigned long alignof_long_long = _Alignof(long long);
struct pair { int a; int b; };
struct pair record(struct pair value) { return value; }

// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES ARMV7-LINUX-GNUEABIHF-CLANG

// SLATE-FILECHECK-BEGIN ARMV7-LINUX-GNUEABIHF-CLANG
// ARMV7-LINUX-GNUEABIHF-CLANG: module {
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:     target "armv7-unknown-linux-gnueabihf" {
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         endian = little;
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         pointer [size=4, align=4];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         stack_alignment = 8;
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         long_double = f64;
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage bool [size=1, align=1];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage i8, u8 [size=1, align=1];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage i16, u16 [size=2, align=2];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage i32, u32 [size=4, align=4];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage i64, u64 [size=8, align=8];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage i128, u128 [size=16, align=8];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage bf16 [size=2, align=2];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage f16 [size=2, align=2];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage f32 [size=4, align=4];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage f64 [size=8, align=8];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage f128 [size=16, align=16];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage d32 [size=4, align=4];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage d64 [size=8, align=8];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         storage d128 [size=16, align=16];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:     }
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:     atomic_layout = promote;
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:     alloca [padding=0, align=8];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:     type @type[[TYPE_pair:[0-9]+]] pair = struct {
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         field0 a: i32;
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         field1 b: i32;
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:     global %[[VALUE_clang_major:[0-9]+]] clang_major: i32 [storage=static] = const<i32>(23) [linkage=external];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:     global %[[VALUE_sizeof_long:[0-9]+]] sizeof_long: u32 [storage=static] = reinterpret<u32>(size_of<u32, i32>(4) [c="__size_t"]) [linkage=external];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:     global %[[VALUE_sizeof_long_double:[0-9]+]] sizeof_long_double: u32 [storage=static] = reinterpret<u32>(size_of<u32, f64>(8) [c="__size_t"]) [linkage=external];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:     global %[[VALUE_sizeof_va_list:[0-9]+]] sizeof_va_list: u32 [storage=static] = reinterpret<u32>(size_of<u32, va_list>(4) [c="__size_t"]) [linkage=external];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:     global %[[VALUE_alignof_long_long:[0-9]+]] alignof_long_long: u32 [storage=static] = reinterpret<u32>(align_of<u32, i64>(8) [c="__size_t"]) [linkage=external];
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:     fn %[[VALUE_record:[0-9]+]] @record(%[[VALUE_value:[0-9]+]] value: @type[[TYPE_pair]]) -> @type[[TYPE_pair]] [linkage=external] [abi=aapcs32_hard_float(native_c) -> native_c] [fallthrough=ub_if_used] {
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:         return copy<@type[[TYPE_pair]], reason=return>(read<@type[[TYPE_pair]]>(%[[VALUE_value]]));
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT:     }
// ARMV7-LINUX-GNUEABIHF-CLANG-NEXT: }
// SLATE-FILECHECK-END ARMV7-LINUX-GNUEABIHF-CLANG
