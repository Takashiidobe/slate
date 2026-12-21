// SLATE-FILECHECK-DEFINES O2
// SLATE-FILECHECK-ARGS --dump-ir
// SLATE-FILECHECK-PREFIX-ARGS O2 -O2
#include <stdbool.h>

bool use_ng = true;

__attribute__((noinline, pure)) static bool lpa2_enabled(void) {
    return use_ng;
}

#define MAYBE_NG (use_ng ? 2048UL : 0UL)
#define MAYBE_SHARED (lpa2_enabled() ? 0UL : 0x300UL)
#define PROT (3UL | MAYBE_NG | MAYBE_SHARED | (1UL << 54) | (1UL << 6))
#define INDEX(prot) (((((prot) >> 54) & 1) << 1) | (((prot) >> 6) & 1))

static long permissions(void) {
    long out;
    __asm__("mov %0, %1" : "=r"(out) : "i"((0x5UL & 0xfUL) << (INDEX(PROT) * 4)));
    return out;
}

static inline __attribute__((always_inline)) bool cap_possible(const unsigned int cap) {
    return cap != 7;
}

static inline __attribute__((always_inline)) bool has_cap(const unsigned long cap) {
    if (!cap_possible(cap))
        return false;
    __asm__ goto("b %l[yes]\n\t// cap %0" : : "i"(cap) : : yes);
    return false;
yes:
    return true;
}

static inline __attribute__((always_inline)) bool finalized(void) {
    return has_cap(0);
}

static inline __attribute__((always_inline)) bool final_cap(int num) {
    if (finalized())
        return has_cap(num);
    return false;
}

static inline bool dead_cap_path(void) {
    return 0 && final_cap(2);
}

int f(void) {
    return (int)permissions() + final_cap(3) + dead_cap_path();
}

// SLATE-FILECHECK-BEGIN O2
// O2: module {
// O2-NEXT:     target "aarch64-unknown-linux-gnu" {
// O2-NEXT:         endian = little;
// O2-NEXT:         pointer [size=8, align=8];
// O2-NEXT:         stack_alignment = 16;
// O2-NEXT:         long_double = f128;
// O2-NEXT:         storage bool [size=1, align=1];
// O2-NEXT:         storage i8, u8 [size=1, align=1];
// O2-NEXT:         storage i16, u16 [size=2, align=2];
// O2-NEXT:         storage i32, u32 [size=4, align=4];
// O2-NEXT:         storage i64, u64 [size=8, align=8];
// O2-NEXT:         storage i128, u128 [size=16, align=16];
// O2-NEXT:         storage bf16 [size=2, align=2];
// O2-NEXT:         storage f16 [size=2, align=2];
// O2-NEXT:         storage f32 [size=4, align=4];
// O2-NEXT:         storage f64 [size=8, align=8];
// O2-NEXT:         storage f128 [size=16, align=16];
// O2-NEXT:         storage d32 [size=4, align=4];
// O2-NEXT:         storage d64 [size=8, align=8];
// O2-NEXT:         storage d128 [size=16, align=16];
// O2-NEXT:     }
// O2-NEXT:     atomic_layout = promote;
// O2-NEXT:     global %[[VALUE_use_ng:[0-9]+]] use_ng: bool [storage=static] = ne<i32, reason=assign>(const<i32>(1), const<i32>(0)) [linkage=external];
// O2-NEXT:     fn %[[VALUE_lpa2_enabled:[0-9]+]] @lpa2_enabled() -> bool [linkage=internal] [inline=never] [definition=emitted] [memory=read] [fallthrough=ub_if_used] {
// O2-NEXT:         return read<bool>(%[[VALUE_use_ng]]);
// O2-NEXT:     }
// O2-NEXT:     fn %[[VALUE_permissions:[0-9]+]] @permissions() -> i64 [linkage=internal] [fallthrough=ub_if_used] {
// O2-NEXT:         let %[[VALUE_out:[0-9]+]] out: i64 [storage=automatic];
// O2-NEXT:         asm "mov %0, %1" [options=pure,nomem,nostack,preserves_flags] {
// O2-NEXT:             template: "mov " %0 ", " %1;
// O2-NEXT:             lateout 0 "r" [reg] width 64 place<i64>(%[[VALUE_out]]);
// O2-NEXT:             in 1 "i" [imm | sym] -> imm width 64 const<u64>(20480);
// O2-NEXT:         }
// O2-NEXT:         return read<i64>(%[[VALUE_out]]);
// O2-NEXT:     }
// O2-NEXT:     fn %[[VALUE_cap_possible:[0-9]+]] @cap_possible(%[[VALUE_cap:[0-9]+]] cap: u32 [const]) -> bool [linkage=internal] [inline=always] [definition=emitted] [fallthrough=ub_if_used] [c="_Bool(const unsigned int)"] {
// O2-NEXT:         return ne<u32>(read<u32>(%[[VALUE_cap]]), reinterpret<u32, reason=usual_arith, fits=always>(const<i32>(7)));
// O2-NEXT:     }
// O2-NEXT:     fn %[[VALUE_finalized:[0-9]+]] @finalized() -> bool [linkage=internal] [inline=always] [definition=emitted] [fallthrough=ub_if_used] {
// O2-NEXT:         return call<bool, signature=fn(u64) -> bool>(%[[VALUE_has_cap__const1:[0-9]+]], reinterpret<u64, reason=arg, fits=unknown>(widen<i64, reason=arg>(const<i32>(0))));
// O2-NEXT:     }
// O2-NEXT:     fn %[[VALUE_dead_cap_path:[0-9]+]] @dead_cap_path() -> bool [linkage=internal] [inline=hint] [definition=emitted] [fallthrough=ub_if_used] {
// O2-NEXT:         let %[[VALUE0:[0-9]+]]: bool [synthetic];
// O2-NEXT:         if ne<i32>(const<i32>(0), const<i32>(0))
// O2-NEXT:             write<bool>(%[[VALUE0]], call<bool, signature=fn(i32) -> bool>(%[[VALUE_final_cap__const4:[0-9]+]], const<i32>(2)));
// O2-NEXT:         else
// O2-NEXT:             write<bool>(%[[VALUE0]], const<bool>(false));
// O2-NEXT:         return read<bool>(%[[VALUE0]]);
// O2-NEXT:     }
// O2-NEXT:     fn %[[VALUE_f:[0-9]+]] @f() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// O2-NEXT:         return add<i32, overflow=ub>(add<i32, overflow=ub>(truncate<i32, reason=explicit, fits=unknown>(call<i64, signature=fn() -> i64>(%[[VALUE_permissions]])), from_bool<i32, reason=promotion>(call<bool, signature=fn(i32) -> bool>(%[[VALUE_final_cap__const5:[0-9]+]], const<i32>(3)))), from_bool<i32, reason=promotion>(call<bool, signature=fn() -> bool>(%[[VALUE_dead_cap_path]])));
// O2-NEXT:     }
// O2-NEXT:     fn %[[VALUE_has_cap__const1]] @has_cap__const1(%[[VALUE_cap_2:[0-9]+]] cap: u64 [const]) -> bool [linkage=internal] [inline=always] [definition=emitted] [fallthrough=ub_if_used] [c="_Bool(const unsigned long)"] {
// O2-NEXT:         if not<bool>(call<bool, signature=fn(u32) -> bool>(%[[VALUE_cap_possible]], truncate<u32, reason=arg, fits=unknown>(read<u64>(%[[VALUE_cap_2]]))))
// O2-NEXT:             return ne<i32, reason=return>(const<i32>(0), const<i32>(0));
// O2-NEXT:         asm goto "b %l[yes]\n\t// cap %0" [options=nostack,preserves_flags] {
// O2-NEXT:             template: "b " %l0 "\n\t// cap " %0;
// O2-NEXT:             in 0 "i" [imm | sym] -> imm width 64 const<u64>(0);
// O2-NEXT:             labels: %[[VALUE_yes:[0-9]+]];
// O2-NEXT:         }
// O2-NEXT:         return ne<i32, reason=return>(const<i32>(0), const<i32>(0));
// O2-NEXT:         label %[[VALUE_yes]] yes:
// O2-NEXT:             return ne<i32, reason=return>(const<i32>(1), const<i32>(0));
// O2-NEXT:     }
// O2-NEXT:     fn %[[VALUE_has_cap__const2:[0-9]+]] @has_cap__const2(%[[VALUE_cap_3:[0-9]+]] cap: u64 [const]) -> bool [linkage=internal] [inline=always] [definition=emitted] [fallthrough=ub_if_used] [c="_Bool(const unsigned long)"] {
// O2-NEXT:         if not<bool>(call<bool, signature=fn(u32) -> bool>(%[[VALUE_cap_possible]], truncate<u32, reason=arg, fits=unknown>(read<u64>(%[[VALUE_cap_3]]))))
// O2-NEXT:             return ne<i32, reason=return>(const<i32>(0), const<i32>(0));
// O2-NEXT:         asm goto "b %l[yes]\n\t// cap %0" [options=nostack,preserves_flags] {
// O2-NEXT:             template: "b " %l0 "\n\t// cap " %0;
// O2-NEXT:             in 0 "i" [imm | sym] -> imm width 64 const<u64>(2);
// O2-NEXT:             labels: %[[VALUE_yes]];
// O2-NEXT:         }
// O2-NEXT:         return ne<i32, reason=return>(const<i32>(0), const<i32>(0));
// O2-NEXT:         label %[[VALUE_yes]] yes:
// O2-NEXT:             return ne<i32, reason=return>(const<i32>(1), const<i32>(0));
// O2-NEXT:     }
// O2-NEXT:     fn %[[VALUE_has_cap__const3:[0-9]+]] @has_cap__const3(%[[VALUE_cap_4:[0-9]+]] cap: u64 [const]) -> bool [linkage=internal] [inline=always] [definition=emitted] [fallthrough=ub_if_used] [c="_Bool(const unsigned long)"] {
// O2-NEXT:         if not<bool>(call<bool, signature=fn(u32) -> bool>(%[[VALUE_cap_possible]], truncate<u32, reason=arg, fits=unknown>(read<u64>(%[[VALUE_cap_4]]))))
// O2-NEXT:             return ne<i32, reason=return>(const<i32>(0), const<i32>(0));
// O2-NEXT:         asm goto "b %l[yes]\n\t// cap %0" [options=nostack,preserves_flags] {
// O2-NEXT:             template: "b " %l0 "\n\t// cap " %0;
// O2-NEXT:             in 0 "i" [imm | sym] -> imm width 64 const<u64>(3);
// O2-NEXT:             labels: %[[VALUE_yes]];
// O2-NEXT:         }
// O2-NEXT:         return ne<i32, reason=return>(const<i32>(0), const<i32>(0));
// O2-NEXT:         label %[[VALUE_yes]] yes:
// O2-NEXT:             return ne<i32, reason=return>(const<i32>(1), const<i32>(0));
// O2-NEXT:     }
// O2-NEXT:     fn %[[VALUE_final_cap__const4]] @final_cap__const4(%[[VALUE_num:[0-9]+]] num: i32) -> bool [linkage=internal] [inline=always] [definition=emitted] [fallthrough=ub_if_used] {
// O2-NEXT:         if call<bool, signature=fn() -> bool>(%[[VALUE_finalized]])
// O2-NEXT:             return call<bool, signature=fn(u64) -> bool>(%[[VALUE_has_cap__const2]], reinterpret<u64, reason=arg, fits=unknown>(widen<i64, reason=arg>(read<i32>(%[[VALUE_num]]))));
// O2-NEXT:         return ne<i32, reason=return>(const<i32>(0), const<i32>(0));
// O2-NEXT:     }
// O2-NEXT:     fn %[[VALUE_final_cap__const5]] @final_cap__const5(%[[VALUE_num_2:[0-9]+]] num: i32) -> bool [linkage=internal] [inline=always] [definition=emitted] [fallthrough=ub_if_used] {
// O2-NEXT:         if call<bool, signature=fn() -> bool>(%[[VALUE_finalized]])
// O2-NEXT:             return call<bool, signature=fn(u64) -> bool>(%[[VALUE_has_cap__const3]], reinterpret<u64, reason=arg, fits=unknown>(widen<i64, reason=arg>(read<i32>(%[[VALUE_num_2]]))));
// O2-NEXT:         return ne<i32, reason=return>(const<i32>(0), const<i32>(0));
// O2-NEXT:     }
// O2-NEXT: }
// SLATE-FILECHECK-END O2
