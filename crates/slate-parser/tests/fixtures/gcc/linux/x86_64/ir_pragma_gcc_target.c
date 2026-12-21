// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-ARGS --dump-ir
#pragma GCC push_options
#pragma GCC target("bmi")
#pragma GCC target("sse4.2", "popcnt")
unsigned both(unsigned a, unsigned b) { return __builtin_ia32_bextr_u32(a, b) + __builtin_ia32_crc32si(a, b); }
__attribute__((target("lzcnt"))) unsigned merged(unsigned a) { return a; }
#pragma GCC push_options
#pragma GCC target("avx2")
unsigned declared_under_pragma(unsigned a);
#pragma GCC pop_options
unsigned declared_under_pragma(unsigned a) { return a; }
#pragma GCC pop_options
unsigned outside(unsigned a) { return a; }
#pragma GCC target("bmi2")
#pragma GCC reset_options
unsigned after_reset(unsigned a) { return a; }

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
// DEFAULT-NEXT:     fn %[[VALUE___builtin_ia32_bextr_u32:[0-9]+]] @__builtin_ia32_bextr_u32(%[[VALUE0:[0-9]+]] <unnamed>: u32, %[[VALUE1:[0-9]+]] <unnamed>: u32) -> u32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE___builtin_ia32_crc32si:[0-9]+]] @__builtin_ia32_crc32si(%[[VALUE2:[0-9]+]] <unnamed>: u32, %[[VALUE3:[0-9]+]] <unnamed>: u32) -> u32 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_both:[0-9]+]] @both(%[[VALUE_a:[0-9]+]] a: u32, %[[VALUE_b:[0-9]+]] b: u32) -> u32 [linkage=external] [target=+bmi,+sse4.2,+popcnt] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return add<u32, overflow=wrap>(call<u32, signature=fn(u32, u32) -> u32>(%[[VALUE___builtin_ia32_bextr_u32]], read<u32>(%[[VALUE_a]]), read<u32>(%[[VALUE_b]])), call<u32, signature=fn(u32, u32) -> u32>(%[[VALUE___builtin_ia32_crc32si]], read<u32>(%[[VALUE_a]]), read<u32>(%[[VALUE_b]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_merged:[0-9]+]] @merged(%[[VALUE_a_2:[0-9]+]] a: u32) -> u32 [linkage=external] [target=+bmi,+sse4.2,+popcnt,+lzcnt] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return read<u32>(%[[VALUE_a_2]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_declared_under_pragma:[0-9]+]] @declared_under_pragma(%[[VALUE_a_3:[0-9]+]] a: u32) -> u32 [linkage=external] [target=+bmi,+sse4.2,+popcnt] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return read<u32>(%[[VALUE_a_3]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_outside:[0-9]+]] @outside(%[[VALUE_a_4:[0-9]+]] a: u32) -> u32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return read<u32>(%[[VALUE_a_4]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_after_reset:[0-9]+]] @after_reset(%[[VALUE_a_5:[0-9]+]] a: u32) -> u32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return read<u32>(%[[VALUE_a_5]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
