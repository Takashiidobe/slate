typedef int __attribute__((regparm(1 + 2))) callback(int);
int invoke(callback *f, int x) { return f(x); }
int stack(int x) __attribute__((regparm(0)));
int stack(int x) { return x; }
__attribute__((regparm(3))) int regs(int x) { return x; }
__attribute__((regparm(2))) int both(int x) __attribute__((stdcall));
int both(int x) { return x; }
__attribute__((regparm(1))) int var(int x, ...) { return x; }

// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-DEFINES THREE
// SLATE-FILECHECK-PREFIX-ARGS THREE -mregparm=3

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: module {
// DEFAULT-NEXT:     target "i686-unknown-linux-gnu" {
// DEFAULT-NEXT:         endian = little;
// DEFAULT-NEXT:         pointer [size=4, align=4];
// DEFAULT-NEXT:         stack_alignment = 16;
// DEFAULT-NEXT:         long_double = f80;
// DEFAULT-NEXT:         storage bool [size=1, align=1];
// DEFAULT-NEXT:         storage i8, u8 [size=1, align=1];
// DEFAULT-NEXT:         storage i16, u16 [size=2, align=2];
// DEFAULT-NEXT:         storage i32, u32 [size=4, align=4];
// DEFAULT-NEXT:         storage i64, u64 [size=8, align=4];
// DEFAULT-NEXT:         storage i128, u128 [size=16, align=16];
// DEFAULT-NEXT:         storage bf16 [size=2, align=2];
// DEFAULT-NEXT:         storage f16 [size=2, align=2];
// DEFAULT-NEXT:         storage f32 [size=4, align=4];
// DEFAULT-NEXT:         storage f64 [size=8, align=4];
// DEFAULT-NEXT:         storage f80 [size=12, align=4];
// DEFAULT-NEXT:         storage f128 [size=16, align=16];
// DEFAULT-NEXT:         storage d32 [size=4, align=4];
// DEFAULT-NEXT:         storage d64 [size=8, align=8];
// DEFAULT-NEXT:         storage d128 [size=16, align=16];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     atomic_layout = promote;
// DEFAULT-NEXT:     type @type[[TYPE_callback:[0-9]+]] callback = fn regparm(3)(i32) -> i32;
// DEFAULT-NEXT:     fn %[[VALUE_invoke:[0-9]+]] @invoke(%[[VALUE_f:[0-9]+]] f: ptr<fn regparm(3)(i32) -> i32> [c="callback *"], %[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] [c="int(callback *, int)"] {
// DEFAULT-NEXT:         return call<i32, abi=x86_cdecl regparm(3)(scalar) -> scalar>(read<ptr<fn regparm(3)(i32) -> i32>>(%[[VALUE_f]]) [c="callback *"], read<i32>(%[[VALUE_x]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_stack:[0-9]+]] @stack(%[[VALUE_x_2:[0-9]+]] x: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_x_2]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_regs:[0-9]+]] @regs(%[[VALUE_x_3:[0-9]+]] x: i32) -> i32 [linkage=external] [abi=x86_cdecl regparm(3)(scalar) -> scalar] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_x_3]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_both:[0-9]+]] @both(%[[VALUE_x_4:[0-9]+]] x: i32) -> i32 [linkage=external] [abi=x86_cdecl stdcall regparm(2)(scalar) -> scalar] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_x_4]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_var:[0-9]+]] @var(%[[VALUE_x_5:[0-9]+]] x: i32, ...) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return read<i32>(%[[VALUE_x_5]]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
// SLATE-FILECHECK-BEGIN THREE
// THREE: module {
// THREE-NEXT:     target "i686-unknown-linux-gnu" {
// THREE-NEXT:         endian = little;
// THREE-NEXT:         pointer [size=4, align=4];
// THREE-NEXT:         stack_alignment = 16;
// THREE-NEXT:         long_double = f80;
// THREE-NEXT:         storage bool [size=1, align=1];
// THREE-NEXT:         storage i8, u8 [size=1, align=1];
// THREE-NEXT:         storage i16, u16 [size=2, align=2];
// THREE-NEXT:         storage i32, u32 [size=4, align=4];
// THREE-NEXT:         storage i64, u64 [size=8, align=4];
// THREE-NEXT:         storage i128, u128 [size=16, align=16];
// THREE-NEXT:         storage bf16 [size=2, align=2];
// THREE-NEXT:         storage f16 [size=2, align=2];
// THREE-NEXT:         storage f32 [size=4, align=4];
// THREE-NEXT:         storage f64 [size=8, align=4];
// THREE-NEXT:         storage f80 [size=12, align=4];
// THREE-NEXT:         storage f128 [size=16, align=16];
// THREE-NEXT:         storage d32 [size=4, align=4];
// THREE-NEXT:         storage d64 [size=8, align=8];
// THREE-NEXT:         storage d128 [size=16, align=16];
// THREE-NEXT:     }
// THREE-NEXT:     atomic_layout = promote;
// THREE-NEXT:     machine [regparm=3];
// THREE-NEXT:     type @type[[TYPE_callback:[0-9]+]] callback = fn(i32) -> i32;
// THREE-NEXT:     fn %[[VALUE_invoke:[0-9]+]] @invoke(%[[VALUE_f:[0-9]+]] f: ptr<fn(i32) -> i32> [c="callback *"], %[[VALUE_x:[0-9]+]] x: i32) -> i32 [linkage=external] [abi=x86_cdecl regparm=3(scalar, scalar) -> scalar] [fallthrough=ub_if_used] [c="int(callback *, int)"] {
// THREE-NEXT:         return call<i32, abi=x86_cdecl regparm=3(scalar) -> scalar>(read<ptr<fn(i32) -> i32>>(%[[VALUE_f]]) [c="callback *"], read<i32>(%[[VALUE_x]]));
// THREE-NEXT:     }
// THREE-NEXT:     fn %[[VALUE_stack:[0-9]+]] @stack(%[[VALUE_x_2:[0-9]+]] x: i32) -> i32 [linkage=external] [abi=x86_cdecl regparm(0) skipped_registers=3 before=0(scalar) -> scalar] [fallthrough=ub_if_used] {
// THREE-NEXT:         return read<i32>(%[[VALUE_x_2]]);
// THREE-NEXT:     }
// THREE-NEXT:     fn %[[VALUE_regs:[0-9]+]] @regs(%[[VALUE_x_3:[0-9]+]] x: i32) -> i32 [linkage=external] [abi=x86_cdecl regparm=3(scalar) -> scalar] [fallthrough=ub_if_used] {
// THREE-NEXT:         return read<i32>(%[[VALUE_x_3]]);
// THREE-NEXT:     }
// THREE-NEXT:     fn %[[VALUE_both:[0-9]+]] @both(%[[VALUE_x_4:[0-9]+]] x: i32) -> i32 [linkage=external] [abi=x86_cdecl stdcall regparm(2)(scalar) -> scalar] [fallthrough=ub_if_used] {
// THREE-NEXT:         return read<i32>(%[[VALUE_x_4]]);
// THREE-NEXT:     }
// THREE-NEXT:     fn %[[VALUE_var:[0-9]+]] @var(%[[VALUE_x_5:[0-9]+]] x: i32, ...) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// THREE-NEXT:         return read<i32>(%[[VALUE_x_5]]);
// THREE-NEXT:     }
// THREE-NEXT: }
// SLATE-FILECHECK-END THREE
