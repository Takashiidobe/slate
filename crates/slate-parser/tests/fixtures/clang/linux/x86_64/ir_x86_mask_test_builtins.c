// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

int kortestc(unsigned short a, unsigned short b) {
  return __builtin_ia32_kortestchi(a, b);
}

int kortestz(unsigned long long a, unsigned long long b) {
  return __builtin_ia32_kortestzdi(a, b);
}

int ktestc(unsigned char a, unsigned char b) {
  return __builtin_ia32_ktestcqi(a, b);
}

int ktestz(unsigned int a, unsigned int b) {
  return __builtin_ia32_ktestzsi(a, b);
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
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     fn %[[VALUE___builtin_ia32_kortestchi:[0-9]+]] @__builtin_ia32_kortestchi(%[[VALUE0:[0-9]+]] <unnamed>: u16, %[[VALUE1:[0-9]+]] <unnamed>: u16) -> i32 [linkage=external] [memory=none];
// IR-NEXT:     fn %[[VALUE_kortestc:[0-9]+]] @kortestc(%[[VALUE_a:[0-9]+]] a: u16, %[[VALUE_b:[0-9]+]] b: u16) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return call<i32>(%[[VALUE___builtin_ia32_kortestchi]], read<u16>(%[[VALUE_a]]), read<u16>(%[[VALUE_b]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_kortestzdi:[0-9]+]] @__builtin_ia32_kortestzdi(%[[VALUE2:[0-9]+]] <unnamed>: u64, %[[VALUE3:[0-9]+]] <unnamed>: u64) -> i32 [linkage=external] [memory=none];
// IR-NEXT:     fn %[[VALUE_kortestz:[0-9]+]] @kortestz(%[[VALUE_a_2:[0-9]+]] a: u64, %[[VALUE_b_2:[0-9]+]] b: u64) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return call<i32>(%[[VALUE___builtin_ia32_kortestzdi]], read<u64>(%[[VALUE_a_2]]), read<u64>(%[[VALUE_b_2]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_ktestcqi:[0-9]+]] @__builtin_ia32_ktestcqi(%[[VALUE4:[0-9]+]] <unnamed>: u8, %[[VALUE5:[0-9]+]] <unnamed>: u8) -> i32 [linkage=external] [memory=none];
// IR-NEXT:     fn %[[VALUE_ktestc:[0-9]+]] @ktestc(%[[VALUE_a_3:[0-9]+]] a: u8, %[[VALUE_b_3:[0-9]+]] b: u8) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return call<i32>(%[[VALUE___builtin_ia32_ktestcqi]], read<u8>(%[[VALUE_a_3]]), read<u8>(%[[VALUE_b_3]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE___builtin_ia32_ktestzsi:[0-9]+]] @__builtin_ia32_ktestzsi(%[[VALUE6:[0-9]+]] <unnamed>: u32, %[[VALUE7:[0-9]+]] <unnamed>: u32) -> i32 [linkage=external] [memory=none];
// IR-NEXT:     fn %[[VALUE_ktestz:[0-9]+]] @ktestz(%[[VALUE_a_4:[0-9]+]] a: u32, %[[VALUE_b_4:[0-9]+]] b: u32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return call<i32>(%[[VALUE___builtin_ia32_ktestzsi]], read<u32>(%[[VALUE_a_4]]), read<u32>(%[[VALUE_b_4]]));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
