// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir -msse2
typedef float floats __attribute__((vector_size(16)));
typedef float pair __attribute__((vector_size(8)));
struct quad { __float128 value; int tag; };
struct vector { floats value; };
struct __attribute__((aligned(16))) aligned { int value; };

int quad(int, struct quad, int);
int second(double, struct vector, char, struct quad);
int aligned(int, struct aligned, int);
struct quad result(int, struct quad);
__attribute__((stdcall)) int popped(int, __float128, int);
__attribute__((thiscall)) int method(int, double, struct vector);
pair mmx(pair, int);

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "i686-unknown-linux-gnu" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=4, align=4];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f80;
// IR-NEXT:         storage bool [size=1, align=1];
// IR-NEXT:         storage i8, u8 [size=1, align=1];
// IR-NEXT:         storage i16, u16 [size=2, align=2];
// IR-NEXT:         storage i32, u32 [size=4, align=4];
// IR-NEXT:         storage i64, u64 [size=8, align=4];
// IR-NEXT:         storage i128, u128 [size=16, align=16];
// IR-NEXT:         storage bf16 [size=2, align=2];
// IR-NEXT:         storage f16 [size=2, align=2];
// IR-NEXT:         storage f32 [size=4, align=4];
// IR-NEXT:         storage f64 [size=8, align=4];
// IR-NEXT:         storage f80 [size=12, align=4];
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = unchanged;
// IR-NEXT:     alloca [padding=12, align=16];
// IR-NEXT:     type @type[[TYPE_floats:[0-9]+]] floats = vector<f32, 4>;
// IR-NEXT:     type @type[[TYPE_pair:[0-9]+]] pair = vector<f32, 2>;
// IR-NEXT:     type @type[[TYPE_quad:[0-9]+]] quad = struct {
// IR-NEXT:         field0 value: f128;
// IR-NEXT:         field1 tag: i32;
// IR-NEXT:     } [size=32, align=16, offsets=[0, 16]];
// IR-NEXT:     type @type[[TYPE_vector:[0-9]+]] vector = struct {
// IR-NEXT:         field0 value: vector<f32, 4> [c="floats"];
// IR-NEXT:     } [size=16, align=16, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_aligned:[0-9]+]] aligned = struct {
// IR-NEXT:         field0 value: i32;
// IR-NEXT:     } [size=16, align=16, offsets=[0]];
// IR-NEXT:     fn %[[VALUE_quad:[0-9]+]] @quad(%[[VALUE0:[0-9]+]] <unnamed>: i32, %[[VALUE1:[0-9]+]] <unnamed>: @type[[TYPE_quad]], %[[VALUE2:[0-9]+]] <unnamed>: i32) -> i32 [linkage=external] [abi=x86_cdecl stack_padding=3 before=1(scalar, native_c, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_second:[0-9]+]] @second(%[[VALUE3:[0-9]+]] <unnamed>: f64, %[[VALUE4:[0-9]+]] <unnamed>: @type[[TYPE_vector]], %[[VALUE5:[0-9]+]] <unnamed>: i8, %[[VALUE6:[0-9]+]] <unnamed>: @type[[TYPE_quad]]) -> i32 [linkage=external] [abi=x86_cdecl stack_padding=2 before=1 stack_padding=3 before=3(scalar, native_c, scalar, native_c) -> scalar];
// IR-NEXT:     fn %[[VALUE_aligned:[0-9]+]] @aligned(%[[VALUE7:[0-9]+]] <unnamed>: i32, %[[VALUE8:[0-9]+]] <unnamed>: @type[[TYPE_aligned]], %[[VALUE9:[0-9]+]] <unnamed>: i32) -> i32 [linkage=external] [abi=x86_cdecl(scalar, native_c, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_result:[0-9]+]] @result(%[[VALUE10:[0-9]+]] <unnamed>: i32, %[[VALUE11:[0-9]+]] <unnamed>: @type[[TYPE_quad]]) -> @type[[TYPE_quad]] [linkage=external] [abi=x86_cdecl stack_padding=2 before=1(scalar, native_c) -> native_c];
// IR-NEXT:     fn %[[VALUE_popped:[0-9]+]] @popped(%[[VALUE12:[0-9]+]] <unnamed>: i32, %[[VALUE13:[0-9]+]] <unnamed>: f128, %[[VALUE14:[0-9]+]] <unnamed>: i32) -> i32 [linkage=external] [abi=x86_cdecl stdcall stack_padding=3 before=1(scalar, coerce<f32, f32, f32, f32>, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_method:[0-9]+]] @method(%[[VALUE15:[0-9]+]] <unnamed>: i32, %[[VALUE16:[0-9]+]] <unnamed>: f64, %[[VALUE17:[0-9]+]] <unnamed>: @type[[TYPE_vector]]) -> i32 [linkage=external] [abi=x86_cdecl thiscall stack_padding=2 before=2(scalar, scalar, native_c) -> scalar];
// IR-NEXT:     fn %[[VALUE_mmx:[0-9]+]] @mmx(%[[VALUE18:[0-9]+]] <unnamed>: vector<f32, 2> [c="pair"], %[[VALUE19:[0-9]+]] <unnamed>: i32) -> vector<f32, 2> [linkage=external] [abi=x86_cdecl(coerce<vector<f32, 2>>, scalar) -> coerce<vector<f32, 2>>] [c="pair(pair, int)"];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
