void abort(void);
void exit(int);

struct tiny {
  char c;
  char d;
  char e;
  char f;
};

void f(int n, struct tiny x, struct tiny y, struct tiny z, long l) {
  if (x.c != 10)
    abort();
  if (x.d != 20)
    abort();
  if (x.e != 30)
    abort();
  if (x.f != 40)
    abort();

  if (y.c != 11)
    abort();
  if (y.d != 21)
    abort();
  if (y.e != 31)
    abort();
  if (y.f != 41)
    abort();

  if (z.c != 12)
    abort();
  if (z.d != 22)
    abort();
  if (z.e != 32)
    abort();
  if (z.f != 42)
    abort();

  if (l != 123)
    abort();
}

int main(void) {
  struct tiny x[3];
  x[0].c = 10;
  x[1].c = 11;
  x[2].c = 12;
  x[0].d = 20;
  x[1].d = 21;
  x[2].d = 22;
  x[0].e = 30;
  x[1].e = 31;
  x[2].e = 32;
  x[0].f = 40;
  x[1].f = 41;
  x[2].f = 42;
  f(3, x[0], x[1], x[2], (long)123);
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
// DEFAULT-NEXT:     type @type[[TYPE_tiny:[0-9]+]] tiny = struct {
// DEFAULT-NEXT:         field0 c: i8;
// DEFAULT-NEXT:         field1 d: i8;
// DEFAULT-NEXT:         field2 e: i8;
// DEFAULT-NEXT:         field3 f: i8;
// DEFAULT-NEXT:     } [size=4, align=1, offsets=[0, 1, 2, 3]];
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_exit:[0-9]+]] @exit(%[[VALUE0:[0-9]+]] <unnamed>: i32) -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_f:[0-9]+]] @f(%[[VALUE_n:[0-9]+]] n: i32, %[[VALUE_x:[0-9]+]] x: @type[[TYPE_tiny]], %[[VALUE_y:[0-9]+]] y: @type[[TYPE_tiny]], %[[VALUE_z:[0-9]+]] z: @type[[TYPE_tiny]], %[[VALUE_l:[0-9]+]] l: i64) -> void [linkage=external] [abi=sysv64(scalar, native_c, native_c, native_c, scalar) -> void] [fallthrough=ret_void] {
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i8>(field0(%[[VALUE_x]]))), const<i32>(10))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i8>(field1(%[[VALUE_x]]))), const<i32>(20))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i8>(field2(%[[VALUE_x]]))), const<i32>(30))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i8>(field3(%[[VALUE_x]]))), const<i32>(40))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i8>(field0(%[[VALUE_y]]))), const<i32>(11))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i8>(field1(%[[VALUE_y]]))), const<i32>(21))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i8>(field2(%[[VALUE_y]]))), const<i32>(31))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i8>(field3(%[[VALUE_y]]))), const<i32>(41))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i8>(field0(%[[VALUE_z]]))), const<i32>(12))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i8>(field1(%[[VALUE_z]]))), const<i32>(22))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i8>(field2(%[[VALUE_z]]))), const<i32>(32))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i32>(widen<i32, reason=promotion>(read<i8>(field3(%[[VALUE_z]]))), const<i32>(42))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         if ne<i64>(read<i64>(%[[VALUE_l]]), widen<i64, reason=usual_arith>(const<i32>(123)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         let %[[VALUE_x_2:[0-9]+]] x: array<@type[[TYPE_tiny]], 3> [storage=automatic];
// DEFAULT-NEXT:         write<i8>(field0(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(0)))), truncate<i8, reason=assign, fits=always>(const<i32>(10)));
// DEFAULT-NEXT:         write<i8>(field0(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(1)))), truncate<i8, reason=assign, fits=always>(const<i32>(11)));
// DEFAULT-NEXT:         write<i8>(field0(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(2)))), truncate<i8, reason=assign, fits=always>(const<i32>(12)));
// DEFAULT-NEXT:         write<i8>(field1(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(0)))), truncate<i8, reason=assign, fits=always>(const<i32>(20)));
// DEFAULT-NEXT:         write<i8>(field1(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(1)))), truncate<i8, reason=assign, fits=always>(const<i32>(21)));
// DEFAULT-NEXT:         write<i8>(field1(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(2)))), truncate<i8, reason=assign, fits=always>(const<i32>(22)));
// DEFAULT-NEXT:         write<i8>(field2(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(0)))), truncate<i8, reason=assign, fits=always>(const<i32>(30)));
// DEFAULT-NEXT:         write<i8>(field2(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(1)))), truncate<i8, reason=assign, fits=always>(const<i32>(31)));
// DEFAULT-NEXT:         write<i8>(field2(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(2)))), truncate<i8, reason=assign, fits=always>(const<i32>(32)));
// DEFAULT-NEXT:         write<i8>(field3(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(0)))), truncate<i8, reason=assign, fits=always>(const<i32>(40)));
// DEFAULT-NEXT:         write<i8>(field3(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(1)))), truncate<i8, reason=assign, fits=always>(const<i32>(41)));
// DEFAULT-NEXT:         write<i8>(field3(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(2)))), truncate<i8, reason=assign, fits=always>(const<i32>(42)));
// DEFAULT-NEXT:         call<void, signature=fn(i32, @type[[TYPE_tiny]], @type[[TYPE_tiny]], @type[[TYPE_tiny]], i64) -> void, abi=sysv64(scalar, native_c, native_c, native_c, scalar) -> void>(%[[VALUE_f]], const<i32>(3), copy<@type[[TYPE_tiny]], reason=arg>(read<@type[[TYPE_tiny]]>(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(0))))), copy<@type[[TYPE_tiny]], reason=arg>(read<@type[[TYPE_tiny]]>(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(1))))), copy<@type[[TYPE_tiny]], reason=arg>(read<@type[[TYPE_tiny]]>(deref(ptr_offset<ptr<@type[[TYPE_tiny]]>, subtract=false, element=@type[[TYPE_tiny]], overflow=ub>(array_decay<ptr<@type[[TYPE_tiny]]>, length=Some(3)>(%[[VALUE_x_2]]), const<i32>(2))))), widen<i64, reason=explicit>(const<i32>(123)));
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], const<i32>(0));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
