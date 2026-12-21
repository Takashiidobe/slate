// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES ARMV7VE
// SLATE-FILECHECK-PREFIX-ARGS ARMV7VE -march=armv7ve
// SLATE-FILECHECK-DEFINES V8-NOCRYPTO
// SLATE-FILECHECK-PREFIX-ARGS V8-NOCRYPTO -march=armv8-a+nocrypto
// SLATE-FILECHECK-DEFINES V82-FP16
// SLATE-FILECHECK-PREFIX-ARGS V82-FP16 -march=armv8.2-a+fp16
// SLATE-FILECHECK-DEFINES V82-DOTPROD
// SLATE-FILECHECK-PREFIX-ARGS V82-DOTPROD -march=armv8.2-a+dotprod
// SLATE-FILECHECK-DEFINES V86-I8MM-BF16
// SLATE-FILECHECK-PREFIX-ARGS V86-I8MM-BF16 -march=armv8.6-a+i8mm+bf16
#ifdef __ARM_ARCH_7VE__
int has_7ve;
#endif
#ifdef __ARM_ARCH_8_2A__
int has_8_2a;
#endif
#ifdef __ARM_ARCH_8_6A__
int has_8_6a;
#endif
#ifdef __ARM_FEATURE_IDIV
int has_idiv;
#endif
#ifdef __ARM_FEATURE_CRC32
int has_crc32;
#endif
#ifdef __ARM_FEATURE_CRYPTO
int has_crypto;
#endif
#ifdef __ARM_FEATURE_FP16_VECTOR_ARITHMETIC
int has_fp16;
#endif
#ifdef __ARM_FEATURE_DOTPROD
int has_dotprod;
#endif
#ifdef __ARM_FEATURE_MATMUL_INT8
int has_i8mm;
#endif
#ifdef __ARM_FEATURE_BF16_VECTOR_ARITHMETIC
int has_bf16;
#endif

// SLATE-FILECHECK-BEGIN ARMV7VE
// ARMV7VE: module {
// ARMV7VE-NEXT:     target "armv7-unknown-linux-gnueabihf" {
// ARMV7VE-NEXT:         endian = little;
// ARMV7VE-NEXT:         pointer [size=4, align=4];
// ARMV7VE-NEXT:         stack_alignment = 8;
// ARMV7VE-NEXT:         long_double = f64;
// ARMV7VE-NEXT:         storage bool [size=1, align=1];
// ARMV7VE-NEXT:         storage i8, u8 [size=1, align=1];
// ARMV7VE-NEXT:         storage i16, u16 [size=2, align=2];
// ARMV7VE-NEXT:         storage i32, u32 [size=4, align=4];
// ARMV7VE-NEXT:         storage i64, u64 [size=8, align=8];
// ARMV7VE-NEXT:         storage i128, u128 [size=16, align=8];
// ARMV7VE-NEXT:         storage bf16 [size=2, align=2];
// ARMV7VE-NEXT:         storage f16 [size=2, align=2];
// ARMV7VE-NEXT:         storage f32 [size=4, align=4];
// ARMV7VE-NEXT:         storage f64 [size=8, align=8];
// ARMV7VE-NEXT:         storage f128 [size=16, align=16];
// ARMV7VE-NEXT:         storage d32 [size=4, align=4];
// ARMV7VE-NEXT:         storage d64 [size=8, align=8];
// ARMV7VE-NEXT:         storage d128 [size=16, align=16];
// ARMV7VE-NEXT:     }
// ARMV7VE-NEXT:     atomic_layout = promote;
// ARMV7VE-NEXT:     alloca [padding=0, align=8];
// ARMV7VE-NEXT:     global %[[VALUE_has_7ve:[0-9]+]] has_7ve: i32 [storage=static] [linkage=external];
// ARMV7VE-NEXT:     global %[[VALUE_has_idiv:[0-9]+]] has_idiv: i32 [storage=static] [linkage=external];
// ARMV7VE-NEXT: }
// SLATE-FILECHECK-END ARMV7VE
// SLATE-FILECHECK-BEGIN V8-NOCRYPTO
// V8-NOCRYPTO: module {
// V8-NOCRYPTO-NEXT:     target "armv7-unknown-linux-gnueabihf" {
// V8-NOCRYPTO-NEXT:         endian = little;
// V8-NOCRYPTO-NEXT:         pointer [size=4, align=4];
// V8-NOCRYPTO-NEXT:         stack_alignment = 8;
// V8-NOCRYPTO-NEXT:         long_double = f64;
// V8-NOCRYPTO-NEXT:         storage bool [size=1, align=1];
// V8-NOCRYPTO-NEXT:         storage i8, u8 [size=1, align=1];
// V8-NOCRYPTO-NEXT:         storage i16, u16 [size=2, align=2];
// V8-NOCRYPTO-NEXT:         storage i32, u32 [size=4, align=4];
// V8-NOCRYPTO-NEXT:         storage i64, u64 [size=8, align=8];
// V8-NOCRYPTO-NEXT:         storage i128, u128 [size=16, align=8];
// V8-NOCRYPTO-NEXT:         storage bf16 [size=2, align=2];
// V8-NOCRYPTO-NEXT:         storage f16 [size=2, align=2];
// V8-NOCRYPTO-NEXT:         storage f32 [size=4, align=4];
// V8-NOCRYPTO-NEXT:         storage f64 [size=8, align=8];
// V8-NOCRYPTO-NEXT:         storage f128 [size=16, align=16];
// V8-NOCRYPTO-NEXT:         storage d32 [size=4, align=4];
// V8-NOCRYPTO-NEXT:         storage d64 [size=8, align=8];
// V8-NOCRYPTO-NEXT:         storage d128 [size=16, align=16];
// V8-NOCRYPTO-NEXT:     }
// V8-NOCRYPTO-NEXT:     atomic_layout = promote;
// V8-NOCRYPTO-NEXT:     alloca [padding=0, align=8];
// V8-NOCRYPTO-NEXT:     global %[[VALUE_has_idiv:[0-9]+]] has_idiv: i32 [storage=static] [linkage=external];
// V8-NOCRYPTO-NEXT:     global %[[VALUE_has_crc32:[0-9]+]] has_crc32: i32 [storage=static] [linkage=external];
// V8-NOCRYPTO-NEXT: }
// SLATE-FILECHECK-END V8-NOCRYPTO
// SLATE-FILECHECK-BEGIN V82-FP16
// V82-FP16: module {
// V82-FP16-NEXT:     target "armv7-unknown-linux-gnueabihf" {
// V82-FP16-NEXT:         endian = little;
// V82-FP16-NEXT:         pointer [size=4, align=4];
// V82-FP16-NEXT:         stack_alignment = 8;
// V82-FP16-NEXT:         long_double = f64;
// V82-FP16-NEXT:         storage bool [size=1, align=1];
// V82-FP16-NEXT:         storage i8, u8 [size=1, align=1];
// V82-FP16-NEXT:         storage i16, u16 [size=2, align=2];
// V82-FP16-NEXT:         storage i32, u32 [size=4, align=4];
// V82-FP16-NEXT:         storage i64, u64 [size=8, align=8];
// V82-FP16-NEXT:         storage i128, u128 [size=16, align=8];
// V82-FP16-NEXT:         storage bf16 [size=2, align=2];
// V82-FP16-NEXT:         storage f16 [size=2, align=2];
// V82-FP16-NEXT:         storage f32 [size=4, align=4];
// V82-FP16-NEXT:         storage f64 [size=8, align=8];
// V82-FP16-NEXT:         storage f128 [size=16, align=16];
// V82-FP16-NEXT:         storage d32 [size=4, align=4];
// V82-FP16-NEXT:         storage d64 [size=8, align=8];
// V82-FP16-NEXT:         storage d128 [size=16, align=16];
// V82-FP16-NEXT:     }
// V82-FP16-NEXT:     atomic_layout = promote;
// V82-FP16-NEXT:     alloca [padding=0, align=8];
// V82-FP16-NEXT:     global %[[VALUE_has_8_2a:[0-9]+]] has_8_2a: i32 [storage=static] [linkage=external];
// V82-FP16-NEXT:     global %[[VALUE_has_idiv:[0-9]+]] has_idiv: i32 [storage=static] [linkage=external];
// V82-FP16-NEXT:     global %[[VALUE_has_crc32:[0-9]+]] has_crc32: i32 [storage=static] [linkage=external];
// V82-FP16-NEXT:     global %[[VALUE_has_crypto:[0-9]+]] has_crypto: i32 [storage=static] [linkage=external];
// V82-FP16-NEXT:     global %[[VALUE_has_fp16:[0-9]+]] has_fp16: i32 [storage=static] [linkage=external];
// V82-FP16-NEXT: }
// SLATE-FILECHECK-END V82-FP16
// SLATE-FILECHECK-BEGIN V82-DOTPROD
// V82-DOTPROD: module {
// V82-DOTPROD-NEXT:     target "armv7-unknown-linux-gnueabihf" {
// V82-DOTPROD-NEXT:         endian = little;
// V82-DOTPROD-NEXT:         pointer [size=4, align=4];
// V82-DOTPROD-NEXT:         stack_alignment = 8;
// V82-DOTPROD-NEXT:         long_double = f64;
// V82-DOTPROD-NEXT:         storage bool [size=1, align=1];
// V82-DOTPROD-NEXT:         storage i8, u8 [size=1, align=1];
// V82-DOTPROD-NEXT:         storage i16, u16 [size=2, align=2];
// V82-DOTPROD-NEXT:         storage i32, u32 [size=4, align=4];
// V82-DOTPROD-NEXT:         storage i64, u64 [size=8, align=8];
// V82-DOTPROD-NEXT:         storage i128, u128 [size=16, align=8];
// V82-DOTPROD-NEXT:         storage bf16 [size=2, align=2];
// V82-DOTPROD-NEXT:         storage f16 [size=2, align=2];
// V82-DOTPROD-NEXT:         storage f32 [size=4, align=4];
// V82-DOTPROD-NEXT:         storage f64 [size=8, align=8];
// V82-DOTPROD-NEXT:         storage f128 [size=16, align=16];
// V82-DOTPROD-NEXT:         storage d32 [size=4, align=4];
// V82-DOTPROD-NEXT:         storage d64 [size=8, align=8];
// V82-DOTPROD-NEXT:         storage d128 [size=16, align=16];
// V82-DOTPROD-NEXT:     }
// V82-DOTPROD-NEXT:     atomic_layout = promote;
// V82-DOTPROD-NEXT:     alloca [padding=0, align=8];
// V82-DOTPROD-NEXT:     global %[[VALUE_has_8_2a:[0-9]+]] has_8_2a: i32 [storage=static] [linkage=external];
// V82-DOTPROD-NEXT:     global %[[VALUE_has_idiv:[0-9]+]] has_idiv: i32 [storage=static] [linkage=external];
// V82-DOTPROD-NEXT:     global %[[VALUE_has_crc32:[0-9]+]] has_crc32: i32 [storage=static] [linkage=external];
// V82-DOTPROD-NEXT:     global %[[VALUE_has_crypto:[0-9]+]] has_crypto: i32 [storage=static] [linkage=external];
// V82-DOTPROD-NEXT:     global %[[VALUE_has_dotprod:[0-9]+]] has_dotprod: i32 [storage=static] [linkage=external];
// V82-DOTPROD-NEXT: }
// SLATE-FILECHECK-END V82-DOTPROD
// SLATE-FILECHECK-BEGIN V86-I8MM-BF16
// V86-I8MM-BF16: module {
// V86-I8MM-BF16-NEXT:     target "armv7-unknown-linux-gnueabihf" {
// V86-I8MM-BF16-NEXT:         endian = little;
// V86-I8MM-BF16-NEXT:         pointer [size=4, align=4];
// V86-I8MM-BF16-NEXT:         stack_alignment = 8;
// V86-I8MM-BF16-NEXT:         long_double = f64;
// V86-I8MM-BF16-NEXT:         storage bool [size=1, align=1];
// V86-I8MM-BF16-NEXT:         storage i8, u8 [size=1, align=1];
// V86-I8MM-BF16-NEXT:         storage i16, u16 [size=2, align=2];
// V86-I8MM-BF16-NEXT:         storage i32, u32 [size=4, align=4];
// V86-I8MM-BF16-NEXT:         storage i64, u64 [size=8, align=8];
// V86-I8MM-BF16-NEXT:         storage i128, u128 [size=16, align=8];
// V86-I8MM-BF16-NEXT:         storage bf16 [size=2, align=2];
// V86-I8MM-BF16-NEXT:         storage f16 [size=2, align=2];
// V86-I8MM-BF16-NEXT:         storage f32 [size=4, align=4];
// V86-I8MM-BF16-NEXT:         storage f64 [size=8, align=8];
// V86-I8MM-BF16-NEXT:         storage f128 [size=16, align=16];
// V86-I8MM-BF16-NEXT:         storage d32 [size=4, align=4];
// V86-I8MM-BF16-NEXT:         storage d64 [size=8, align=8];
// V86-I8MM-BF16-NEXT:         storage d128 [size=16, align=16];
// V86-I8MM-BF16-NEXT:     }
// V86-I8MM-BF16-NEXT:     atomic_layout = promote;
// V86-I8MM-BF16-NEXT:     alloca [padding=0, align=8];
// V86-I8MM-BF16-NEXT:     global %[[VALUE_has_8_6a:[0-9]+]] has_8_6a: i32 [storage=static] [linkage=external];
// V86-I8MM-BF16-NEXT:     global %[[VALUE_has_idiv:[0-9]+]] has_idiv: i32 [storage=static] [linkage=external];
// V86-I8MM-BF16-NEXT:     global %[[VALUE_has_crc32:[0-9]+]] has_crc32: i32 [storage=static] [linkage=external];
// V86-I8MM-BF16-NEXT:     global %[[VALUE_has_crypto:[0-9]+]] has_crypto: i32 [storage=static] [linkage=external];
// V86-I8MM-BF16-NEXT:     global %[[VALUE_has_dotprod:[0-9]+]] has_dotprod: i32 [storage=static] [linkage=external];
// V86-I8MM-BF16-NEXT:     global %[[VALUE_has_i8mm:[0-9]+]] has_i8mm: i32 [storage=static] [linkage=external];
// V86-I8MM-BF16-NEXT:     global %[[VALUE_has_bf16:[0-9]+]] has_bf16: i32 [storage=static] [linkage=external];
// V86-I8MM-BF16-NEXT: }
// SLATE-FILECHECK-END V86-I8MM-BF16
