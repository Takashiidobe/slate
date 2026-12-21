void abort(void);
void exit(int);

long val = 0x5e000000;

long f1(void) { return 0x132; }

long f2(void) { return 0x5e000000; }

void f3(long b) { val = b; }

void f4() {
  long v = f1();
  long o = f2();
  v      = (v & 0x00ffffff) | (o & 0xff000000);
  f3(v);
}

int main(void) {
  f4();
  if (val != 0x5e000132)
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
// DEFAULT-NEXT:     global %[[VALUE_val:[0-9]+]] val: i64 [storage=static] = widen<i64, reason=assign>(const<i32>(1577058304)) [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_abort:[0-9]+]] @abort() -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_exit:[0-9]+]] @exit(%[[VALUE0:[0-9]+]] <unnamed>: i32) -> void [linkage=external] [noreturn];
// DEFAULT-NEXT:     fn %[[VALUE_f1:[0-9]+]] @f1() -> i64 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return widen<i64, reason=return>(const<i32>(306));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f2:[0-9]+]] @f2() -> i64 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return widen<i64, reason=return>(const<i32>(1577058304));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f3:[0-9]+]] @f3(%[[VALUE_b:[0-9]+]] b: i64) -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         write<i64>(%[[VALUE_val]], read<i64>(%[[VALUE_b]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_f4:[0-9]+]] @f4() -> void [linkage=external] [fallthrough=ret_void] {
// DEFAULT-NEXT:         let %[[VALUE_v:[0-9]+]] v: i64 [storage=automatic] = call<i64, signature=fn() -> i64>(%[[VALUE_f1]]);
// DEFAULT-NEXT:         let %[[VALUE_o:[0-9]+]] o: i64 [storage=automatic] = call<i64, signature=fn() -> i64>(%[[VALUE_f2]]);
// DEFAULT-NEXT:         write<i64>(%[[VALUE_v]], or<i64>(and<i64>(read<i64>(%[[VALUE_v]]), widen<i64, reason=usual_arith>(const<i32>(16777215))), and<i64>(read<i64>(%[[VALUE_o]]), reinterpret<i64, reason=usual_arith, fits=unknown>(widen<u64, reason=usual_arith>(const<u32>(4278190080))))));
// DEFAULT-NEXT:         call<void, signature=fn(i64) -> void>(%[[VALUE_f3]], read<i64>(%[[VALUE_v]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         call<void, signature=fn() -> void>(%[[VALUE_f4]]);
// DEFAULT-NEXT:         if ne<i64>(read<i64>(%[[VALUE_val]]), widen<i64, reason=usual_arith>(const<i32>(1577058610)))
// DEFAULT-NEXT:             call<void, signature=fn() -> void>(%[[VALUE_abort]]);
// DEFAULT-NEXT:         call<void, signature=fn(i32) -> void>(%[[VALUE_exit]], const<i32>(0));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
