#if !__has_attribute(sseregparm)
#error sseregparm
#endif

__attribute__((sseregparm)) double plain(double x, int n);
__attribute__((sseregparm, stdcall)) float with_stdcall(float x);
__attribute__((stdcall)) __attribute__((sseregparm)) float after_stdcall(float x);
__attribute__((sseregparm, regparm(2))) float with_regparm(int a, float x);
__attribute__((sseregparm, fastcall)) float with_fastcall(int a, float x);
__attribute__((sseregparm)) int integers(int a, long double b);
__attribute__((sseregparm)) int variadic(double x, ...);

double plain(double x, int n) { return x * n; }

double call(void) {
  double (*pointer)(double, int) __attribute__((sseregparm)) = plain;
  return pointer(1.0, 2) + with_stdcall(1) + after_stdcall(2) + with_regparm(1, 2) +
         with_fastcall(3, 4) + integers(5, 6) + variadic(7.0);
}

// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-PREFIX-ARGS DEFAULT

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
// DEFAULT-NEXT:     atomic_layout = unchanged;
// DEFAULT-NEXT:     alloca [padding=12, align=16];
// DEFAULT-NEXT:     fn %[[VALUE_plain:[0-9]+]] @plain(%[[VALUE_x:[0-9]+]] x: f64, %[[VALUE_n:[0-9]+]] n: i32) -> f64 [linkage=external] [abi=x86_cdecl sseregparm(scalar, scalar) -> scalar] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return float_narrow<f64>(mul<f80>(float_widen<f80>(read<f64>(%[[VALUE_x]])), int_to_float<f80>(read<i32>(%[[VALUE_n]]))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_with_stdcall:[0-9]+]] @with_stdcall(%[[VALUE_x_2:[0-9]+]] x: f32) -> f32 [linkage=external] [abi=x86_cdecl stdcall sseregparm(scalar) -> scalar];
// DEFAULT-NEXT:     fn %[[VALUE_after_stdcall:[0-9]+]] @after_stdcall(%[[VALUE_x_3:[0-9]+]] x: f32) -> f32 [linkage=external] [abi=x86_cdecl stdcall sseregparm(scalar) -> scalar];
// DEFAULT-NEXT:     fn %[[VALUE_with_regparm:[0-9]+]] @with_regparm(%[[VALUE_a:[0-9]+]] a: i32, %[[VALUE_x_4:[0-9]+]] x: f32) -> f32 [linkage=external] [abi=x86_cdecl regparm(2) sseregparm(scalar, scalar) -> scalar];
// DEFAULT-NEXT:     fn %[[VALUE_with_fastcall:[0-9]+]] @with_fastcall(%[[VALUE_a_2:[0-9]+]] a: i32, %[[VALUE_x_5:[0-9]+]] x: f32) -> f32 [linkage=external] [abi=x86_cdecl fastcall sseregparm(scalar, scalar) -> scalar];
// DEFAULT-NEXT:     fn %[[VALUE_integers:[0-9]+]] @integers(%[[VALUE_a_3:[0-9]+]] a: i32, %[[VALUE_b:[0-9]+]] b: f80) -> i32 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_variadic:[0-9]+]] @variadic(%[[VALUE_x_6:[0-9]+]] x: f64, ...) -> i32 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_call:[0-9]+]] @call() -> f64 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         let %[[VALUE_pointer:[0-9]+]] pointer: ptr<fn sseregparm(f64, i32) -> f64> [storage=automatic] = function_decay<ptr<fn sseregparm(f64, i32) -> f64>>(%[[VALUE_plain]]);
// DEFAULT-NEXT:         return float_narrow<f64>(add<f80>(add<f80>(add<f80>(add<f80>(add<f80>(add<f80>(float_widen<f80>(call<f64, abi=x86_cdecl sseregparm(scalar, scalar) -> scalar>(read<ptr<fn sseregparm(f64, i32) -> f64>>(%[[VALUE_pointer]]), const<f64>(1.0), const<i32>(2))), float_widen<f80>(float_widen<f64>(call<f32, abi=x86_cdecl stdcall sseregparm(scalar) -> scalar>(%[[VALUE_with_stdcall]], int_to_float<f32>(const<i32>(1)))))), float_widen<f80>(float_widen<f64>(call<f32, abi=x86_cdecl stdcall sseregparm(scalar) -> scalar>(%[[VALUE_after_stdcall]], int_to_float<f32>(const<i32>(2)))))), float_widen<f80>(float_widen<f64>(call<f32, abi=x86_cdecl regparm(2) sseregparm(scalar, scalar) -> scalar>(%[[VALUE_with_regparm]], const<i32>(1), int_to_float<f32>(const<i32>(2)))))), float_widen<f80>(float_widen<f64>(call<f32, abi=x86_cdecl fastcall sseregparm(scalar, scalar) -> scalar>(%[[VALUE_with_fastcall]], const<i32>(3), int_to_float<f32>(const<i32>(4)))))), int_to_float<f80>(call<i32>(%[[VALUE_integers]], const<i32>(5), int_to_float<f80>(const<i32>(6))))), int_to_float<f80>(call<i32>(%[[VALUE_variadic]], const<f64>(7.0)))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
