/* Test atomic_*_fence routines for existence and execution with each
   valid memory model.  Out-of-line function calls.  */
/* { dg-do run } */
/* { dg-options "-std=c11 -pedantic-errors" } */

#include <stdatomic.h>

int
main ()
{
  (atomic_thread_fence) (memory_order_relaxed);
  (atomic_thread_fence) (memory_order_consume);
  (atomic_thread_fence) (memory_order_acquire);
  (atomic_thread_fence) (memory_order_release);
  (atomic_thread_fence) (memory_order_acq_rel);
  (atomic_thread_fence) (memory_order_seq_cst);

  (atomic_signal_fence) (memory_order_relaxed);
  (atomic_signal_fence) (memory_order_consume);
  (atomic_signal_fence) (memory_order_acquire);
  (atomic_signal_fence) (memory_order_release);
  (atomic_signal_fence) (memory_order_acq_rel);
  (atomic_signal_fence) (memory_order_seq_cst);

  return 0;
}

// SLATE-FILECHECK-STD DEFAULT c11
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
// DEFAULT-NEXT:     type @type[[TYPE_memory_order:[0-9]+]] memory_order = enum : u32 {
// DEFAULT-NEXT:         %[[VALUE_memory_order_relaxed:[0-9]+]] memory_order_relaxed = const<i32>(0);
// DEFAULT-NEXT:         %[[VALUE_memory_order_consume:[0-9]+]] memory_order_consume = const<i32>(1);
// DEFAULT-NEXT:         %[[VALUE_memory_order_acquire:[0-9]+]] memory_order_acquire = const<i32>(2);
// DEFAULT-NEXT:         %[[VALUE_memory_order_release:[0-9]+]] memory_order_release = const<i32>(3);
// DEFAULT-NEXT:         %[[VALUE_memory_order_acq_rel:[0-9]+]] memory_order_acq_rel = const<i32>(4);
// DEFAULT-NEXT:         %[[VALUE_memory_order_seq_cst:[0-9]+]] memory_order_seq_cst = const<i32>(5);
// DEFAULT-NEXT:     } [size=4, align=4];
// DEFAULT-NEXT:     type @type[[TYPE_memory_order_2:[0-9]+]] memory_order = @type[[TYPE_memory_order]];
// DEFAULT-NEXT:     fn %[[VALUE_atomic_thread_fence:[0-9]+]] @atomic_thread_fence(%[[VALUE0:[0-9]+]] <unnamed>: @type[[TYPE_memory_order]] [c="memory_order"]) -> void [linkage=external] [c="void(memory_order)"];
// DEFAULT-NEXT:     fn %[[VALUE_atomic_signal_fence:[0-9]+]] @atomic_signal_fence(%[[VALUE1:[0-9]+]] <unnamed>: @type[[TYPE_memory_order]] [c="memory_order"]) -> void [linkage=external] [c="void(memory_order)"];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main(unprototyped) -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         call<void, signature=fn(@type[[TYPE_memory_order]]) -> void>(%[[VALUE_atomic_thread_fence]], int_to_enum<@type[[TYPE_memory_order]], reason=arg>(reinterpret<u32, reason=arg, fits=always>(const<i32>(0))) [c="memory_order"]);
// DEFAULT-NEXT:         call<void, signature=fn(@type[[TYPE_memory_order]]) -> void>(%[[VALUE_atomic_thread_fence]], int_to_enum<@type[[TYPE_memory_order]], reason=arg>(reinterpret<u32, reason=arg, fits=always>(const<i32>(1))) [c="memory_order"]);
// DEFAULT-NEXT:         call<void, signature=fn(@type[[TYPE_memory_order]]) -> void>(%[[VALUE_atomic_thread_fence]], int_to_enum<@type[[TYPE_memory_order]], reason=arg>(reinterpret<u32, reason=arg, fits=always>(const<i32>(2))) [c="memory_order"]);
// DEFAULT-NEXT:         call<void, signature=fn(@type[[TYPE_memory_order]]) -> void>(%[[VALUE_atomic_thread_fence]], int_to_enum<@type[[TYPE_memory_order]], reason=arg>(reinterpret<u32, reason=arg, fits=always>(const<i32>(3))) [c="memory_order"]);
// DEFAULT-NEXT:         call<void, signature=fn(@type[[TYPE_memory_order]]) -> void>(%[[VALUE_atomic_thread_fence]], int_to_enum<@type[[TYPE_memory_order]], reason=arg>(reinterpret<u32, reason=arg, fits=always>(const<i32>(4))) [c="memory_order"]);
// DEFAULT-NEXT:         call<void, signature=fn(@type[[TYPE_memory_order]]) -> void>(%[[VALUE_atomic_thread_fence]], int_to_enum<@type[[TYPE_memory_order]], reason=arg>(reinterpret<u32, reason=arg, fits=always>(const<i32>(5))) [c="memory_order"]);
// DEFAULT-NEXT:         call<void, signature=fn(@type[[TYPE_memory_order]]) -> void>(%[[VALUE_atomic_signal_fence]], int_to_enum<@type[[TYPE_memory_order]], reason=arg>(reinterpret<u32, reason=arg, fits=always>(const<i32>(0))) [c="memory_order"]);
// DEFAULT-NEXT:         call<void, signature=fn(@type[[TYPE_memory_order]]) -> void>(%[[VALUE_atomic_signal_fence]], int_to_enum<@type[[TYPE_memory_order]], reason=arg>(reinterpret<u32, reason=arg, fits=always>(const<i32>(1))) [c="memory_order"]);
// DEFAULT-NEXT:         call<void, signature=fn(@type[[TYPE_memory_order]]) -> void>(%[[VALUE_atomic_signal_fence]], int_to_enum<@type[[TYPE_memory_order]], reason=arg>(reinterpret<u32, reason=arg, fits=always>(const<i32>(2))) [c="memory_order"]);
// DEFAULT-NEXT:         call<void, signature=fn(@type[[TYPE_memory_order]]) -> void>(%[[VALUE_atomic_signal_fence]], int_to_enum<@type[[TYPE_memory_order]], reason=arg>(reinterpret<u32, reason=arg, fits=always>(const<i32>(3))) [c="memory_order"]);
// DEFAULT-NEXT:         call<void, signature=fn(@type[[TYPE_memory_order]]) -> void>(%[[VALUE_atomic_signal_fence]], int_to_enum<@type[[TYPE_memory_order]], reason=arg>(reinterpret<u32, reason=arg, fits=always>(const<i32>(4))) [c="memory_order"]);
// DEFAULT-NEXT:         call<void, signature=fn(@type[[TYPE_memory_order]]) -> void>(%[[VALUE_atomic_signal_fence]], int_to_enum<@type[[TYPE_memory_order]], reason=arg>(reinterpret<u32, reason=arg, fits=always>(const<i32>(5))) [c="memory_order"]);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
