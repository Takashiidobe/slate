int size_33 = sizeof(_BitInt(33));
int align_33 = _Alignof(unsigned _BitInt(33));
int preferred_33 = __alignof__(unsigned _BitInt(33));
int preferred_64 = __alignof__(_BitInt(64));
int size_65 = sizeof(_BitInt(65));
int align_65 = _Alignof(unsigned _BitInt(65));
int preferred_65 = __alignof__(unsigned _BitInt(65));
int size_129 = sizeof(unsigned _BitInt(129));
int align_129 = _Alignof(_BitInt(129));
int preferred_long_long = __alignof__(long long);

// SLATE-FILECHECK-ARGS --dump-ir --compact-ir -std=c23
// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-PREFIX-ARGS DEFAULT
// SLATE-FILECHECK-DEFINES ON
// SLATE-FILECHECK-PREFIX-ARGS ON -malign-double

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: module {
// DEFAULT-NEXT:     target "i686-unknown-linux-gnu" {
// DEFAULT-NEXT:         endian = little;
// DEFAULT-NEXT:         pointer [size=4, align=4];
// DEFAULT-NEXT:         stack_alignment = 16;
// DEFAULT-NEXT:         long_double = f80;
// DEFAULT-NEXT:         storage bool [size=1, align=1];
// DEFAULT-NEXT:         storage i8, u8 [size=1, align=1];
// DEFAULT-NEXT:         storage i16, u16 [size=2, align=2];
// DEFAULT-NEXT:         storage i32, u32 [size=4, align=4];
// DEFAULT-NEXT:         storage i64, u64 [size=8, align=4];
// DEFAULT-NEXT:         storage i128, u128 [size=16, align=16];
// DEFAULT-NEXT:         storage bf16 [size=2, align=2];
// DEFAULT-NEXT:         storage f16 [size=2, align=2];
// DEFAULT-NEXT:         storage f32 [size=4, align=4];
// DEFAULT-NEXT:         storage f64 [size=8, align=4];
// DEFAULT-NEXT:         storage f80 [size=12, align=4];
// DEFAULT-NEXT:         storage f128 [size=16, align=16];
// DEFAULT-NEXT:         storage d32 [size=4, align=4];
// DEFAULT-NEXT:         storage d64 [size=8, align=8];
// DEFAULT-NEXT:         storage d128 [size=16, align=16];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     atomic_layout = unchanged;
// DEFAULT-NEXT:     alloca [padding=12, align=16];
// DEFAULT-NEXT:     global %[[VALUE_size_33:[0-9]+]] size_33: i32 [storage=static] = reinterpret<i32>(size_of<u32, i33b>(8) [c="__size_t"]) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_align_33:[0-9]+]] align_33: i32 [storage=static] = reinterpret<i32>(align_of<u32, u33b>(4) [c="__size_t"]) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_preferred_33:[0-9]+]] preferred_33: i32 [storage=static] = reinterpret<i32>(const<u32>(8) [c="__size_t"]) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_preferred_64:[0-9]+]] preferred_64: i32 [storage=static] = reinterpret<i32>(const<u32>(8) [c="__size_t"]) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_size_65:[0-9]+]] size_65: i32 [storage=static] = reinterpret<i32>(size_of<u32, i65b>(12) [c="__size_t"]) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_align_65:[0-9]+]] align_65: i32 [storage=static] = reinterpret<i32>(align_of<u32, u65b>(4) [c="__size_t"]) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_preferred_65:[0-9]+]] preferred_65: i32 [storage=static] = reinterpret<i32>(align_of<u32, u65b>(4) [c="__size_t"]) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_size_129:[0-9]+]] size_129: i32 [storage=static] = reinterpret<i32>(size_of<u32, u129b>(20) [c="__size_t"]) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_align_129:[0-9]+]] align_129: i32 [storage=static] = reinterpret<i32>(align_of<u32, i129b>(4) [c="__size_t"]) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_preferred_long_long:[0-9]+]] preferred_long_long: i32 [storage=static] = reinterpret<i32>(const<u32>(8) [c="__size_t"]) [linkage=external];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
// SLATE-FILECHECK-BEGIN ON
// ON: module {
// ON-NEXT:     target "i686-unknown-linux-gnu" {
// ON-NEXT:         endian = little;
// ON-NEXT:         pointer [size=4, align=4];
// ON-NEXT:         stack_alignment = 16;
// ON-NEXT:         long_double = f80;
// ON-NEXT:         storage bool [size=1, align=1];
// ON-NEXT:         storage i8, u8 [size=1, align=1];
// ON-NEXT:         storage i16, u16 [size=2, align=2];
// ON-NEXT:         storage i32, u32 [size=4, align=4];
// ON-NEXT:         storage i64, u64 [size=8, align=8];
// ON-NEXT:         storage i128, u128 [size=16, align=16];
// ON-NEXT:         storage bf16 [size=2, align=2];
// ON-NEXT:         storage f16 [size=2, align=2];
// ON-NEXT:         storage f32 [size=4, align=4];
// ON-NEXT:         storage f64 [size=8, align=8];
// ON-NEXT:         storage f80 [size=12, align=4];
// ON-NEXT:         storage f128 [size=16, align=16];
// ON-NEXT:         storage d32 [size=4, align=4];
// ON-NEXT:         storage d64 [size=8, align=8];
// ON-NEXT:         storage d128 [size=16, align=16];
// ON-NEXT:     }
// ON-NEXT:     atomic_layout = unchanged;
// ON-NEXT:     alloca [padding=12, align=16];
// ON-NEXT:     global %[[VALUE_size_33:[0-9]+]] size_33: i32 [storage=static] = reinterpret<i32>(size_of<u32, i33b>(8) [c="__size_t"]) [linkage=external];
// ON-NEXT:     global %[[VALUE_align_33:[0-9]+]] align_33: i32 [storage=static] = reinterpret<i32>(align_of<u32, u33b>(8) [c="__size_t"]) [linkage=external];
// ON-NEXT:     global %[[VALUE_preferred_33:[0-9]+]] preferred_33: i32 [storage=static] = reinterpret<i32>(align_of<u32, u33b>(8) [c="__size_t"]) [linkage=external];
// ON-NEXT:     global %[[VALUE_preferred_64:[0-9]+]] preferred_64: i32 [storage=static] = reinterpret<i32>(align_of<u32, i64b>(8) [c="__size_t"]) [linkage=external];
// ON-NEXT:     global %[[VALUE_size_65:[0-9]+]] size_65: i32 [storage=static] = reinterpret<i32>(size_of<u32, i65b>(12) [c="__size_t"]) [linkage=external];
// ON-NEXT:     global %[[VALUE_align_65:[0-9]+]] align_65: i32 [storage=static] = reinterpret<i32>(align_of<u32, u65b>(4) [c="__size_t"]) [linkage=external];
// ON-NEXT:     global %[[VALUE_preferred_65:[0-9]+]] preferred_65: i32 [storage=static] = reinterpret<i32>(align_of<u32, u65b>(4) [c="__size_t"]) [linkage=external];
// ON-NEXT:     global %[[VALUE_size_129:[0-9]+]] size_129: i32 [storage=static] = reinterpret<i32>(size_of<u32, u129b>(20) [c="__size_t"]) [linkage=external];
// ON-NEXT:     global %[[VALUE_align_129:[0-9]+]] align_129: i32 [storage=static] = reinterpret<i32>(align_of<u32, i129b>(4) [c="__size_t"]) [linkage=external];
// ON-NEXT:     global %[[VALUE_preferred_long_long:[0-9]+]] preferred_long_long: i32 [storage=static] = reinterpret<i32>(align_of<u32, i64>(8) [c="__size_t"]) [linkage=external];
// ON-NEXT: }
// SLATE-FILECHECK-END ON
