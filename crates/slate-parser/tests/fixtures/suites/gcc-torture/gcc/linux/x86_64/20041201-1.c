/* PR rtl-opt/15289 */

typedef struct {
  _Complex char a;
  _Complex char b;
} Scc2;

Scc2 s = {1 + 2i, 3 + 4i};

int checkScc2(Scc2 s) { return s.a != 1 + 2i || s.b != 3 + 4i; }

int main(void) { return checkScc2(s); }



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
// DEFAULT-NEXT:     type @type[[TYPE0:[0-9]+]] = struct {
// DEFAULT-NEXT:         field0 a: complex<i8>;
// DEFAULT-NEXT:         field1 b: complex<i8>;
// DEFAULT-NEXT:     } [size=4, align=1, offsets=[0, 2]];
// DEFAULT-NEXT:     type @type[[TYPE_Scc2:[0-9]+]] Scc2 = @type[[TYPE0]];
// DEFAULT-NEXT:     global %[[VALUE_s:[0-9]+]] s: @type[[TYPE0]] [storage=static] = aggregate<@type[[TYPE0]], zero_fill=false>(field0 = complex_convert<complex<i8>, reason=assign, fits=unknown>(add<complex<i32>, complex=true, overflow=ub>(const<i32>(1), aggregate<complex<i32>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(2)))), field1 = complex_convert<complex<i8>, reason=assign, fits=unknown>(add<complex<i32>, complex=true, overflow=ub>(const<i32>(3), aggregate<complex<i32>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(4))))) [linkage=external] [c="Scc2"];
// DEFAULT-NEXT:     fn %[[VALUE_checkScc2:[0-9]+]] @checkScc2(%[[VALUE_s_2:[0-9]+]] s: @type[[TYPE0]] [c="Scc2"]) -> i32 [linkage=external] [abi=sysv64(native_c) -> scalar] [fallthrough=ub_if_used] [c="int(Scc2)"] {
// DEFAULT-NEXT:         return from_bool<i32, reason=return>(logical_or<bool>(ne<complex<i32>>(complex_convert<complex<i32>, reason=usual_arith>(read<complex<i8>>(field0(%[[VALUE_s_2]]))), add<complex<i32>, complex=true, overflow=ub>(const<i32>(1), aggregate<complex<i32>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(2)))), ne<complex<i32>>(complex_convert<complex<i32>, reason=usual_arith>(read<complex<i8>>(field1(%[[VALUE_s_2]]))), add<complex<i32>, complex=true, overflow=ub>(const<i32>(3), aggregate<complex<i32>, zero_fill=false>(index0 = const<i32>(0), index1 = const<i32>(4))))));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_main:[0-9]+]] @main() -> i32 [linkage=external] [fallthrough=ret_zero] {
// DEFAULT-NEXT:         return call<i32, signature=fn(@type[[TYPE0]]) -> i32, abi=sysv64(native_c) -> scalar>(%[[VALUE_checkScc2]], copy<@type[[TYPE0]], reason=arg>(read<@type[[TYPE0]]>(%[[VALUE_s]]) [c="Scc2"]) [c="Scc2"]);
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
