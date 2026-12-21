// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir -std=gnu2y

struct S { char tag; int data[4]; };
int check(int n) {
    int a[n];
    enum {
        stride = __real__ sizeof a[0],
        zero = __imag__ _Alignof(int),
        count = _Countof(((struct S *)0)->data),
        offset = __builtin_offsetof(struct S, data[2]),
        same = __builtin_types_compatible_p(__typeof__(a[0]), int),
        dynamic_size = __builtin_constant_p(sizeof a),
        dynamic_count = __builtin_constant_p(_Countof(a)),
        dynamic_offset = __builtin_constant_p(__builtin_offsetof(struct S, data[n]))
    };
    static_assert(stride == 4 && !zero && count == 4 && offset == 12 && same);
    static_assert(!dynamic_size && !dynamic_count && !dynamic_offset);
    return stride;
}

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
// IR-NEXT:     atomic_layout = unchanged;
// IR-NEXT:     alloca [padding=8, align=16];
// IR-NEXT:     type @type[[TYPE_S:[0-9]+]] S = struct {
// IR-NEXT:         field0 tag: i8;
// IR-NEXT:         field1 data: array<i32, 4>;
// IR-NEXT:     } [size=20, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE0:[0-9]+]] = enum : u32 {
// IR-NEXT:         %[[VALUE_stride:[0-9]+]] stride = const<i32>(4);
// IR-NEXT:         %[[VALUE_zero:[0-9]+]] zero = const<i32>(0);
// IR-NEXT:         %[[VALUE_count:[0-9]+]] count = const<i32>(4);
// IR-NEXT:         %[[VALUE_offset:[0-9]+]] offset = const<i32>(12);
// IR-NEXT:         %[[VALUE_same:[0-9]+]] same = const<i32>(1);
// IR-NEXT:         %[[VALUE_dynamic_size:[0-9]+]] dynamic_size = const<i32>(0);
// IR-NEXT:         %[[VALUE_dynamic_count:[0-9]+]] dynamic_count = const<i32>(0);
// IR-NEXT:         %[[VALUE_dynamic_offset:[0-9]+]] dynamic_offset = const<i32>(0);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT:     fn %[[VALUE_check:[0-9]+]] @check(%[[VALUE_n:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE0:[0-9]+]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE_n]]))) [c="__size_t"];
// IR-NEXT:         let %[[VALUE_a:[0-9]+]] a: vla<i32, %[[VALUE0]]> [storage=automatic];
// IR-NEXT:         return const<i32>(4);
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
