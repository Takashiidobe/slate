enum model { MODEL_A, MODEL_B };
enum wide { WIDE_MAX = 0x100000000LL };
enum model narrow(const void *p) { return (enum model)p; }
enum wide widen(void *p) { return (enum wide)p; }

// SLATE-FILECHECK-DEFINES DEFAULT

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
// DEFAULT-NEXT:     type @type[[TYPE_model:[0-9]+]] model = enum : u32 {
// DEFAULT-NEXT:         %[[VALUE_MODEL_A:[0-9]+]] MODEL_A = const<i32>(0);
// DEFAULT-NEXT:         %[[VALUE_MODEL_B:[0-9]+]] MODEL_B = const<i32>(1);
// DEFAULT-NEXT:     } [size=4, align=4];
// DEFAULT-NEXT:     type @type[[TYPE_wide:[0-9]+]] wide = enum : u64 {
// DEFAULT-NEXT:         %[[VALUE_WIDE_MAX:[0-9]+]] WIDE_MAX = const<u64>(4294967296);
// DEFAULT-NEXT:     } [size=8, align=8];
// DEFAULT-NEXT:     fn %[[VALUE_narrow:[0-9]+]] @narrow(%[[VALUE_p:[0-9]+]] p: ptr<const void>) -> @type[[TYPE_model]] [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return int_to_enum<@type[[TYPE_model]], reason=explicit>(ptr_to_int<u32, reason=explicit>(read<ptr<const void>>(%[[VALUE_p]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_widen:[0-9]+]] @widen(%[[VALUE_p_2:[0-9]+]] p: ptr<void>) -> @type[[TYPE_wide]] [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return int_to_enum<@type[[TYPE_wide]], reason=explicit>(ptr_to_int<u64, reason=explicit>(read<ptr<void>>(%[[VALUE_p_2]])));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
