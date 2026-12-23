// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
struct int_between { float a; int zero[0]; float b; };
struct char_between { double a; float b; char zero[0]; float c; };
struct same { float a; float zero[0]; float b; };
struct rows { float a; struct { float x, y; } zero[0][2]; float b; };
#pragma pack(2)
struct misaligned { short a; float zero[0]; short b; };
struct wide { float a; long long zero[0]; float b; };

struct int_between int_between(struct int_between);
struct char_between char_between(struct char_between);
struct same same(struct same);
struct rows rows(struct rows);
struct misaligned misaligned(struct misaligned);
struct wide wide(struct wide);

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
// IR-NEXT:     atomic_layout = unchanged;
// IR-NEXT:     alloca [padding=8, align=16];
// IR-NEXT:     type @type[[TYPE_int_between:[0-9]+]] int_between = struct {
// IR-NEXT:         field0 a: f32;
// IR-NEXT:         field1 zero: array<i32, 0>;
// IR-NEXT:         field2 b: f32;
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4, 4]];
// IR-NEXT:     type @type[[TYPE_char_between:[0-9]+]] char_between = struct {
// IR-NEXT:         field0 a: f64;
// IR-NEXT:         field1 b: f32;
// IR-NEXT:         field2 zero: array<i8, 0>;
// IR-NEXT:         field3 c: f32;
// IR-NEXT:     } [size=16, align=8, offsets=[0, 8, 12, 12]];
// IR-NEXT:     type @type[[TYPE_same:[0-9]+]] same = struct {
// IR-NEXT:         field0 a: f32;
// IR-NEXT:         field1 zero: array<f32, 0>;
// IR-NEXT:         field2 b: f32;
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4, 4]];
// IR-NEXT:     type @type[[TYPE_rows:[0-9]+]] rows = struct {
// IR-NEXT:         field0 a: f32;
// IR-NEXT:         field1 zero: array<array<@type[[TYPE0:[0-9]+]], 2>, 0>;
// IR-NEXT:         field2 b: f32;
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4, 4]];
// IR-NEXT:     type @type[[TYPE0]] = struct {
// IR-NEXT:         field0 x: f32;
// IR-NEXT:         field1 y: f32;
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE_misaligned:[0-9]+]] misaligned = struct {
// IR-NEXT:         field0 a: i16;
// IR-NEXT:         field1 zero: array<f32, 0>;
// IR-NEXT:         field2 b: i16;
// IR-NEXT:     } [size=4, align=2, offsets=[0, 2, 2], underaligned=[1]];
// IR-NEXT:     type @type[[TYPE_wide:[0-9]+]] wide = struct {
// IR-NEXT:         field0 a: f32;
// IR-NEXT:         field1 zero: array<i64, 0>;
// IR-NEXT:         field2 b: f32;
// IR-NEXT:     } [size=8, align=2, offsets=[0, 4, 4], underaligned=[0, 1, 2]];
// IR-NEXT:     fn %[[VALUE_int_between:[0-9]+]] @int_between(%[[VALUE0:[0-9]+]] <unnamed>: @type[[TYPE_int_between]]) -> @type[[TYPE_int_between]] [linkage=external] [abi=sysv64(coerce<i64>) -> coerce<i64>];
// IR-NEXT:     fn %[[VALUE_char_between:[0-9]+]] @char_between(%[[VALUE1:[0-9]+]] <unnamed>: @type[[TYPE_char_between]]) -> @type[[TYPE_char_between]] [linkage=external] [abi=sysv64(coerce<f64, i64>) -> coerce<f64, i64>];
// IR-NEXT:     fn %[[VALUE_same:[0-9]+]] @same(%[[VALUE2:[0-9]+]] <unnamed>: @type[[TYPE_same]]) -> @type[[TYPE_same]] [linkage=external] [abi=sysv64(native_c) -> native_c];
// IR-NEXT:     fn %[[VALUE_rows:[0-9]+]] @rows(%[[VALUE3:[0-9]+]] <unnamed>: @type[[TYPE_rows]]) -> @type[[TYPE_rows]] [linkage=external] [abi=sysv64(byval<align=4>) -> sret<align=4>];
// IR-NEXT:     fn %[[VALUE_misaligned:[0-9]+]] @misaligned(%[[VALUE4:[0-9]+]] <unnamed>: @type[[TYPE_misaligned]]) -> @type[[TYPE_misaligned]] [linkage=external] [abi=sysv64(byval<align=2>) -> sret<align=2>];
// IR-NEXT:     fn %[[VALUE_wide:[0-9]+]] @wide(%[[VALUE5:[0-9]+]] <unnamed>: @type[[TYPE_wide]]) -> @type[[TYPE_wide]] [linkage=external] [abi=sysv64(byval<align=2>) -> sret<align=2>];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
