typedef int v4 __attribute__((vector_size(16)));

int *file_scope = (int[]){1, 2};
static v4 lanes = (v4){1, 2, 3, 4};

int locals(int n) {
    int *automatic = (int[]){n, n + 1};
    int *kept = (static int[]){7};
    int spilled = (register int){n};
    int *aligned = (_Alignas(32) int[]){n};
    constexpr int folded = (constexpr int){4};
    int (*rows)[n] = (int (*)[n]){0};
    return automatic[1] + kept[0] + spilled + aligned[0] + folded + (rows != 0) + file_scope[1] + lanes[2];
}

// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS -std=c23 --dump-ir --compact-ir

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
// IR-NEXT:     type @type[[TYPE_v4:[0-9]+]] v4 = vector<i32, 4>;
// IR-NEXT:     global %[[VALUE_file_scope:[0-9]+]] file_scope: ptr<i32> [storage=static] = array_decay<ptr<i32>, length=Some(2)>(compound_literal %[[VALUE0:[0-9]+]] [storage=static] = aggregate<array<i32, 2>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(2))) [linkage=external];
// IR-NEXT:     global %[[VALUE_lanes:[0-9]+]] lanes: vector<i32, 4> [storage=static] = read<vector<i32, 4>>(compound_literal %[[VALUE1:[0-9]+]] [storage=static] = aggregate<vector<i32, 4>, zero_fill=false>(index0 = const<i32>(1), index1 = const<i32>(2), index2 = const<i32>(3), index3 = const<i32>(4))) [c="v4"] [linkage=internal] [c="v4"];
// IR-NEXT:     fn %[[VALUE_locals:[0-9]+]] @locals(%[[VALUE_n:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_automatic:[0-9]+]] automatic: ptr<i32> [storage=automatic] = array_decay<ptr<i32>, length=Some(2)>(compound_literal %[[VALUE2:[0-9]+]] [storage=automatic] = aggregate<array<i32, 2>, zero_fill=false>(index0 = read<i32>(%[[VALUE_n]]), index1 = add<i32>(read<i32>(%[[VALUE_n]]), const<i32>(1))));
// IR-NEXT:         let %[[VALUE_kept:[0-9]+]] kept: ptr<i32> [storage=automatic] = array_decay<ptr<i32>, length=Some(1)>(compound_literal %[[VALUE3:[0-9]+]] [storage=static] = aggregate<array<i32, 1>, zero_fill=false>(index0 = const<i32>(7)));
// IR-NEXT:         let %[[VALUE_spilled:[0-9]+]] spilled: i32 [storage=automatic] = read<i32>(compound_literal %[[VALUE4:[0-9]+]] [storage=automatic] = read<i32>(%[[VALUE_n]]));
// IR-NEXT:         let %[[VALUE_aligned:[0-9]+]] aligned: ptr<i32> [storage=automatic] = array_decay<ptr<i32>, length=Some(1)>(compound_literal %[[VALUE5:[0-9]+]] [storage=automatic] [align=32] = aggregate<array<i32, 1>, zero_fill=false>(index0 = read<i32>(%[[VALUE_n]])));
// IR-NEXT:         let %[[VALUE_folded:[0-9]+]] folded: i32 [storage=automatic] [const] [constexpr] = const<i32>(4);
// IR-NEXT:         let %[[VALUE6:[0-9]+]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE_n]]))) [c="__size_t"];
// IR-NEXT:         let %[[VALUE_rows:[0-9]+]] rows: ptr<vla<i32, %[[VALUE6]]>> [storage=automatic];
// IR-NEXT:         let %[[VALUE7:[0-9]+]]: u64 [synthetic] = reinterpret<u64>(widen<i64>(read<i32>(%[[VALUE_n]]))) [c="__size_t"];
// IR-NEXT:         write<ptr<vla<i32, %[[VALUE6]]>>>(%[[VALUE_rows]], pointer_cast<ptr<vla<i32, %[[VALUE6]]>>>(read<ptr<vla<i32, %[[VALUE7]]>>>(compound_literal %[[VALUE8:[0-9]+]] [storage=automatic] = null<ptr<vla<i32, %[[VALUE7]]>>>)));
// IR-NEXT:         return add<i32>(add<i32>(add<i32>(add<i32>(add<i32>(add<i32>(add<i32>(read<i32>(deref(ptr_offset<ptr<i32>, subtract=false>(read<ptr<i32>>(%[[VALUE_automatic]]), const<i32>(1)))), read<i32>(deref(ptr_offset<ptr<i32>, subtract=false>(read<ptr<i32>>(%[[VALUE_kept]]), const<i32>(0))))), read<i32>(%[[VALUE_spilled]])), read<i32>(deref(ptr_offset<ptr<i32>, subtract=false>(read<ptr<i32>>(%[[VALUE_aligned]]), const<i32>(0))))), read<i32>(%[[VALUE_folded]])), from_bool<i32>(ne<ptr<vla<i32, %[[VALUE6]]>>>(read<ptr<vla<i32, %[[VALUE6]]>>>(%[[VALUE_rows]]), null<ptr<vla<i32, %[[VALUE6]]>>>))), read<i32>(deref(ptr_offset<ptr<i32>, subtract=false>(read<ptr<i32>>(%[[VALUE_file_scope]]), const<i32>(1))))), read<i32>(lane(%[[VALUE_lanes]], const<i32>(2))));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
