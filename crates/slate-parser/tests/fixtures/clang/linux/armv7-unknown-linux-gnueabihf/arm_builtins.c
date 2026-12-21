// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir

int saturate(int a, int b) { return __builtin_arm_qadd(a, b) + __builtin_arm_ssat(a, 8); }
unsigned unsigned_saturate(int a) { return __builtin_arm_usat(a, 8); }
long long dual_multiply(int a, int b, long long acc) { return __builtin_arm_smlald(a, b, acc); }
unsigned simd32(unsigned a, unsigned b) { return __builtin_arm_uqadd8(a, b); }
__attribute__((target("crc"))) unsigned crc(unsigned c, unsigned char b) { return __builtin_arm_crc32b(c, b); }
unsigned leading(unsigned x) { return __builtin_arm_cls(x) + __builtin_arm_cls64(x); }
void hints(const void *p) {
  __builtin_arm_nop();
  __builtin_arm_prefetch(p, 0, 1);
}

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "armv7-unknown-linux-gnueabihf" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=4, align=4];
// IR-NEXT:         stack_alignment = 8;
// IR-NEXT:         long_double = f64;
// IR-NEXT:         storage bool [size=1, align=1];
// IR-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NEXT:         storage i64, u64 [size=8, align=8];
// IR-NEXT:         storage i128, u128 [size=16, align=8];
// IR-NEXT:         storage bf16 [size=2, align=2];
// IR-NEXT:         storage f16 [size=2, align=2];
// IR-NEXT:         storage f32 [size=4, align=4];
// IR-NEXT:         storage f64 [size=8, align=8];
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     alloca [padding=0, align=8];
// IR-NEXT:     fn %[[VALUE___builtin_arm_qadd:[0-9]+]] @__builtin_arm_qadd(%[[VALUE0:[0-9]+]] <unnamed>: i32, %[[VALUE1:[0-9]+]] <unnamed>: i32) -> i32 [linkage=external] [memory=none];
// IR-NEXT:     fn %[[VALUE___builtin_arm_ssat:[0-9]+]] @__builtin_arm_ssat(%[[VALUE2:[0-9]+]] <unnamed>: i32, %[[VALUE3:[0-9]+]] <unnamed>: u32) -> i32 [linkage=external] [memory=none];
// IR-NEXT:     fn %[[VALUE_saturate:[0-9]+]] @saturate(%[[VALUE_a:[0-9]+]] a: i32, %[[VALUE_b:[0-9]+]] b: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return add<i32, overflow=ub>(call<i32, signature=fn(i32, i32) -> i32>(%[[VALUE___builtin_arm_qadd]], read<i32>(%[[VALUE_a]]), read<i32>(%[[VALUE_b]])), call<i32, signature=fn(i32, u32) -> i32>(%[[VALUE___builtin_arm_ssat]], read<i32>(%[[VALUE_a]]), reinterpret<u32, reason=arg, fits=always>(const<i32>(8))));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_arm_usat:[0-9]+]] @__builtin_arm_usat(%[[VALUE4:[0-9]+]] <unnamed>: i32, %[[VALUE5:[0-9]+]] <unnamed>: u32) -> u32 [linkage=external] [memory=none];
// IR-NEXT:     fn %[[VALUE_unsigned_saturate:[0-9]+]] @unsigned_saturate(%[[VALUE_a_2:[0-9]+]] a: i32) -> u32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return call<u32, signature=fn(i32, u32) -> u32>(%[[VALUE___builtin_arm_usat]], read<i32>(%[[VALUE_a_2]]), reinterpret<u32, reason=arg, fits=always>(const<i32>(8)));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_arm_smlald:[0-9]+]] @__builtin_arm_smlald(%[[VALUE6:[0-9]+]] <unnamed>: i32, %[[VALUE7:[0-9]+]] <unnamed>: i32, %[[VALUE8:[0-9]+]] <unnamed>: i64) -> i64 [linkage=external] [memory=none];
// IR-NEXT:     fn %[[VALUE_dual_multiply:[0-9]+]] @dual_multiply(%[[VALUE_a_3:[0-9]+]] a: i32, %[[VALUE_b_2:[0-9]+]] b: i32, %[[VALUE_acc:[0-9]+]] acc: i64) -> i64 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return call<i64, signature=fn(i32, i32, i64) -> i64>(%[[VALUE___builtin_arm_smlald]], read<i32>(%[[VALUE_a_3]]), read<i32>(%[[VALUE_b_2]]), read<i64>(%[[VALUE_acc]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_arm_uqadd8:[0-9]+]] @__builtin_arm_uqadd8(%[[VALUE9:[0-9]+]] <unnamed>: u32, %[[VALUE10:[0-9]+]] <unnamed>: u32) -> u32 [linkage=external] [memory=none];
// IR-NEXT:     fn %[[VALUE_simd32:[0-9]+]] @simd32(%[[VALUE_a_4:[0-9]+]] a: u32, %[[VALUE_b_3:[0-9]+]] b: u32) -> u32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return call<u32, signature=fn(u32, u32) -> u32>(%[[VALUE___builtin_arm_uqadd8]], read<u32>(%[[VALUE_a_4]]), read<u32>(%[[VALUE_b_3]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_arm_crc32b:[0-9]+]] @__builtin_arm_crc32b(%[[VALUE11:[0-9]+]] <unnamed>: u32, %[[VALUE12:[0-9]+]] <unnamed>: u8) -> u32 [linkage=external] [memory=none];
// IR-NEXT:     fn %[[VALUE_crc:[0-9]+]] @crc(%[[VALUE_c:[0-9]+]] c: u32, %[[VALUE_b_4:[0-9]+]] b: u8) -> u32 [linkage=external] [target=+crc] [fallthrough=ub_if_used] {
// IR-NEXT:         return call<u32, signature=fn(u32, u8) -> u32>(%[[VALUE___builtin_arm_crc32b]], read<u32>(%[[VALUE_c]]), read<u8>(%[[VALUE_b_4]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_arm_cls:[0-9]+]] @__builtin_arm_cls(%[[VALUE13:[0-9]+]] <unnamed>: u32) -> u32 [linkage=external] [memory=none];
// IR-NEXT:     fn %[[VALUE___builtin_arm_cls64:[0-9]+]] @__builtin_arm_cls64(%[[VALUE14:[0-9]+]] <unnamed>: u64) -> u32 [linkage=external] [memory=none];
// IR-NEXT:     fn %[[VALUE_leading:[0-9]+]] @leading(%[[VALUE_x:[0-9]+]] x: u32) -> u32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return add<u32, overflow=wrap>(call<u32, signature=fn(u32) -> u32>(%[[VALUE___builtin_arm_cls]], read<u32>(%[[VALUE_x]])), call<u32, signature=fn(u64) -> u32>(%[[VALUE___builtin_arm_cls64]], widen<u64, reason=arg>(read<u32>(%[[VALUE_x]]))));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_arm_nop:[0-9]+]] @__builtin_arm_nop() -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE___builtin_arm_prefetch:[0-9]+]] @__builtin_arm_prefetch(%[[VALUE15:[0-9]+]] <unnamed>: ptr<const void>, %[[VALUE16:[0-9]+]] <unnamed>: u32, %[[VALUE17:[0-9]+]] <unnamed>: u32) -> void [linkage=external] [memory=none];
// IR-NEXT:     fn %[[VALUE_hints:[0-9]+]] @hints(%[[VALUE_p:[0-9]+]] p: ptr<const void>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         call<void, signature=fn() -> void>(%[[VALUE___builtin_arm_nop]]);
// IR-NEXT:         call<void, signature=fn(ptr<const void>, u32, u32) -> void>(%[[VALUE___builtin_arm_prefetch]], read<ptr<const void>>(%[[VALUE_p]]), reinterpret<u32, reason=arg, fits=always>(const<i32>(0)), reinterpret<u32, reason=arg, fits=always>(const<i32>(1)));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
