int tentative[];
extern int tentative[4] __attribute__((aligned(32)));
int tentative[4];
static int hidden;
extern int hidden;
int shared __attribute__((common));

int use(int i) {
    extern int tentative[];
    extern int hidden;
    static int calls __attribute__((aligned(16))) = 1;
    if (int n = calls++; n > i)
        return tentative[i] + hidden + n;
    return sizeof tentative;
}

// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-ARGS --dump-ir -std=c2y -fno-common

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
// DEFAULT-NEXT:     atomic_layout = promote;
// DEFAULT-NEXT:     global %[[VALUE_tentative:[0-9]+]] tentative: array<i32, 4> [storage=static] [align=32] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_hidden:[0-9]+]] hidden: i32 [storage=static] [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_shared:[0-9]+]] shared: i32 [storage=static] [linkage=external] [common];
// DEFAULT-NEXT:     global %[[VALUE_calls:[0-9]+]] calls: i32 [storage=static] [align=16] = const<i32>(1) [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_use:[0-9]+]] @use(%[[VALUE_i:[0-9]+]] i: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE_n:[0-9]+]] n: i32 [storage=automatic];
// DEFAULT-NEXT:             let %[[VALUE0:[0-9]+]]: i32 [synthetic] = read<i32>(%[[VALUE_calls]]);
// DEFAULT-NEXT:             let %[[VALUE1:[0-9]+]]: i32 [synthetic] = add<i32, overflow=ub>(read<i32>(%[[VALUE0]]), const<i32>(1));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_calls]], read<i32>(%[[VALUE1]]));
// DEFAULT-NEXT:             write<i32>(%[[VALUE_n]], read<i32>(%[[VALUE0]]));
// DEFAULT-NEXT:             if gt<i32>(read<i32>(%[[VALUE_n]]), read<i32>(%[[VALUE_i]]))
// DEFAULT-NEXT:                 return add<i32, overflow=ub>(add<i32, overflow=ub>(read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(4)>(%[[VALUE_tentative]]), read<i32>(%[[VALUE_i]])))), read<i32>(%[[VALUE_hidden]])), read<i32>(%[[VALUE_n]]));
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         return reinterpret<i32, reason=return, fits=unknown>(truncate<u32, reason=return, fits=always>(size_of<u64, array<i32, 4>>(16) [c="__size_t"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
