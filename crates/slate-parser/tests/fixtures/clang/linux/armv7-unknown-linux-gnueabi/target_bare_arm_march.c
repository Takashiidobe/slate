#if __ARM_ARCH == 8 && defined(__ARM_NEON) && __ARM_FP == 0xe && !defined(__ARM_PCS_VFP)
int armv8_softfp_abi;
#else
int unexpected;
#endif

// SLATE-FILECHECK-DEFINES SHORT
// SLATE-FILECHECK-PREFIX-ARGS SHORT -target=arm-linux-gnueabi -march=armv8-a
// SLATE-FILECHECK-DEFINES VENDOR
// SLATE-FILECHECK-PREFIX-ARGS VENDOR -target=arm-unknown-linux-gnueabi -march=armv8-a

// SLATE-FILECHECK-BEGIN SHORT
// SHORT: module {
// SHORT-NEXT:     target "armv7-unknown-linux-gnueabi" {
// SHORT-NEXT:         endian = little;
// SHORT-NEXT:         pointer [size=4, align=4];
// SHORT-NEXT:         stack_alignment = 8;
// SHORT-NEXT:         long_double = f64;
// SHORT-NEXT:         storage bool [size=1, align=1];
// SHORT-NEXT:         storage i8, u8 [size=1, align=1];
// SHORT-NEXT:         storage i16, u16 [size=2, align=2];
// SHORT-NEXT:         storage i32, u32 [size=4, align=4];
// SHORT-NEXT:         storage i64, u64 [size=8, align=8];
// SHORT-NEXT:         storage i128, u128 [size=16, align=8];
// SHORT-NEXT:         storage bf16 [size=2, align=2];
// SHORT-NEXT:         storage f16 [size=2, align=2];
// SHORT-NEXT:         storage f32 [size=4, align=4];
// SHORT-NEXT:         storage f64 [size=8, align=8];
// SHORT-NEXT:         storage f128 [size=16, align=16];
// SHORT-NEXT:         storage d32 [size=4, align=4];
// SHORT-NEXT:         storage d64 [size=8, align=8];
// SHORT-NEXT:         storage d128 [size=16, align=16];
// SHORT-NEXT:     }
// SHORT-NEXT:     atomic_layout = promote;
// SHORT-NEXT:     alloca [padding=0, align=8];
// SHORT-NEXT:     global %[[VALUE_armv8_softfp_abi:[0-9]+]] armv8_softfp_abi: i32 [storage=static] [linkage=external];
// SHORT-NEXT: }
// SLATE-FILECHECK-END SHORT
// SLATE-FILECHECK-BEGIN VENDOR
// VENDOR: module {
// VENDOR-NEXT:     target "armv7-unknown-linux-gnueabi" {
// VENDOR-NEXT:         endian = little;
// VENDOR-NEXT:         pointer [size=4, align=4];
// VENDOR-NEXT:         stack_alignment = 8;
// VENDOR-NEXT:         long_double = f64;
// VENDOR-NEXT:         storage bool [size=1, align=1];
// VENDOR-NEXT:         storage i8, u8 [size=1, align=1];
// VENDOR-NEXT:         storage i16, u16 [size=2, align=2];
// VENDOR-NEXT:         storage i32, u32 [size=4, align=4];
// VENDOR-NEXT:         storage i64, u64 [size=8, align=8];
// VENDOR-NEXT:         storage i128, u128 [size=16, align=8];
// VENDOR-NEXT:         storage bf16 [size=2, align=2];
// VENDOR-NEXT:         storage f16 [size=2, align=2];
// VENDOR-NEXT:         storage f32 [size=4, align=4];
// VENDOR-NEXT:         storage f64 [size=8, align=8];
// VENDOR-NEXT:         storage f128 [size=16, align=16];
// VENDOR-NEXT:         storage d32 [size=4, align=4];
// VENDOR-NEXT:         storage d64 [size=8, align=8];
// VENDOR-NEXT:         storage d128 [size=16, align=16];
// VENDOR-NEXT:     }
// VENDOR-NEXT:     atomic_layout = promote;
// VENDOR-NEXT:     alloca [padding=0, align=8];
// VENDOR-NEXT:     global %[[VALUE_armv8_softfp_abi:[0-9]+]] armv8_softfp_abi: i32 [storage=static] [linkage=external];
// VENDOR-NEXT: }
// SLATE-FILECHECK-END VENDOR
