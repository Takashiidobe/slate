/* { dg-do compile } */
/* { dg-options "-Wall" } */
/* { dg-require-fork "" } */

/* Compile with -Wall to get a warning if built-in and system pid_t don't
   match.  */

#include <sys/types.h>

typedef __typeof (__builtin_fork ()) __builtin_pid_t;

__builtin_pid_t __p_t__;
pid_t *p_t_p;

void
pt (void)
{
  p_t_p = &__p_t__;
}

// SLATE-FILECHECK-STD DEFAULT gnu23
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
// DEFAULT-NEXT:     atomic_layout = unchanged;
// DEFAULT-NEXT:     alloca [padding=8, align=16];
// DEFAULT-NEXT:     type @type[[TYPE___pid_t:[0-9]+]] __pid_t = i32;
// DEFAULT-NEXT:     type @type[[TYPE_pid_t:[0-9]+]] pid_t = i32 [c="__pid_t"];
// DEFAULT-NEXT:     type @type[[TYPE___builtin_pid_t:[0-9]+]] __builtin_pid_t = i32 [c="typeof(__builtin_fork())"];
// DEFAULT-NEXT:     global %[[VALUE___p_t__:[0-9]+]] __p_t__: i32 [storage=static] [linkage=external] [c="__builtin_pid_t"];
// DEFAULT-NEXT:     global %[[VALUE_p_t_p:[0-9]+]] p_t_p: ptr<i32> [storage=static] [linkage=external] [c="pid_t *"];
// DEFAULT-NEXT:     fn %[[VALUE_pt:[0-9]+]] @pt() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         write<ptr<i32>>(%[[VALUE_p_t_p]], addr_of<ptr<i32>>(%[[VALUE___p_t__]]) [c="pid_t *"]) [c="pid_t *"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
