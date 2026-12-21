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
// SLATE-FILECHECK-DEFINES I686-LINUX-GNU-CLANG

// SLATE-FILECHECK-BEGIN I686-LINUX-GNU-CLANG
// I686-LINUX-GNU-CLANG: module {
// I686-LINUX-GNU-CLANG-NEXT:     target "i686-unknown-linux-gnu" {
// I686-LINUX-GNU-CLANG-NEXT:         endian = little;
// I686-LINUX-GNU-CLANG-NEXT:         pointer [size=4, align=4];
// I686-LINUX-GNU-CLANG-NEXT:         stack_alignment = 16;
// I686-LINUX-GNU-CLANG-NEXT:         long_double = f80;
// I686-LINUX-GNU-CLANG-NEXT:         storage bool [size=1, align=1];
// I686-LINUX-GNU-CLANG-NEXT:         storage i8, u8 [size=1, align=1];
// I686-LINUX-GNU-CLANG-NEXT:         storage i16, u16 [size=2, align=2];
// I686-LINUX-GNU-CLANG-NEXT:         storage i32, u32 [size=4, align=4];
// I686-LINUX-GNU-CLANG-NEXT:         storage i64, u64 [size=8, align=4];
// I686-LINUX-GNU-CLANG-NEXT:         storage i128, u128 [size=16, align=16];
// I686-LINUX-GNU-CLANG-NEXT:         storage bf16 [size=2, align=2];
// I686-LINUX-GNU-CLANG-NEXT:         storage f16 [size=2, align=2];
// I686-LINUX-GNU-CLANG-NEXT:         storage f32 [size=4, align=4];
// I686-LINUX-GNU-CLANG-NEXT:         storage f64 [size=8, align=4];
// I686-LINUX-GNU-CLANG-NEXT:         storage f80 [size=12, align=4];
// I686-LINUX-GNU-CLANG-NEXT:         storage f128 [size=16, align=16];
// I686-LINUX-GNU-CLANG-NEXT:         storage d32 [size=4, align=4];
// I686-LINUX-GNU-CLANG-NEXT:         storage d64 [size=8, align=8];
// I686-LINUX-GNU-CLANG-NEXT:         storage d128 [size=16, align=16];
// I686-LINUX-GNU-CLANG-NEXT:     }
// I686-LINUX-GNU-CLANG-NEXT:     atomic_layout = promote;
// I686-LINUX-GNU-CLANG-NEXT:     type @type[[TYPE_pair:[0-9]+]] pair = struct {
// I686-LINUX-GNU-CLANG-NEXT:         field0 a: i32;
// I686-LINUX-GNU-CLANG-NEXT:         field1 b: i32;
// I686-LINUX-GNU-CLANG-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// I686-LINUX-GNU-CLANG-NEXT:     global %[[VALUE_clang_major:[0-9]+]] clang_major: i32 [storage=static] = const<i32>(23) [linkage=external];
// I686-LINUX-GNU-CLANG-NEXT:     global %[[VALUE_sizeof_long:[0-9]+]] sizeof_long: u32 [storage=static] = reinterpret<u32>(size_of<u32, i32>(4) [c="__size_t"]) [linkage=external];
// I686-LINUX-GNU-CLANG-NEXT:     global %[[VALUE_sizeof_long_double:[0-9]+]] sizeof_long_double: u32 [storage=static] = reinterpret<u32>(size_of<u32, f80>(12) [c="__size_t"]) [linkage=external];
// I686-LINUX-GNU-CLANG-NEXT:     global %[[VALUE_sizeof_va_list:[0-9]+]] sizeof_va_list: u32 [storage=static] = reinterpret<u32>(size_of<u32, ptr<i8>>(4) [c="__size_t"]) [linkage=external];
// I686-LINUX-GNU-CLANG-NEXT:     global %[[VALUE_alignof_long_long:[0-9]+]] alignof_long_long: u32 [storage=static] = reinterpret<u32>(align_of<u32, i64>(4) [c="__size_t"]) [linkage=external];
// I686-LINUX-GNU-CLANG-NEXT:     fn %[[VALUE_record:[0-9]+]] @record(%[[VALUE_value:[0-9]+]] value: @type[[TYPE_pair]]) -> @type[[TYPE_pair]] [linkage=external] [abi=x86_cdecl(native_c) -> native_c] [fallthrough=ub_if_used] {
// I686-LINUX-GNU-CLANG-NEXT:         return copy<@type[[TYPE_pair]], reason=return>(read<@type[[TYPE_pair]]>(%[[VALUE_value]]));
// I686-LINUX-GNU-CLANG-NEXT:     }
// I686-LINUX-GNU-CLANG-NEXT: }
// SLATE-FILECHECK-END I686-LINUX-GNU-CLANG
