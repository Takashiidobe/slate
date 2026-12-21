/* Test atomic_exchange routines for existence and proper execution on
   2-byte values with each valid memory model.  */
/* { dg-do run } */
/* { dg-options "-std=c11 -pedantic-errors" } */

#include <stdatomic.h>

extern void abort (void);

_Atomic short v;
short count, ret;

int
main ()
{
  v = 0;
  count = 0;

  if (atomic_exchange_explicit (&v, count + 1, memory_order_relaxed) != count)
    abort ();
  count++;

  if (atomic_exchange_explicit (&v, count + 1, memory_order_acquire) != count)
    abort ();
  count++;

  if (atomic_exchange_explicit (&v, count + 1, memory_order_release) != count)
    abort ();
  count++;

  if (atomic_exchange_explicit (&v, count + 1, memory_order_acq_rel) != count)
    abort ();
  count++;

  if (atomic_exchange_explicit (&v, count + 1, memory_order_seq_cst) != count)
    abort ();
  count++;

  count++;

  ret = atomic_exchange (&v, count);
  if (ret != count - 1 || v != count)
    abort ();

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
// DEFAULT-NEXT:     atomic_layout = unchanged;
// DEFAULT-NEXT:     alloca [padding=8, align=16];
// DEFAULT-NEXT:     type @type[[TYPE0:[0-9]+]] = enum : u32 {
// DEFAULT-NEXT:         %[[VALUE_memory_order_relaxed:[0-9]+]] memory_order_relaxed = const<i32>(0);
// DEFAULT-NEXT:         %[[VALUE_memory_order_consume:[0-9]+]] memory_order_consume = const<i32>(1);
// DEFAULT-NEXT:         %[[VALUE_memory_order_acquire:[0-9]+]] memory_order_acquire = const<i32>(2);
// DEFAULT-NEXT:         %[[VALUE_memory_order_release:[0-9]+]] memory_order_release = const<i32>(3);
// DEFAULT-NEXT:         %[[VALUE_memory_order_acq_rel:[0-9]+]] memory_order_acq_rel = const<i32>(4);
// DEFAULT-NEXT:         %[[VALUE_memory_order_seq_cst:[0-9]+]] memory_order_seq_cst = const<i32>(5);
// DEFAULT-NEXT:     } [size=4, align=4];
// DEFAULT-NEXT:     type @type[[TYPE_memory_order:[0-9]+]] memory_order = @type[[TYPE0]];
// DEFAULT-NEXT:     global %[[VALUE_v:[0-9]+]] v: atomic i16 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_count:[0-9]+]] count: i16 [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_ret:[0-9]+]] ret: i16 [storage=static] [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main(unprototyped) -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         write<i16, atomic=seq_cst>(%[[VALUE_v]], truncate<i16, reason=assign, fits=always>(const<i32>(0)));
// DEFAULT-NEXT:         write<i16>(%[[VALUE_count]], truncate<i16, reason=assign, fits=always>(const<i32>(0)));
// DEFAULT-NEXT:         let %[[VALUE0:[0-9]+]]: i16 [synthetic] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_ptr:[0-9]+]] __atomic_exchange_ptr: ptr<atomic i16> [storage=automatic] = addr_of<ptr<atomic i16>>(%[[VALUE_v]]);
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_val:[0-9]+]] __atomic_exchange_val: i16 [storage=automatic] = truncate<i16, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(read<i16>(%[[VALUE_count]])), const<i32>(1))) [c="typeof((cast)0, *__atomic_exchange_ptr)"] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_tmp:[0-9]+]] __atomic_exchange_tmp: i16 [storage=automatic] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             let %[[VALUE1:[0-9]+]]: i16 [synthetic] = update<i16, result=old, atomic=relaxed>(deref(read<ptr<atomic i16>>(%[[VALUE___atomic_exchange_ptr]])), read<i16>(deref(addr_of<ptr<i16>>(%[[VALUE___atomic_exchange_val]]))) [c="typeof((cast)0, *__atomic_exchange_ptr)"]);
// DEFAULT-NEXT:             write<i16>(deref(addr_of<ptr<i16>>(%[[VALUE___atomic_exchange_tmp]])), read<i16>(%[[VALUE1]])) [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             write<i16>(%[[VALUE0]], read<i16>(%[[VALUE___atomic_exchange_tmp]]) [c="typeof((cast)0, *__atomic_exchange_ptr)"]) [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i16>(%[[VALUE0]]) [c="typeof((cast)0, *__atomic_exchange_ptr)"]), widen<i32, reason=promotion>(read<i16>(%[[VALUE_count]])))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         update<i16, result=new>(%[[VALUE_count]], truncate<i16, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(old<i16>), const<i32>(1))));
// DEFAULT-NEXT:         let %[[VALUE2:[0-9]+]]: i16 [synthetic] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_ptr_2:[0-9]+]] __atomic_exchange_ptr: ptr<atomic i16> [storage=automatic] = addr_of<ptr<atomic i16>>(%[[VALUE_v]]);
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_val_2:[0-9]+]] __atomic_exchange_val: i16 [storage=automatic] = truncate<i16, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(read<i16>(%[[VALUE_count]])), const<i32>(1))) [c="typeof((cast)0, *__atomic_exchange_ptr)"] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_tmp_2:[0-9]+]] __atomic_exchange_tmp: i16 [storage=automatic] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             let %[[VALUE3:[0-9]+]]: i16 [synthetic] = update<i16, result=old, atomic=acquire>(deref(read<ptr<atomic i16>>(%[[VALUE___atomic_exchange_ptr_2]])), read<i16>(deref(addr_of<ptr<i16>>(%[[VALUE___atomic_exchange_val_2]]))) [c="typeof((cast)0, *__atomic_exchange_ptr)"]);
// DEFAULT-NEXT:             write<i16>(deref(addr_of<ptr<i16>>(%[[VALUE___atomic_exchange_tmp_2]])), read<i16>(%[[VALUE3]])) [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             write<i16>(%[[VALUE2]], read<i16>(%[[VALUE___atomic_exchange_tmp_2]]) [c="typeof((cast)0, *__atomic_exchange_ptr)"]) [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i16>(%[[VALUE2]]) [c="typeof((cast)0, *__atomic_exchange_ptr)"]), widen<i32, reason=promotion>(read<i16>(%[[VALUE_count]])))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         update<i16, result=new>(%[[VALUE_count]], truncate<i16, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(old<i16>), const<i32>(1))));
// DEFAULT-NEXT:         let %[[VALUE4:[0-9]+]]: i16 [synthetic] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_ptr_3:[0-9]+]] __atomic_exchange_ptr: ptr<atomic i16> [storage=automatic] = addr_of<ptr<atomic i16>>(%[[VALUE_v]]);
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_val_3:[0-9]+]] __atomic_exchange_val: i16 [storage=automatic] = truncate<i16, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(read<i16>(%[[VALUE_count]])), const<i32>(1))) [c="typeof((cast)0, *__atomic_exchange_ptr)"] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_tmp_3:[0-9]+]] __atomic_exchange_tmp: i16 [storage=automatic] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             let %[[VALUE5:[0-9]+]]: i16 [synthetic] = update<i16, result=old, atomic=release>(deref(read<ptr<atomic i16>>(%[[VALUE___atomic_exchange_ptr_3]])), read<i16>(deref(addr_of<ptr<i16>>(%[[VALUE___atomic_exchange_val_3]]))) [c="typeof((cast)0, *__atomic_exchange_ptr)"]);
// DEFAULT-NEXT:             write<i16>(deref(addr_of<ptr<i16>>(%[[VALUE___atomic_exchange_tmp_3]])), read<i16>(%[[VALUE5]])) [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             write<i16>(%[[VALUE4]], read<i16>(%[[VALUE___atomic_exchange_tmp_3]]) [c="typeof((cast)0, *__atomic_exchange_ptr)"]) [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i16>(%[[VALUE4]]) [c="typeof((cast)0, *__atomic_exchange_ptr)"]), widen<i32, reason=promotion>(read<i16>(%[[VALUE_count]])))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         update<i16, result=new>(%[[VALUE_count]], truncate<i16, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(old<i16>), const<i32>(1))));
// DEFAULT-NEXT:         let %[[VALUE6:[0-9]+]]: i16 [synthetic] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_ptr_4:[0-9]+]] __atomic_exchange_ptr: ptr<atomic i16> [storage=automatic] = addr_of<ptr<atomic i16>>(%[[VALUE_v]]);
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_val_4:[0-9]+]] __atomic_exchange_val: i16 [storage=automatic] = truncate<i16, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(read<i16>(%[[VALUE_count]])), const<i32>(1))) [c="typeof((cast)0, *__atomic_exchange_ptr)"] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_tmp_4:[0-9]+]] __atomic_exchange_tmp: i16 [storage=automatic] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             let %[[VALUE7:[0-9]+]]: i16 [synthetic] = update<i16, result=old, atomic=acq_rel>(deref(read<ptr<atomic i16>>(%[[VALUE___atomic_exchange_ptr_4]])), read<i16>(deref(addr_of<ptr<i16>>(%[[VALUE___atomic_exchange_val_4]]))) [c="typeof((cast)0, *__atomic_exchange_ptr)"]);
// DEFAULT-NEXT:             write<i16>(deref(addr_of<ptr<i16>>(%[[VALUE___atomic_exchange_tmp_4]])), read<i16>(%[[VALUE7]])) [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             write<i16>(%[[VALUE6]], read<i16>(%[[VALUE___atomic_exchange_tmp_4]]) [c="typeof((cast)0, *__atomic_exchange_ptr)"]) [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i16>(%[[VALUE6]]) [c="typeof((cast)0, *__atomic_exchange_ptr)"]), widen<i32, reason=promotion>(read<i16>(%[[VALUE_count]])))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         update<i16, result=new>(%[[VALUE_count]], truncate<i16, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(old<i16>), const<i32>(1))));
// DEFAULT-NEXT:         let %[[VALUE8:[0-9]+]]: i16 [synthetic] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_ptr_5:[0-9]+]] __atomic_exchange_ptr: ptr<atomic i16> [storage=automatic] = addr_of<ptr<atomic i16>>(%[[VALUE_v]]);
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_val_5:[0-9]+]] __atomic_exchange_val: i16 [storage=automatic] = truncate<i16, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(read<i16>(%[[VALUE_count]])), const<i32>(1))) [c="typeof((cast)0, *__atomic_exchange_ptr)"] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_tmp_5:[0-9]+]] __atomic_exchange_tmp: i16 [storage=automatic] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             let %[[VALUE9:[0-9]+]]: i16 [synthetic] = update<i16, result=old, atomic=seq_cst>(deref(read<ptr<atomic i16>>(%[[VALUE___atomic_exchange_ptr_5]])), read<i16>(deref(addr_of<ptr<i16>>(%[[VALUE___atomic_exchange_val_5]]))) [c="typeof((cast)0, *__atomic_exchange_ptr)"]);
// DEFAULT-NEXT:             write<i16>(deref(addr_of<ptr<i16>>(%[[VALUE___atomic_exchange_tmp_5]])), read<i16>(%[[VALUE9]])) [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             write<i16>(%[[VALUE8]], read<i16>(%[[VALUE___atomic_exchange_tmp_5]]) [c="typeof((cast)0, *__atomic_exchange_ptr)"]) [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i16>(%[[VALUE8]]) [c="typeof((cast)0, *__atomic_exchange_ptr)"]), widen<i32, reason=promotion>(read<i16>(%[[VALUE_count]])))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         update<i16, result=new>(%[[VALUE_count]], truncate<i16, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(old<i16>), const<i32>(1))));
// DEFAULT-NEXT:         update<i16, result=new>(%[[VALUE_count]], truncate<i16, reason=assign, fits=unknown>(add<i32, overflow=ub>(widen<i32, reason=promotion>(old<i16>), const<i32>(1))));
// DEFAULT-NEXT:         let %[[VALUE10:[0-9]+]]: i16 [synthetic] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:         {
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_ptr_6:[0-9]+]] __atomic_exchange_ptr: ptr<atomic i16> [storage=automatic] = addr_of<ptr<atomic i16>>(%[[VALUE_v]]);
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_val_6:[0-9]+]] __atomic_exchange_val: i16 [storage=automatic] = reinterpret<i16, reason=assign>(read<i16>(%[[VALUE_count]])) [c="typeof((cast)0, *__atomic_exchange_ptr)"] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             let %[[VALUE___atomic_exchange_tmp_6:[0-9]+]] __atomic_exchange_tmp: i16 [storage=automatic] [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             let %[[VALUE11:[0-9]+]]: i16 [synthetic] = update<i16, result=old, atomic=seq_cst>(deref(read<ptr<atomic i16>>(%[[VALUE___atomic_exchange_ptr_6]])), read<i16>(deref(addr_of<ptr<i16>>(%[[VALUE___atomic_exchange_val_6]]))) [c="typeof((cast)0, *__atomic_exchange_ptr)"]);
// DEFAULT-NEXT:             write<i16>(deref(addr_of<ptr<i16>>(%[[VALUE___atomic_exchange_tmp_6]])), read<i16>(%[[VALUE11]])) [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:             write<i16>(%[[VALUE10]], read<i16>(%[[VALUE___atomic_exchange_tmp_6]]) [c="typeof((cast)0, *__atomic_exchange_ptr)"]) [c="typeof((cast)0, *__atomic_exchange_ptr)"];
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:         write<i16>(%[[VALUE_ret]], reinterpret<i16, reason=assign>(read<i16>(%[[VALUE10]]) [c="typeof((cast)0, *__atomic_exchange_ptr)"]));
// DEFAULT-NEXT:         if logical_or<bool>(ne<i32>(widen<i32, reason=promotion>(read<i16>(%[[VALUE_ret]])), sub<i32, overflow=ub>(widen<i32, reason=promotion>(read<i16>(%[[VALUE_count]])), const<i32>(1))), ne<i32>(widen<i32, reason=promotion>(read<i16, atomic=seq_cst>(%[[VALUE_v]])), widen<i32, reason=promotion>(read<i16>(%[[VALUE_count]]))))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         return const<i32>(0);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
