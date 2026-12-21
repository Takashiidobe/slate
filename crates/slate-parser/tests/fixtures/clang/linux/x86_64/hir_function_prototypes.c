#include <stddef.h>
void release(void *p);
__attribute__((malloc(release, 1), alloc_size(1), aligned(16))) void *make(size_t n);
__attribute__((malloc(__builtin_free))) void *make2(size_t n);
__attribute__((noreturn, cold)) void die(void);
__attribute__((target("avx2"))) int vec(int);
__attribute__((target("avx2"))) int vec(int x) { return x + 1; }
inline int twice(int x);
__attribute__((const, aligned(8))) int pure_fn(int);
__attribute__((const, aligned(8))) int pure_fn(int);
__attribute__((nonnull)) int not_a_function_ptr;
static __attribute__((always_inline)) inline int hint(int x) { return x; }
__attribute__((weakref("make"))) static void *alias_make(size_t);
int user(int n) {
    extern int vec(int) __attribute__((cold));
    void *p = make((size_t)n);
    release(p);
    return vec(n) + hint(n) + pure_fn(n) + twice(n);
}
int twice(int x) { return x * 2; }

// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS -std=gnu17 --dump-ir --show-metadata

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
// IR-NEXT:     type @type[[TYPE_size_t:[0-9]+]] size_t = u64 [c="unsigned long"];
// IR-NEXT:     global %[[VALUE_not_a_function_ptr:[0-9]+]] not_a_function_ptr: i32 [storage=static] [linkage=external] [c="int"] [c_attributes="[NonNull([])]"];
// IR-NEXT:     fn %[[VALUE_release:[0-9]+]] @release(%[[VALUE_p:[0-9]+]] p: ptr<void> [c="void *"]) -> void [linkage=external] [c="void(void *)"];
// IR-NEXT:     fn %[[VALUE_make:[0-9]+]] @make(%[[VALUE_n:[0-9]+]] n: u64 [c="size_t"] [c_canon="unsigned long"] [typedef_chain="size_t"]) -> ptr<void> [linkage=external] [deallocator=%[[VALUE_release]], argument=0] [c="void *(size_t)"] [c_canon="void *(unsigned long)"] [c_attributes="[Malloc { deallocator: Some(Identifier(\"release\")), argument: Some(IntegerLiteral(IntegerLiteral { value: 1, radix: Decimal, suffix: IntegerSuffix { unsigned: false, size: None }, spelling: \"1\" })) }, AllocSize([IntegerLiteral(IntegerLiteral { value: 1, radix: Decimal, suffix: IntegerSuffix { unsigned: false, size: None }, spelling: \"1\" })]), Aligned(IntegerLiteral(IntegerLiteral { value: 16, radix: Decimal, suffix: IntegerSuffix { unsigned: false, size: None }, spelling: \"16\" }))]"];
// IR-NEXT:     fn %[[VALUE___builtin_free:[0-9]+]] @__builtin_free(%[[VALUE0:[0-9]+]] <unnamed>: ptr<void>) -> void [linkage=external] [c_builtin="__builtin_free"] [c_builtin_kind="builtin"] [c_builtin_library="free"];
// IR-NEXT:     fn %[[VALUE_make2:[0-9]+]] @make2(%[[VALUE_n_2:[0-9]+]] n: u64 [c="size_t"] [c_canon="unsigned long"] [typedef_chain="size_t"]) -> ptr<void> [linkage=external] [deallocator=%[[VALUE___builtin_free]], argument=0] [c="void *(size_t)"] [c_canon="void *(unsigned long)"] [c_attributes="[Malloc { deallocator: Some(Identifier(\"__builtin_free\")), argument: None }]"];
// IR-NEXT:     fn %[[VALUE_die:[0-9]+]] @die() -> void [linkage=external] [noreturn] [cold] [c="void(void)"] [c_attributes="[NoReturn, Cold]"];
// IR-NEXT:     fn %[[VALUE_vec:[0-9]+]] @vec(%[[VALUE_x:[0-9]+]] x: i32 [c="int"]) -> i32 [linkage=external] [cold] [target=+avx2] [fallthrough=ub_if_used] [c="int(int)"] [c_attributes="[Target(\"avx2\"), Cold]"] {
// IR-NEXT:         return add<i32, overflow=ub>(read<i32>(%[[VALUE_x]]), const<i32>(1));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_twice:[0-9]+]] @twice(%[[VALUE_x_2:[0-9]+]] x: i32 [c="int"]) -> i32 [linkage=external] [inline=hint] [definition=emitted] [fallthrough=ub_if_used] [c="int(int)"] {
// IR-NEXT:         return mul<i32, overflow=ub>(read<i32>(%[[VALUE_x_2]]), const<i32>(2));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_pure_fn:[0-9]+]] @pure_fn(%[[VALUE1:[0-9]+]] <unnamed>: i32 [c="int"]) -> i32 [linkage=external] [memory=none] [c="int(int)"] [c_attributes="[Const, Aligned(IntegerLiteral(IntegerLiteral { value: 8, radix: Decimal, suffix: IntegerSuffix { unsigned: false, size: None }, spelling: \"8\" })), Aligned(IntegerLiteral(IntegerLiteral { value: 8, radix: Decimal, suffix: IntegerSuffix { unsigned: false, size: None }, spelling: \"8\" }))]"];
// IR-NEXT:     fn %[[VALUE_hint:[0-9]+]] @hint(%[[VALUE_x_3:[0-9]+]] x: i32 [c="int"]) -> i32 [linkage=internal] [inline=always] [definition=emitted] [fallthrough=ub_if_used] [c_storage="static"] [c_return="int"] [c="int(int)"] [c_attributes="[AlwaysInline]"] {
// IR-NEXT:         return read<i32>(%[[VALUE_x_3]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_alias_make:[0-9]+]] @alias_make(%[[VALUE2:[0-9]+]] <unnamed>: u64 [c="size_t"] [c_canon="unsigned long"] [typedef_chain="size_t"]) -> ptr<void> [linkage=internal] [weakref="make"] [c="void *(size_t)"] [c_canon="void *(unsigned long)"] [c_attributes="[WeakRef(Some(\"make\"))]"];
// IR-NEXT:     fn %[[VALUE_user:[0-9]+]] @user(%[[VALUE_n_3:[0-9]+]] n: i32 [c="int"]) -> i32 [linkage=external] [fallthrough=ub_if_used] [c_storage="none"] [c_return="int"] [c="int(int)"] {
// IR-NEXT:         let %[[VALUE_p_2:[0-9]+]] p: ptr<void> [storage=automatic] = call<ptr<void>, signature=fn(u64) -> ptr<void>>(%[[VALUE_make]], reinterpret<u64, reason=explicit, fits=unknown>(widen<i64, reason=explicit>(read<i32>(%[[VALUE_n_3]]))) [c="size_t"]) [c="void *"];
// IR-NEXT:         call<void, signature=fn(ptr<void>) -> void>(%[[VALUE_release]], read<ptr<void>>(%[[VALUE_p_2]]));
// IR-NEXT:         return add<i32, overflow=ub>(add<i32, overflow=ub>(add<i32, overflow=ub>(call<i32, signature=fn(i32) -> i32>(%[[VALUE_vec]], read<i32>(%[[VALUE_n_3]])), call<i32, signature=fn(i32) -> i32>(%[[VALUE_hint]], read<i32>(%[[VALUE_n_3]]))), call<i32, signature=fn(i32) -> i32>(%[[VALUE_pure_fn]], read<i32>(%[[VALUE_n_3]]))), call<i32, signature=fn(i32) -> i32>(%[[VALUE_twice]], read<i32>(%[[VALUE_n_3]])));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
