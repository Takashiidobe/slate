// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir -mfp16-format=ieee

struct halves { _Float16 a, b; };
struct four { _Float16 a[4]; };
struct halves pair(struct halves x) { return x; }
struct four array(struct four x) { return x; }

int spill(struct four, struct four, struct four, struct four, struct four);
int partial(struct four, struct four, struct four, struct halves, struct four);

struct doubles { double a[4]; };
struct three { _Float16 a[3]; };
int holes(float, struct doubles, struct three, struct four);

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
// IR-NEXT:     type @type[[TYPE_halves:[0-9]+]] halves = struct {
// IR-NEXT:         field0 a: f16;
// IR-NEXT:         field1 b: f16;
// IR-NEXT:     } [size=4, align=2, offsets=[0, 2]];
// IR-NEXT:     type @type[[TYPE_four:[0-9]+]] four = struct {
// IR-NEXT:         field0 a: array<f16, 4>;
// IR-NEXT:     } [size=8, align=2, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_doubles:[0-9]+]] doubles = struct {
// IR-NEXT:         field0 a: array<f64, 4>;
// IR-NEXT:     } [size=32, align=8, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_three:[0-9]+]] three = struct {
// IR-NEXT:         field0 a: array<f16, 3>;
// IR-NEXT:     } [size=6, align=2, offsets=[0]];
// IR-NEXT:     fn %[[VALUE_pair:[0-9]+]] @pair(%[[VALUE_x:[0-9]+]] x: @type[[TYPE_halves]]) -> @type[[TYPE_halves]] [linkage=external] [abi=aapcs32_hard_float(native_c) -> coerce<f16>] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_halves]], reason=return>(read<@type[[TYPE_halves]]>(%[[VALUE_x]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_array:[0-9]+]] @array(%[[VALUE_x_2:[0-9]+]] x: @type[[TYPE_four]]) -> @type[[TYPE_four]] [linkage=external] [abi=aapcs32_hard_float(native_c) -> coerce<f16>] [fallthrough=ub_if_used] {
// IR-NEXT:         return copy<@type[[TYPE_four]], reason=return>(read<@type[[TYPE_four]]>(%[[VALUE_x_2]]));
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_spill:[0-9]+]] @spill(%[[VALUE0:[0-9]+]] <unnamed>: @type[[TYPE_four]], %[[VALUE1:[0-9]+]] <unnamed>: @type[[TYPE_four]], %[[VALUE2:[0-9]+]] <unnamed>: @type[[TYPE_four]], %[[VALUE3:[0-9]+]] <unnamed>: @type[[TYPE_four]], %[[VALUE4:[0-9]+]] <unnamed>: @type[[TYPE_four]]) -> i32 [linkage=external] [abi=aapcs32_hard_float(native_c, native_c, native_c, native_c, arm_vfp_stack<unused=0>) -> scalar];
// IR-NEXT:     fn %[[VALUE_partial:[0-9]+]] @partial(%[[VALUE5:[0-9]+]] <unnamed>: @type[[TYPE_four]], %[[VALUE6:[0-9]+]] <unnamed>: @type[[TYPE_four]], %[[VALUE7:[0-9]+]] <unnamed>: @type[[TYPE_four]], %[[VALUE8:[0-9]+]] <unnamed>: @type[[TYPE_halves]], %[[VALUE9:[0-9]+]] <unnamed>: @type[[TYPE_four]]) -> i32 [linkage=external] [abi=aapcs32_hard_float(native_c, native_c, native_c, native_c, arm_vfp_stack<unused=2>) -> scalar];
// IR-NEXT:     fn %[[VALUE_holes:[0-9]+]] @holes(%[[VALUE10:[0-9]+]] <unnamed>: f32, %[[VALUE11:[0-9]+]] <unnamed>: @type[[TYPE_doubles]], %[[VALUE12:[0-9]+]] <unnamed>: @type[[TYPE_three]], %[[VALUE13:[0-9]+]] <unnamed>: @type[[TYPE_four]]) -> i32 [linkage=external] [abi=aapcs32_hard_float register_order=[0, unused, 1, 2](scalar, native_c, native_c, arm_vfp_stack<unused=3>) -> scalar];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
