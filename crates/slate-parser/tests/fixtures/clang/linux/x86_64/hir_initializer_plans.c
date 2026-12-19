struct P { int x; short y; };
struct Q { struct P p[2]; char name[4]; double _Complex z; };

int next(void);

int locals(long wide, float f) {
    int range[4] = {[0 ... 2] = next()};
    struct Q q = {1, wide, {f}, "ab", {1.0f, f}};
    short *s = (short[]){wide, f};
    return range[3] + q.p[1].y + s[1];
}

// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS -std=c23 --dump-ir --compact-ir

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
// IR-NEXT:     type @type[[TYPE_P:[0-9]+]] P = struct {
// IR-NEXT:         field0 x: i32;
// IR-NEXT:         field1 y: i16;
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE_Q:[0-9]+]] Q = struct {
// IR-NEXT:         field0 p: array<@type[[TYPE_P]], 2>;
// IR-NEXT:         field1 name: array<i8, 4>;
// IR-NEXT:         field2 z: complex<f64>;
// IR-NEXT:     } [size=40, align=8, offsets=[0, 16, 24]];
// IR-NEXT:     fn %[[VALUE_next:[0-9]+]] @next() -> i32 [linkage=external];
// IR-NEXT:     fn %[[VALUE_locals:[0-9]+]] @locals(%[[VALUE_wide:[0-9]+]] wide: i64, %[[VALUE_f:[0-9]+]] f: f32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_range:[0-9]+]] range: array<i32, 4> [storage=automatic] [align=16] = aggregate<array<i32, 4>, zero_fill=true>(index0..=2 = call<i32>(%[[VALUE_next]]));
// IR-NEXT:         let %[[VALUE_q:[0-9]+]] q: @type[[TYPE_Q]] [storage=automatic] = aggregate<@type[[TYPE_Q]], zero_fill=false>(field0 = aggregate<array<@type[[TYPE_P]], 2>, zero_fill=false>(index0 = aggregate<@type[[TYPE_P]], zero_fill=false>(field0 = const<i32>(1), field1 = truncate<i16>(read<i64>(%[[VALUE_wide]]))), index1 = aggregate<@type[[TYPE_P]], zero_fill=true>(field0 = float_to_int<i32>(read<f32>(%[[VALUE_f]])))), field1 = code_units<array<i8, 4>>([97, 98, 0, 0]), field2 = aggregate<complex<f64>, zero_fill=false>(index0 = float_widen<f64>(const<f32>(1.0)), index1 = float_widen<f64>(read<f32>(%[[VALUE_f]]))));
// IR-NEXT:         let %[[VALUE_s:[0-9]+]] s: ptr<i16> [storage=automatic] = array_decay<ptr<i16>, length=Some(2)>(compound_literal %[[VALUE0:[0-9]+]] [storage=automatic] = aggregate<array<i16, 2>, zero_fill=false>(index0 = truncate<i16>(read<i64>(%[[VALUE_wide]])), index1 = float_to_int<i16>(read<f32>(%[[VALUE_f]]))));
// IR-NEXT:         return add<i32>(add<i32>(read<i32>(deref(ptr_offset<ptr<i32>, subtract=false>(array_decay<ptr<i32>, length=Some(4)>(%[[VALUE_range]]), const<i32>(3)))), widen<i32>(read<i16>(field1(deref(ptr_offset<ptr<@type[[TYPE_P]]>, subtract=false>(array_decay<ptr<@type[[TYPE_P]]>, length=Some(2)>(field0(%[[VALUE_q]])), const<i32>(1))))))), widen<i32>(read<i16>(deref(ptr_offset<ptr<i16>, subtract=false>(read<ptr<i16>>(%[[VALUE_s]]), const<i32>(1))))));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
