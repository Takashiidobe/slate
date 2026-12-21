int (*undeclared)(int) = __builtin_abs;

long declared_later(int flag) {
  long (*p)(long) = flag ? __builtin_labs : 0;
  return p(-2L);
}

long labs(long);

int abs(int);
int (*declared)(int) = __builtin_abs;

// SLATE-FILECHECK-STD DEFAULT gnu17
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
// DEFAULT-NEXT:     global %[[VALUE_undeclared:[0-9]+]] undeclared: ptr<fn(i32) -> i32> [storage=static] = function_decay<ptr<fn(i32) -> i32>>(%[[VALUE_abs:[0-9]+]]) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_declared:[0-9]+]] declared: ptr<fn(i32) -> i32> [storage=static] = function_decay<ptr<fn(i32) -> i32>>(%[[VALUE_abs]]) [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_declared_later:[0-9]+]] @declared_later(%[[VALUE_flag:[0-9]+]] flag: i32) -> i64 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_p:[0-9]+]] p: ptr<fn(i64) -> i64> [storage=automatic] = conditional<ptr<fn(i64) -> i64>>(ne<i32>(read<i32>(%[[VALUE_flag]]), const<i32>(0)), function_decay<ptr<fn(i64) -> i64>>(%[[VALUE_labs:[0-9]+]]), null<ptr<fn(i64) -> i64>>);
// DEFAULT-NEXT:         return call<i64, signature=fn(i64) -> i64>(read<ptr<fn(i64) -> i64>>(%[[VALUE_p]]), neg<i64, overflow=ub>(const<i64>(2)));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_labs]] @labs(%[[VALUE0:[0-9]+]] <unnamed>: i64) -> i64 [linkage=external] [memory=none];
// DEFAULT-NEXT:     fn %[[VALUE_abs]] @abs(%[[VALUE1:[0-9]+]] <unnamed>: i32) -> i32 [linkage=external] [memory=none];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
