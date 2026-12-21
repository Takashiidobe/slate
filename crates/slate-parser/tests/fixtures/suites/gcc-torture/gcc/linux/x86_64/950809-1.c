void abort(void);
void exit(int);

struct S {
  int *sp, fc, *sc, a[2];
};

void f(struct S *x) {
  int *t  = x->sc;
  int  t1 = t[0];
  int  t2 = t[1];
  int  t3 = t[2];
  int  a0 = x->a[0];
  int  a1 = x->a[1];
  t[2]    = t1;
  t[0]    = a1;
  x->a[1] = a0;
  x->a[0] = t3;
  x->fc   = t2;
  x->sp   = t;
}

int main(void) {
  struct S   s;
  static int sc[3] = {2, 3, 4};
  s.sc             = sc;
  s.a[0]           = 10;
  s.a[1]           = 11;
  f(&s);
  if (s.sp[2] != 2)
    abort();
  exit(0);
}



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
// DEFAULT-NEXT:     type @type[[TYPE_S:[0-9]+]] S = struct {
// DEFAULT-NEXT:         field0 sp: ptr<i32>;
// DEFAULT-NEXT:         field1 fc: i32;
// DEFAULT-NEXT:         field2 sc: ptr<i32>;
// DEFAULT-NEXT:         field3 a: array<i32, 2>;
// DEFAULT-NEXT:     } [size=32, align=8, offsets=[0, 8, 16, 24]];
// DEFAULT-NEXT:     global %[[VALUE_sc:[0-9]+]] sc: array<i32, 3> [storage=static] = aggregate<array<i32, 3>, zero_fill=false>(index0 = const<i32>(2), index1 = const<i32>(3), index2 = const<i32>(4)) [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_exit:[0-9]+]] @exit(%[[VALUE0:[0-9]+]] <unnamed>: i32) -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_x:[0-9]+]] x: ptr<@type[[TYPE_S]]>) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_t:[0-9]+]] t: ptr<i32> [storage=automatic] = read<ptr<i32>>(field2(deref(read<ptr<@type[[TYPE_S]]>>(%[[VALUE_x]]))));
// DEFAULT-NEXT:         let %[[VALUE_t1:[0-9]+]] t1: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(read<ptr<i32>>(%[[VALUE_t]]), const<i32>(0))));
// DEFAULT-NEXT:         let %[[VALUE_t2:[0-9]+]] t2: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(read<ptr<i32>>(%[[VALUE_t]]), const<i32>(1))));
// DEFAULT-NEXT:         let %[[VALUE_t3:[0-9]+]] t3: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(read<ptr<i32>>(%[[VALUE_t]]), const<i32>(2))));
// DEFAULT-NEXT:         let %[[VALUE_a0:[0-9]+]] a0: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(2)>(field3(deref(read<ptr<@type[[TYPE_S]]>>(%[[VALUE_x]])))), const<i32>(0))));
// DEFAULT-NEXT:         let %[[VALUE_a1:[0-9]+]] a1: i32 [storage=automatic] = read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(2)>(field3(deref(read<ptr<@type[[TYPE_S]]>>(%[[VALUE_x]])))), const<i32>(1))));
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(read<ptr<i32>>(%[[VALUE_t]]), const<i32>(2))), read<i32>(%[[VALUE_t1]]));
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(read<ptr<i32>>(%[[VALUE_t]]), const<i32>(0))), read<i32>(%[[VALUE_a1]]));
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(2)>(field3(deref(read<ptr<@type[[TYPE_S]]>>(%[[VALUE_x]])))), const<i32>(1))), read<i32>(%[[VALUE_a0]]));
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(2)>(field3(deref(read<ptr<@type[[TYPE_S]]>>(%[[VALUE_x]])))), const<i32>(0))), read<i32>(%[[VALUE_t3]]));
// DEFAULT-NEXT:         write<i32>(field1(deref(read<ptr<@type[[TYPE_S]]>>(%[[VALUE_x]]))), read<i32>(%[[VALUE_t2]]));
// DEFAULT-NEXT:         write<ptr<i32>>(field0(deref(read<ptr<@type[[TYPE_S]]>>(%[[VALUE_x]]))), read<ptr<i32>>(%[[VALUE_t]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_s:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic];
// DEFAULT-NEXT:         write<ptr<i32>>(field2(%[[VALUE_s]]), array_decay<ptr<i32>, length=Some(3)>(%[[VALUE_sc]]));
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(2)>(field3(%[[VALUE_s]])), const<i32>(0))), const<i32>(10));
// DEFAULT-NEXT:         write<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(array_decay<ptr<i32>, length=Some(2)>(field3(%[[VALUE_s]])), const<i32>(1))), const<i32>(11));
// DEFAULT-NEXT:         call<void, signature=fn(ptr<@type[[TYPE_S]]>) -> void>(%[[VALUE_f]], addr_of<ptr<@type[[TYPE_S]]>>(%[[VALUE_s]]));
// DEFAULT-NEXT:         if ne<i32>(read<i32>(deref(ptr_offset<ptr<i32>, subtract=false, element=i32, overflow=ub>(read<ptr<i32>>(field0(%[[VALUE_s]])), const<i32>(2)))), const<i32>(2))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], const<i32>(0));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
