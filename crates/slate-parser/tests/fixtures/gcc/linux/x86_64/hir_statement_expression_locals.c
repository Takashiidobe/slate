int f(int n) {
    struct S { int a; _Static_assert(sizeof(({ int x = 1; x; })) == 4, ""); } s = {0};
    int arr[sizeof(({ short y = 1; y; }))];
    __auto_type z = ({ long w = n; w; });
    int c = (int)(__typeof__(({ char q = 1; q; })))n;
    int k = 1;
    int shadow = ({ int k = 2; k; }) + k;
    int vla = sizeof(({ int m[n++]; m; }));
    return s.a + (int)sizeof arr + (int)z + c + shadow + vla;
}

// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS -std=gnu17 --dump-ir --compact-ir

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
// IR-NEXT:         field0 a: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_n:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_s:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic] = aggregate<@type[[TYPE_S]], zero_fill=false>(field0 = const<i32>(0));
// IR-NEXT:         let %[[VALUE_arr:[0-9]+]] arr: array<i32, 2> [storage=automatic];
// IR-NEXT:         let %[[VALUE_z:[0-9]+]] z: i64 [storage=automatic];
// IR-NEXT:         let %[[VALUE0:[0-9]+]]: i64 [synthetic];
// IR-NEXT:         {
// IR-NEXT:             let %[[VALUE_w:[0-9]+]] w: i64 [storage=automatic] = widen<i64>(read<i32>(%[[VALUE_n]]));
// IR-NEXT:             write<i64>(%[[VALUE0]], read<i64>(%[[VALUE_w]]));
// IR-NEXT:         }
// IR-NEXT:         write<i64>(%[[VALUE_z]], read<i64>(%[[VALUE0]]));
// IR-NEXT:         let %[[VALUE_c:[0-9]+]] c: i32 [storage=automatic] = widen<i32>(truncate<i8>(read<i32>(%[[VALUE_n]])) [c="typeof(({ ... }))"]);
// IR-NEXT:         let %[[VALUE_k:[0-9]+]] k: i32 [storage=automatic] = const<i32>(1);
// IR-NEXT:         let %[[VALUE_shadow:[0-9]+]] shadow: i32 [storage=automatic];
// IR-NEXT:         let %[[VALUE1:[0-9]+]]: i32 [synthetic];
// IR-NEXT:         {
// IR-NEXT:             let %[[VALUE_k_2:[0-9]+]] k: i32 [storage=automatic] = const<i32>(2);
// IR-NEXT:             write<i32>(%[[VALUE1]], read<i32>(%[[VALUE_k_2]]));
// IR-NEXT:         }
// IR-NEXT:         write<i32>(%[[VALUE_shadow]], add<i32>(read<i32>(%[[VALUE1]]), read<i32>(%[[VALUE_k]])));
// IR-NEXT:         let %[[VALUE_vla:[0-9]+]] vla: i32 [storage=automatic] = reinterpret<i32>(truncate<u32>(size_of<u64, ptr<i32>>(8) [c="__size_t"]));
// IR-NEXT:         return add<i32>(add<i32>(add<i32>(add<i32>(add<i32>(read<i32>(field0(%[[VALUE_s]])), reinterpret<i32>(truncate<u32>(size_of<u64, array<i32, 2>>(8) [c="__size_t"]))), truncate<i32>(read<i64>(%[[VALUE_z]]))), read<i32>(%[[VALUE_c]])), read<i32>(%[[VALUE_shadow]])), read<i32>(%[[VALUE_vla]]));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
