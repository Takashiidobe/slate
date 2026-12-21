#include <stddefer.h>

int g(void);
void h(int);

void f(void) {
  int x = 0;
  defer h(g());
  defer {
    int y = 1;
    x += y;
  }
}

// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS IR -fdefer-ts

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
// IR-NEXT:     fn %[[VALUE_g:[0-9]+]] @g() -> i32 [linkage=external];
// IR-NEXT:     fn %[[VALUE_h:[0-9]+]] @h(%[[VALUE0:[0-9]+]] <unnamed>: i32) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_f:[0-9]+]] @f() -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE_x:[0-9]+]] x: i32 [storage=automatic] = const<i32>(0);
// IR-NEXT:         defer {
// IR-NEXT:             call<void, signature=fn(i32) -> void>(%[[VALUE_h]], call<i32, signature=fn() -> i32>(%[[VALUE_g]]));
// IR-NEXT:         }
// IR-NEXT:         defer {
// IR-NEXT:             let %[[VALUE_y:[0-9]+]] y: i32 [storage=automatic] = const<i32>(1);
// IR-NEXT:             update<i32, result=new>(%[[VALUE_x]], add<i32, overflow=ub>(old<i32>, read<i32>(%[[VALUE_y]])));
// IR-NEXT:         }
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
