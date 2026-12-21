// SLATE-FILECHECK-DEFINES GNU
// SLATE-FILECHECK-STD GNU gnu89
// SLATE-FILECHECK-DEFINES ISO
// SLATE-FILECHECK-STD ISO c99
// SLATE-FILECHECK-ARGS --dump-ir

inline int plain(void) { return 1; }
extern inline int external(void) { return 2; }
static inline int local(void) { return 3; }
extern int before(void);
inline int before(void) { return 4; }
inline int after(void) { return 5; }
extern int after(void);
extern inline __attribute__((gnu_inline)) int pinned(void) { return 6; }
inline __attribute__((always_inline)) int always(void) { return 7; }
__attribute__((noinline)) int never(void) { return 8; }
__declspec(dllexport) inline int exported(void) { return 9; }
int undecorated(void);
inline int undecorated(void) { return 10; }
inline int redeclared_plain(void);
int redeclared_plain(void) { return 11; }
__attribute__((always_inline)) int attribute_only(void) { return 12; }

#ifdef __GNUC_GNU_INLINE__
int macro_mode(void) { return 1; }
#else
int macro_mode(void) { return 2; }
#endif

// SLATE-FILECHECK-BEGIN GNU
// GNU: module {
// GNU-NEXT:     target "x86_64-pc-windows-msvc" {
// GNU-NEXT:         endian = little;
// GNU-NEXT:         pointer [size=8, align=8];
// GNU-NEXT:         stack_alignment = 16;
// GNU-NEXT:         long_double = f64;
// GNU-NEXT:         storage bool [size=1, align=1];
// GNU-NEXT:         storage i8, u8 [size=1, align=1];
// GNU-NEXT:         storage i16, u16 [size=2, align=2];
// GNU-NEXT:         storage i32, u32 [size=4, align=4];
// GNU-NEXT:         storage i64, u64 [size=8, align=8];
// GNU-NEXT:         storage i128, u128 [size=16, align=16];
// GNU-NEXT:         storage bf16 [size=2, align=2];
// GNU-NEXT:         storage f16 [size=2, align=2];
// GNU-NEXT:         storage f32 [size=4, align=4];
// GNU-NEXT:         storage f64 [size=8, align=8];
// GNU-NEXT:         storage f128 [size=16, align=16];
// GNU-NEXT:         storage d32 [size=4, align=4];
// GNU-NEXT:         storage d64 [size=8, align=8];
// GNU-NEXT:         storage d128 [size=16, align=16];
// GNU-NEXT:     }
// GNU-NEXT:     atomic_layout = promote;
// GNU-NEXT:     fn %[[VALUE_plain:[0-9]+]] @plain() -> i32 [linkage=external] [inline=hint] [definition=discardable] [fallthrough=ub_if_used] {
// GNU-NEXT:         return const<i32>(1);
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_external:[0-9]+]] @external() -> i32 [linkage=external] [inline=hint] [definition=weak_odr] [fallthrough=ub_if_used] {
// GNU-NEXT:         return const<i32>(2);
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_local:[0-9]+]] @local() -> i32 [linkage=internal] [inline=hint] [definition=emitted] [fallthrough=ub_if_used] {
// GNU-NEXT:         return const<i32>(3);
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_before:[0-9]+]] @before() -> i32 [linkage=external] [inline=hint] [definition=weak_odr] [fallthrough=ub_if_used] {
// GNU-NEXT:         return const<i32>(4);
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_after:[0-9]+]] @after() -> i32 [linkage=external] [inline=hint] [definition=weak_odr] [fallthrough=ub_if_used] {
// GNU-NEXT:         return const<i32>(5);
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_pinned:[0-9]+]] @pinned() -> i32 [linkage=external] [inline=hint] [definition=inline_only] [fallthrough=ub_if_used] {
// GNU-NEXT:         return const<i32>(6);
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_always:[0-9]+]] @always() -> i32 [linkage=external] [inline=always] [definition=discardable] [fallthrough=ub_if_used] {
// GNU-NEXT:         return const<i32>(7);
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_never:[0-9]+]] @never() -> i32 [linkage=external] [inline=never] [definition=emitted] [fallthrough=ub_if_used] {
// GNU-NEXT:         return const<i32>(8);
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_exported:[0-9]+]] @exported() -> i32 [linkage=external] [dllexport] [inline=hint] [definition=weak_odr] [fallthrough=ub_if_used] {
// GNU-NEXT:         return const<i32>(9);
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_undecorated:[0-9]+]] @undecorated() -> i32 [linkage=external] [inline=hint] [definition=discardable] [fallthrough=ub_if_used] {
// GNU-NEXT:         return const<i32>(10);
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_redeclared_plain:[0-9]+]] @redeclared_plain() -> i32 [linkage=external] [inline=hint] [definition=discardable] [fallthrough=ub_if_used] {
// GNU-NEXT:         return const<i32>(11);
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_attribute_only:[0-9]+]] @attribute_only() -> i32 [linkage=external] [inline=always] [definition=emitted] [fallthrough=ub_if_used] {
// GNU-NEXT:         return const<i32>(12);
// GNU-NEXT:     }
// GNU-NEXT:     fn %[[VALUE_macro_mode:[0-9]+]] @macro_mode() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// GNU-NEXT:         return const<i32>(2);
// GNU-NEXT:     }
// GNU-NEXT: }
// SLATE-FILECHECK-END GNU
// SLATE-FILECHECK-BEGIN ISO
// ISO: module {
// ISO-NEXT:     target "x86_64-pc-windows-msvc" {
// ISO-NEXT:         endian = little;
// ISO-NEXT:         pointer [size=8, align=8];
// ISO-NEXT:         stack_alignment = 16;
// ISO-NEXT:         long_double = f64;
// ISO-NEXT:         storage bool [size=1, align=1];
// ISO-NEXT:         storage i8, u8 [size=1, align=1];
// ISO-NEXT:         storage i16, u16 [size=2, align=2];
// ISO-NEXT:         storage i32, u32 [size=4, align=4];
// ISO-NEXT:         storage i64, u64 [size=8, align=8];
// ISO-NEXT:         storage i128, u128 [size=16, align=16];
// ISO-NEXT:         storage bf16 [size=2, align=2];
// ISO-NEXT:         storage f16 [size=2, align=2];
// ISO-NEXT:         storage f32 [size=4, align=4];
// ISO-NEXT:         storage f64 [size=8, align=8];
// ISO-NEXT:         storage f128 [size=16, align=16];
// ISO-NEXT:         storage d32 [size=4, align=4];
// ISO-NEXT:         storage d64 [size=8, align=8];
// ISO-NEXT:         storage d128 [size=16, align=16];
// ISO-NEXT:     }
// ISO-NEXT:     atomic_layout = promote;
// ISO-NEXT:     fn %[[VALUE_plain:[0-9]+]] @plain() -> i32 [linkage=external] [inline=hint] [definition=discardable] [fallthrough=ub_if_used] {
// ISO-NEXT:         return const<i32>(1);
// ISO-NEXT:     }
// ISO-NEXT:     fn %[[VALUE_external:[0-9]+]] @external() -> i32 [linkage=external] [inline=hint] [definition=weak_odr] [fallthrough=ub_if_used] {
// ISO-NEXT:         return const<i32>(2);
// ISO-NEXT:     }
// ISO-NEXT:     fn %[[VALUE_local:[0-9]+]] @local() -> i32 [linkage=internal] [inline=hint] [definition=emitted] [fallthrough=ub_if_used] {
// ISO-NEXT:         return const<i32>(3);
// ISO-NEXT:     }
// ISO-NEXT:     fn %[[VALUE_before:[0-9]+]] @before() -> i32 [linkage=external] [inline=hint] [definition=weak_odr] [fallthrough=ub_if_used] {
// ISO-NEXT:         return const<i32>(4);
// ISO-NEXT:     }
// ISO-NEXT:     fn %[[VALUE_after:[0-9]+]] @after() -> i32 [linkage=external] [inline=hint] [definition=weak_odr] [fallthrough=ub_if_used] {
// ISO-NEXT:         return const<i32>(5);
// ISO-NEXT:     }
// ISO-NEXT:     fn %[[VALUE_pinned:[0-9]+]] @pinned() -> i32 [linkage=external] [inline=hint] [definition=inline_only] [fallthrough=ub_if_used] {
// ISO-NEXT:         return const<i32>(6);
// ISO-NEXT:     }
// ISO-NEXT:     fn %[[VALUE_always:[0-9]+]] @always() -> i32 [linkage=external] [inline=always] [definition=discardable] [fallthrough=ub_if_used] {
// ISO-NEXT:         return const<i32>(7);
// ISO-NEXT:     }
// ISO-NEXT:     fn %[[VALUE_never:[0-9]+]] @never() -> i32 [linkage=external] [inline=never] [definition=emitted] [fallthrough=ub_if_used] {
// ISO-NEXT:         return const<i32>(8);
// ISO-NEXT:     }
// ISO-NEXT:     fn %[[VALUE_exported:[0-9]+]] @exported() -> i32 [linkage=external] [dllexport] [inline=hint] [definition=weak_odr] [fallthrough=ub_if_used] {
// ISO-NEXT:         return const<i32>(9);
// ISO-NEXT:     }
// ISO-NEXT:     fn %[[VALUE_undecorated:[0-9]+]] @undecorated() -> i32 [linkage=external] [inline=hint] [definition=discardable] [fallthrough=ub_if_used] {
// ISO-NEXT:         return const<i32>(10);
// ISO-NEXT:     }
// ISO-NEXT:     fn %[[VALUE_redeclared_plain:[0-9]+]] @redeclared_plain() -> i32 [linkage=external] [inline=hint] [definition=discardable] [fallthrough=ub_if_used] {
// ISO-NEXT:         return const<i32>(11);
// ISO-NEXT:     }
// ISO-NEXT:     fn %[[VALUE_attribute_only:[0-9]+]] @attribute_only() -> i32 [linkage=external] [inline=always] [definition=emitted] [fallthrough=ub_if_used] {
// ISO-NEXT:         return const<i32>(12);
// ISO-NEXT:     }
// ISO-NEXT:     fn %[[VALUE_macro_mode:[0-9]+]] @macro_mode() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// ISO-NEXT:         return const<i32>(2);
// ISO-NEXT:     }
// ISO-NEXT: }
// SLATE-FILECHECK-END ISO
