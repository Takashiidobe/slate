// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

struct plain { int a; float b; };
struct flexible { int n; int tail[]; };
struct nested_flexible { double d; struct flexible inner; };
union flexible_member { double d; struct flexible inner; };
struct zero_tail { float f; int tail[0]; };
struct halves { _Float16 a, b; };
struct half_float { _Float16 a; float b; };
struct double_half { double d; _Float16 h; };
struct brain_floats { __bf16 a, b; };
struct long_double { long double x; };
struct quad { __float128 q; };
union half_or_float { _Float16 h; float f; };
struct half_int { _Float16 h; int i; };

struct plain plain(struct plain value) { return value; }
struct flexible flexible(struct flexible value) { return value; }
struct nested_flexible nested_flexible(struct nested_flexible value) { return value; }
union flexible_member flexible_member(union flexible_member value) { return value; }
struct zero_tail zero_tail(struct zero_tail value) { return value; }
struct halves halves(struct halves value) { return value; }
struct half_float half_float(struct half_float value) { return value; }
struct double_half double_half(struct double_half value) { return value; }
struct brain_floats brain_floats(struct brain_floats value) { return value; }
struct long_double long_double(struct long_double value) { return value; }
struct quad quad(struct quad value) { return value; }
union half_or_float half_or_float(union half_or_float value) { return value; }
struct half_int half_int(struct half_int value) { return value; }
_Complex _Float16 complex_half(_Complex _Float16 value) { return value; }
_Complex __float128 complex_quad(_Complex __float128 value) { return value; }
_Complex long double complex_long_double(_Complex long double value) { return value; }
_Complex float complex_float(_Complex float value) { return value; }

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
// IR-NEXT:     type @type[[TYPE_plain:[0-9]+]] plain = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 b: f32;
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE_flexible:[0-9]+]] flexible = struct {
// IR-NEXT:         field0 n: i32;
// IR-NEXT:         field1 tail: array<i32, incomplete>;
// IR-NEXT:     } [size=4, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE_nested_flexible:[0-9]+]] nested_flexible = struct {
// IR-NEXT:         field0 d: f64;
// IR-NEXT:         field1 inner: @type[[TYPE_flexible]];
// IR-NEXT:     } [size=16, align=8, offsets=[0, 8]];
// IR-NEXT:     type @type[[TYPE_flexible_member:[0-9]+]] flexible_member = union {
// IR-NEXT:         field0 d: f64;
// IR-NEXT:         field1 inner: @type[[TYPE_flexible]];
// IR-NEXT:     } [size=8, align=8, offsets=[0, 0]];
// IR-NEXT:     type @type[[TYPE_zero_tail:[0-9]+]] zero_tail = struct {
// IR-NEXT:         field0 f: f32;
// IR-NEXT:         field1 tail: array<i32, 0>;
// IR-NEXT:     } [size=4, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE_halves:[0-9]+]] halves = struct {
// IR-NEXT:         field0 a: f16;
// IR-NEXT:         field1 b: f16;
// IR-NEXT:     } [size=4, align=2, offsets=[0, 2]];
// IR-NEXT:     type @type[[TYPE_half_float:[0-9]+]] half_float = struct {
// IR-NEXT:         field0 a: f16;
// IR-NEXT:         field1 b: f32;
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE_double_half:[0-9]+]] double_half = struct {
// IR-NEXT:         field0 d: f64;
// IR-NEXT:         field1 h: f16;
// IR-NEXT:     } [size=16, align=8, offsets=[0, 8]];
// IR-NEXT:     type @type[[TYPE_brain_floats:[0-9]+]] brain_floats = struct {
// IR-NEXT:         field0 a: bf16;
// IR-NEXT:         field1 b: bf16;
// IR-NEXT:     } [size=4, align=2, offsets=[0, 2]];
// IR-NEXT:     type @type[[TYPE_long_double:[0-9]+]] long_double = struct {
// IR-NEXT:         field0 x: f80;
// IR-NEXT:     } [size=16, align=16, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_quad:[0-9]+]] quad = struct {
// IR-NEXT:         field0 q: f128;
// IR-NEXT:     } [size=16, align=16, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_half_or_float:[0-9]+]] half_or_float = union {
// IR-NEXT:         field0 h: f16;
// IR-NEXT:         field1 f: f32;
// IR-NEXT:     } [size=4, align=4, offsets=[0, 0]];
// IR-NEXT:     type @type[[TYPE_half_int:[0-9]+]] half_int = struct {
// IR-NEXT:         field0 h: f16;
// IR-NEXT:         field1 i: i32;
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// IR-NEXT:     fn %[[VALUE_plain:[0-9]+]] @plain(%[[VALUE_value:[0-9]+]] value: @type[[TYPE_plain]]) -> @type[[TYPE_plain]] [linkage=external] [abi=sysv64(native_c) -> native_c] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_plain]], reason=return>(read<@type[[TYPE_plain]]>(%[[VALUE_value]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_flexible:[0-9]+]] @flexible(%[[VALUE_value_2:[0-9]+]] value: @type[[TYPE_flexible]]) -> @type[[TYPE_flexible]] [linkage=external] [abi=sysv64(byval<align=4>) -> sret<align=4>] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_flexible]], reason=return>(read<@type[[TYPE_flexible]]>(%[[VALUE_value_2]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_nested_flexible:[0-9]+]] @nested_flexible(%[[VALUE_value_3:[0-9]+]] value: @type[[TYPE_nested_flexible]]) -> @type[[TYPE_nested_flexible]] [linkage=external] [abi=sysv64(byval<align=8>) -> sret<align=8>] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_nested_flexible]], reason=return>(read<@type[[TYPE_nested_flexible]]>(%[[VALUE_value_3]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_flexible_member:[0-9]+]] @flexible_member(%[[VALUE_value_4:[0-9]+]] value: @type[[TYPE_flexible_member]]) -> @type[[TYPE_flexible_member]] [linkage=external] [abi=sysv64(byval<align=8>) -> sret<align=8>] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_flexible_member]], reason=return>(read<@type[[TYPE_flexible_member]]>(%[[VALUE_value_4]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_zero_tail:[0-9]+]] @zero_tail(%[[VALUE_value_5:[0-9]+]] value: @type[[TYPE_zero_tail]]) -> @type[[TYPE_zero_tail]] [linkage=external] [abi=sysv64(native_c) -> native_c] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_zero_tail]], reason=return>(read<@type[[TYPE_zero_tail]]>(%[[VALUE_value_5]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_halves:[0-9]+]] @halves(%[[VALUE_value_6:[0-9]+]] value: @type[[TYPE_halves]]) -> @type[[TYPE_halves]] [linkage=external] [abi=sysv64(coerce<pair<f16>>) -> coerce<pair<f16>>] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_halves]], reason=return>(read<@type[[TYPE_halves]]>(%[[VALUE_value_6]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_half_float:[0-9]+]] @half_float(%[[VALUE_value_7:[0-9]+]] value: @type[[TYPE_half_float]]) -> @type[[TYPE_half_float]] [linkage=external] [abi=sysv64(coerce<quad<f16>>) -> coerce<quad<f16>>] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_half_float]], reason=return>(read<@type[[TYPE_half_float]]>(%[[VALUE_value_7]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_double_half:[0-9]+]] @double_half(%[[VALUE_value_8:[0-9]+]] value: @type[[TYPE_double_half]]) -> @type[[TYPE_double_half]] [linkage=external] [abi=sysv64(coerce<f64, f16>) -> coerce<f64, f16>] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_double_half]], reason=return>(read<@type[[TYPE_double_half]]>(%[[VALUE_value_8]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_brain_floats:[0-9]+]] @brain_floats(%[[VALUE_value_9:[0-9]+]] value: @type[[TYPE_brain_floats]]) -> @type[[TYPE_brain_floats]] [linkage=external] [abi=sysv64(coerce<pair<bf16>>) -> coerce<pair<bf16>>] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_brain_floats]], reason=return>(read<@type[[TYPE_brain_floats]]>(%[[VALUE_value_9]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_long_double:[0-9]+]] @long_double(%[[VALUE_value_10:[0-9]+]] value: @type[[TYPE_long_double]]) -> @type[[TYPE_long_double]] [linkage=external] [abi=sysv64(byval<align=16>) -> coerce<f80>] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_long_double]], reason=return>(read<@type[[TYPE_long_double]]>(%[[VALUE_value_10]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_quad:[0-9]+]] @quad(%[[VALUE_value_11:[0-9]+]] value: @type[[TYPE_quad]]) -> @type[[TYPE_quad]] [linkage=external] [abi=sysv64(coerce<f128>) -> coerce<f128>] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_quad]], reason=return>(read<@type[[TYPE_quad]]>(%[[VALUE_value_11]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_half_or_float:[0-9]+]] @half_or_float(%[[VALUE_value_12:[0-9]+]] value: @type[[TYPE_half_or_float]]) -> @type[[TYPE_half_or_float]] [linkage=external] [abi=sysv64(coerce<f32>) -> coerce<f32>] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_half_or_float]], reason=return>(read<@type[[TYPE_half_or_float]]>(%[[VALUE_value_12]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_half_int:[0-9]+]] @half_int(%[[VALUE_value_13:[0-9]+]] value: @type[[TYPE_half_int]]) -> @type[[TYPE_half_int]] [linkage=external] [abi=sysv64(native_c) -> native_c] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_half_int]], reason=return>(read<@type[[TYPE_half_int]]>(%[[VALUE_value_13]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_complex_half:[0-9]+]] @complex_half(%[[VALUE_value_14:[0-9]+]] value: complex<f16>) -> complex<f16> [linkage=external] [abi=sysv64(coerce<pair<f16>>) -> coerce<pair<f16>>] [fallthrough=ub_if_used] {
// IR-NEXT:         return read<complex<f16>>(%[[VALUE_value_14]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_complex_quad:[0-9]+]] @complex_quad(%[[VALUE_value_15:[0-9]+]] value: complex<f128>) -> complex<f128> [linkage=external] [abi=sysv64(byval<align=16>) -> sret<align=16>] [fallthrough=ub_if_used] {
// IR-NEXT:         return read<complex<f128>>(%[[VALUE_value_15]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_complex_long_double:[0-9]+]] @complex_long_double(%[[VALUE_value_16:[0-9]+]] value: complex<f80>) -> complex<f80> [linkage=external] [abi=sysv64(byval<align=16>) -> coerce<f80, f80>] [fallthrough=ub_if_used] {
// IR-NEXT:         return read<complex<f80>>(%[[VALUE_value_16]]);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_complex_float:[0-9]+]] @complex_float(%[[VALUE_value_17:[0-9]+]] value: complex<f32>) -> complex<f32> [linkage=external] [abi=sysv64(native_c) -> native_c] [fallthrough=ub_if_used] {
// IR-NEXT:         return read<complex<f32>>(%[[VALUE_value_17]]);
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
