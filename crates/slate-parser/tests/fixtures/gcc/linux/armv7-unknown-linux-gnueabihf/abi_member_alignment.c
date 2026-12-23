// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
struct __attribute__((packed)) bits { signed char a : 8; long long b : 40; short c; };
struct __attribute__((aligned(8))) raised { int a, b, c; };
struct __attribute__((aligned(32))) wide { int a : 9; long long : 0; int b; };
struct __attribute__((aligned(32))) padded { float a; };
struct __attribute__((packed)) doubles { double a[4]; };
struct natural { double a[4]; };
struct __attribute__((aligned(2))) zero { long long a[0]; };

int zero_size(int, struct zero, int);
int zero_size_stack(int, int, int, int, int, struct zero, int);
int odd(int, struct bits, int);
int odd_stack(int, int, int, struct bits, struct bits);
int raised(int, struct raised);
int wide(int, struct wide);
int padded(double, struct padded);
int stacked(struct natural, struct natural, float, struct doubles);

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "armv7-unknown-linux-gnueabihf" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=4, align=4];
// IR-NEXT:         stack_alignment = 8;
// IR-NEXT:         long_double = f64;
// IR-NEXT:         storage bool [size=1, align=1];
// IR-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NEXT:         storage i64, u64 [size=8, align=8];
// IR-NEXT:         storage i128, u128 [size=16, align=8];
// IR-NEXT:         storage bf16 [size=2, align=2];
// IR-NEXT:         storage f16 [size=2, align=2];
// IR-NEXT:         storage f32 [size=4, align=4];
// IR-NEXT:         storage f64 [size=8, align=8];
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = unchanged;
// IR-NEXT:     alloca [padding=0, align=8];
// IR-NEXT:     type @type[[TYPE_bits:[0-9]+]] bits = struct {
// IR-NEXT:         field0 a: i8 : 8;
// IR-NEXT:         field1 b: i64 : 40;
// IR-NEXT:         field2 c: i16;
// IR-NEXT:     } [size=8, align=1, offsets=[0, 1, 6], bit_offsets=[Some(0), Some(8), None], bit_units=[(0, 6)], field_units=[Some(0), Some(0), None], underaligned=[2]];
// IR-NEXT:     type @type[[TYPE_raised:[0-9]+]] raised = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 b: i32;
// IR-NEXT:         field2 c: i32;
// IR-NEXT:     } [size=16, align=8, offsets=[0, 4, 8]];
// IR-NEXT:     type @type[[TYPE_wide:[0-9]+]] wide = struct {
// IR-NEXT:         field0 a: i32 : 9;
// IR-NEXT:         field1 <anonymous>: i64 : 0;
// IR-NEXT:         field2 b: i32;
// IR-NEXT:     } [size=32, align=32, offsets=[0, 8, 8], bit_offsets=[Some(0), Some(64), None], bit_units=[(0, 2)], field_units=[Some(0), None, None]];
// IR-NEXT:     type @type[[TYPE_padded:[0-9]+]] padded = struct {
// IR-NEXT:         field0 a: f32;
// IR-NEXT:     } [size=32, align=32, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_doubles:[0-9]+]] doubles = struct {
// IR-NEXT:         field0 a: array<f64, 4>;
// IR-NEXT:     } [size=32, align=1, offsets=[0], underaligned=[0]];
// IR-NEXT:     type @type[[TYPE_natural:[0-9]+]] natural = struct {
// IR-NEXT:         field0 a: array<f64, 4>;
// IR-NEXT:     } [size=32, align=8, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_zero:[0-9]+]] zero = struct {
// IR-NEXT:         field0 a: array<i64, 0>;
// IR-NEXT:     } [size=0, align=8, offsets=[0]];
// IR-NEXT:     fn %[[VALUE_zero_size:[0-9]+]] @zero_size(%[[VALUE0:[0-9]+]] <unnamed>: i32, %[[VALUE1:[0-9]+]] <unnamed>: @type[[TYPE_zero]], %[[VALUE2:[0-9]+]] <unnamed>: i32) -> i32 [linkage=external] [abi=aapcs32_hard_float skipped_registers=1 before=1(scalar, native_c, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_zero_size_stack:[0-9]+]] @zero_size_stack(%[[VALUE3:[0-9]+]] <unnamed>: i32, %[[VALUE4:[0-9]+]] <unnamed>: i32, %[[VALUE5:[0-9]+]] <unnamed>: i32, %[[VALUE6:[0-9]+]] <unnamed>: i32, %[[VALUE7:[0-9]+]] <unnamed>: i32, %[[VALUE8:[0-9]+]] <unnamed>: @type[[TYPE_zero]], %[[VALUE9:[0-9]+]] <unnamed>: i32) -> i32 [linkage=external] [abi=aapcs32_hard_float skipped_registers=1 before=5(scalar, scalar, scalar, scalar, scalar, native_c, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_odd:[0-9]+]] @odd(%[[VALUE10:[0-9]+]] <unnamed>: i32, %[[VALUE11:[0-9]+]] <unnamed>: @type[[TYPE_bits]], %[[VALUE12:[0-9]+]] <unnamed>: i32) -> i32 [linkage=external] [abi=aapcs32_hard_float(scalar, coerce<i64>, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_odd_stack:[0-9]+]] @odd_stack(%[[VALUE13:[0-9]+]] <unnamed>: i32, %[[VALUE14:[0-9]+]] <unnamed>: i32, %[[VALUE15:[0-9]+]] <unnamed>: i32, %[[VALUE16:[0-9]+]] <unnamed>: @type[[TYPE_bits]], %[[VALUE17:[0-9]+]] <unnamed>: @type[[TYPE_bits]]) -> i32 [linkage=external] [abi=aapcs32_hard_float(scalar, scalar, scalar, coerce<i64>, coerce<i64>) -> scalar];
// IR-NEXT:     fn %[[VALUE_raised:[0-9]+]] @raised(%[[VALUE18:[0-9]+]] <unnamed>: i32, %[[VALUE19:[0-9]+]] <unnamed>: @type[[TYPE_raised]]) -> i32 [linkage=external] [abi=aapcs32_hard_float(scalar, coerce<i32, i32, i32, i32>) -> scalar];
// IR-NEXT:     fn %[[VALUE_wide:[0-9]+]] @wide(%[[VALUE20:[0-9]+]] <unnamed>: i32, %[[VALUE21:[0-9]+]] <unnamed>: @type[[TYPE_wide]]) -> i32 [linkage=external] [abi=aapcs32_hard_float(scalar, coerce<i64, i64, i64, i64>) -> scalar];
// IR-NEXT:     fn %[[VALUE_padded:[0-9]+]] @padded(%[[VALUE22:[0-9]+]] <unnamed>: f64, %[[VALUE23:[0-9]+]] <unnamed>: @type[[TYPE_padded]]) -> i32 [linkage=external] [abi=aapcs32_hard_float(scalar, coerce<i32, i32, i32, i32, i32, i32, i32, i32>) -> scalar];
// IR-NEXT:     fn %[[VALUE_stacked:[0-9]+]] @stacked(%[[VALUE24:[0-9]+]] <unnamed>: @type[[TYPE_natural]], %[[VALUE25:[0-9]+]] <unnamed>: @type[[TYPE_natural]], %[[VALUE26:[0-9]+]] <unnamed>: f32, %[[VALUE27:[0-9]+]] <unnamed>: @type[[TYPE_doubles]]) -> i32 [linkage=external] [abi=aapcs32_hard_float(native_c, native_c, scalar, arm_vfp_stack<unused=0>) -> scalar];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
