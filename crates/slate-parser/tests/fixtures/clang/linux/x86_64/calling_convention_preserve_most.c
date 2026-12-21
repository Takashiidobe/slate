// SLATE-FILECHECK-DEFINES DEFINITION DEFINITION
// SLATE-FILECHECK-DEFINES TYPEDEF TYPEDEF
// SLATE-FILECHECK-DEFINES POINTER POINTER
// SLATE-FILECHECK-DEFINES SCOPED SCOPED
// SLATE-FILECHECK-ARGS -std=c23 --dump-ir --compact-ir

#if defined(DEFINITION)
__attribute__((preserve_most)) int callback(int x) { return x; }
#elif defined(TYPEDEF)
typedef __attribute__((__preserve_most__)) int callback(int x);
#elif defined(POINTER)
typedef int (__attribute__((preserve_most)) *callback)(int);
#elif defined(SCOPED)
[[clang::preserve_most]] int callback(int x);
#endif

// SLATE-FILECHECK-BEGIN DEFINITION
// DEFINITION: module {
// DEFINITION-NEXT:     target "x86_64-unknown-linux-gnu" {
// DEFINITION-NEXT:         endian = little;
// DEFINITION-NEXT:         pointer [size=8, align=8];
// DEFINITION-NEXT:         stack_alignment = 16;
// DEFINITION-NEXT:         long_double = f80;
// DEFINITION-NEXT:         storage bool [size=1, align=1];
// DEFINITION-NEXT:         storage i8, u8 [size=1, align=1];
// DEFINITION-NEXT:         storage i16, u16 [size=2, align=2];
// DEFINITION-NEXT:         storage i32, u32 [size=4, align=4];
// DEFINITION-NEXT:         storage i64, u64 [size=8, align=8];
// DEFINITION-NEXT:         storage i128, u128 [size=16, align=16];
// DEFINITION-NEXT:         storage bf16 [size=2, align=2];
// DEFINITION-NEXT:         storage f16 [size=2, align=2];
// DEFINITION-NEXT:         storage f32 [size=4, align=4];
// DEFINITION-NEXT:         storage f64 [size=8, align=8];
// DEFINITION-NEXT:         storage f80 [size=16, align=16];
// DEFINITION-NEXT:         storage f128 [size=16, align=16];
// DEFINITION-NEXT:         storage d32 [size=4, align=4];
// DEFINITION-NEXT:         storage d64 [size=8, align=8];
// DEFINITION-NEXT:         storage d128 [size=16, align=16];
// DEFINITION-NEXT:     }
// DEFINITION-NEXT:     atomic_layout = promote;
// DEFINITION-NEXT:     fn %[[VALUE_callback:[0-9]+]] @callback(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [abi=sysv64 preserve_most(scalar) -> scalar] [fallthrough=ub_if_used] {
// DEFINITION-NEXT:         return read<i32>(%[[VALUE_x]]);
// DEFINITION-NEXT:     }
// DEFINITION-NEXT: }
// SLATE-FILECHECK-END DEFINITION
// SLATE-FILECHECK-BEGIN TYPEDEF
// TYPEDEF: module {
// TYPEDEF-NEXT:     target "x86_64-unknown-linux-gnu" {
// TYPEDEF-NEXT:         endian = little;
// TYPEDEF-NEXT:         pointer [size=8, align=8];
// TYPEDEF-NEXT:         stack_alignment = 16;
// TYPEDEF-NEXT:         long_double = f80;
// TYPEDEF-NEXT:         storage bool [size=1, align=1];
// TYPEDEF-NEXT:         storage i8, u8 [size=1, align=1];
// TYPEDEF-NEXT:         storage i16, u16 [size=2, align=2];
// TYPEDEF-NEXT:         storage i32, u32 [size=4, align=4];
// TYPEDEF-NEXT:         storage i64, u64 [size=8, align=8];
// TYPEDEF-NEXT:         storage i128, u128 [size=16, align=16];
// TYPEDEF-NEXT:         storage bf16 [size=2, align=2];
// TYPEDEF-NEXT:         storage f16 [size=2, align=2];
// TYPEDEF-NEXT:         storage f32 [size=4, align=4];
// TYPEDEF-NEXT:         storage f64 [size=8, align=8];
// TYPEDEF-NEXT:         storage f80 [size=16, align=16];
// TYPEDEF-NEXT:         storage f128 [size=16, align=16];
// TYPEDEF-NEXT:         storage d32 [size=4, align=4];
// TYPEDEF-NEXT:         storage d64 [size=8, align=8];
// TYPEDEF-NEXT:         storage d128 [size=16, align=16];
// TYPEDEF-NEXT:     }
// TYPEDEF-NEXT:     atomic_layout = promote;
// TYPEDEF-NEXT:     type @type[[TYPE_callback:[0-9]+]] callback = fn preserve_most(i32) -> i32;
// TYPEDEF-NEXT: }
// SLATE-FILECHECK-END TYPEDEF
// SLATE-FILECHECK-BEGIN POINTER
// POINTER: module {
// POINTER-NEXT:     target "x86_64-unknown-linux-gnu" {
// POINTER-NEXT:         endian = little;
// POINTER-NEXT:         pointer [size=8, align=8];
// POINTER-NEXT:         stack_alignment = 16;
// POINTER-NEXT:         long_double = f80;
// POINTER-NEXT:         storage bool [size=1, align=1];
// POINTER-NEXT:         storage i8, u8 [size=1, align=1];
// POINTER-NEXT:         storage i16, u16 [size=2, align=2];
// POINTER-NEXT:         storage i32, u32 [size=4, align=4];
// POINTER-NEXT:         storage i64, u64 [size=8, align=8];
// POINTER-NEXT:         storage i128, u128 [size=16, align=16];
// POINTER-NEXT:         storage bf16 [size=2, align=2];
// POINTER-NEXT:         storage f16 [size=2, align=2];
// POINTER-NEXT:         storage f32 [size=4, align=4];
// POINTER-NEXT:         storage f64 [size=8, align=8];
// POINTER-NEXT:         storage f80 [size=16, align=16];
// POINTER-NEXT:         storage f128 [size=16, align=16];
// POINTER-NEXT:         storage d32 [size=4, align=4];
// POINTER-NEXT:         storage d64 [size=8, align=8];
// POINTER-NEXT:         storage d128 [size=16, align=16];
// POINTER-NEXT:     }
// POINTER-NEXT:     atomic_layout = promote;
// POINTER-NEXT:     type @type[[TYPE_callback:[0-9]+]] callback = ptr<fn preserve_most(i32) -> i32>;
// POINTER-NEXT: }
// SLATE-FILECHECK-END POINTER
// SLATE-FILECHECK-BEGIN SCOPED
// SCOPED: module {
// SCOPED-NEXT:     target "x86_64-unknown-linux-gnu" {
// SCOPED-NEXT:         endian = little;
// SCOPED-NEXT:         pointer [size=8, align=8];
// SCOPED-NEXT:         stack_alignment = 16;
// SCOPED-NEXT:         long_double = f80;
// SCOPED-NEXT:         storage bool [size=1, align=1];
// SCOPED-NEXT:         storage i8, u8 [size=1, align=1];
// SCOPED-NEXT:         storage i16, u16 [size=2, align=2];
// SCOPED-NEXT:         storage i32, u32 [size=4, align=4];
// SCOPED-NEXT:         storage i64, u64 [size=8, align=8];
// SCOPED-NEXT:         storage i128, u128 [size=16, align=16];
// SCOPED-NEXT:         storage bf16 [size=2, align=2];
// SCOPED-NEXT:         storage f16 [size=2, align=2];
// SCOPED-NEXT:         storage f32 [size=4, align=4];
// SCOPED-NEXT:         storage f64 [size=8, align=8];
// SCOPED-NEXT:         storage f80 [size=16, align=16];
// SCOPED-NEXT:         storage f128 [size=16, align=16];
// SCOPED-NEXT:         storage d32 [size=4, align=4];
// SCOPED-NEXT:         storage d64 [size=8, align=8];
// SCOPED-NEXT:         storage d128 [size=16, align=16];
// SCOPED-NEXT:     }
// SCOPED-NEXT:     atomic_layout = promote;
// SCOPED-NEXT:     fn %[[VALUE_callback:[0-9]+]] @callback(%[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [abi=sysv64 preserve_most(scalar) -> scalar];
// SCOPED-NEXT: }
// SLATE-FILECHECK-END SCOPED
