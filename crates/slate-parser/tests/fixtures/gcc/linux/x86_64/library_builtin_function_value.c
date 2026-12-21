// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES DEFAULT

typedef unsigned long size_t;

size_t (*measure(void))(const char *) { return __builtin_strlen; }

int same(void) { return measure() == &__builtin_strlen; }

int call(void) { return __builtin_strlen("abc") + (int)measure()("de"); }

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
// DEFAULT-NEXT:     atomic_layout = unchanged;
// DEFAULT-NEXT:     alloca [padding=8, align=16];
// DEFAULT-NEXT:     type @type[[TYPE_size_t:[0-9]+]] size_t = u64;
// DEFAULT-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<i8, 4> [storage=static] = code_units<array<i8, 4>>([97, 98, 99, 0]) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_str_2:[0-9]+]] .str[[VALUE_str_2]]: array<i8, 3> [storage=static] = code_units<array<i8, 3>>([100, 101, 0]) [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_strlen:[0-9]+]] @strlen(%[[VALUE0:[0-9]+]] <unnamed>: ptr<const i8>) -> u64 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_measure:[0-9]+]] @measure() -> ptr<fn(ptr<const i8>) -> u64> [linkage=external] [fallthrough=ub_if_used] [c="size_t (*(void))(const char *)"] {
// DEFAULT-NEXT:         return function_decay<ptr<fn(ptr<const i8>) -> u64>>(%[[VALUE_strlen]]) [c="size_t (*)(const char *)"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_same:[0-9]+]] @same() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return from_bool<i32>(eq<ptr<fn(ptr<const i8>) -> u64>>(call<ptr<fn(ptr<const i8>) -> u64>>(%[[VALUE_measure]]) [c="size_t (*)(const char *)"], addr_of<ptr<fn(ptr<const i8>) -> u64>>(%[[VALUE_strlen]]) [c="size_t (*)(const char *)"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE___builtin_strlen:[0-9]+]] @__builtin_strlen(%[[VALUE1:[0-9]+]] <unnamed>: ptr<const i8>) -> u64 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_call:[0-9]+]] @call() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return reinterpret<i32>(truncate<u32>(add<u64>(call<u64>(%[[VALUE___builtin_strlen]], pointer_cast<ptr<const i8>>(array_decay<ptr<i8>, length=Some(4)>(%[[VALUE_str]]))) [c="__size_t"], reinterpret<u64>(widen<i64>(reinterpret<i32>(truncate<u32>(call<u64>(call<ptr<fn(ptr<const i8>) -> u64>>(%[[VALUE_measure]]) [c="size_t (*)(const char *)"], pointer_cast<ptr<const i8>>(array_decay<ptr<i8>, length=Some(3)>(%[[VALUE_str_2]]))) [c="size_t"])))) [c="__size_t"]) [c="__size_t"]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
