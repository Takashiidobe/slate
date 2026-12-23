// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
#define MS __attribute__((ms_struct))
#define CHECK(type, size, align, offset)                                       \
    _Static_assert(sizeof(type) == size, "size");                              \
    _Static_assert(_Alignof(type) == align, "align");                          \
    _Static_assert(__builtin_offsetof(type, b) == offset, "offset")

typedef struct MS { int a; long long b[]; } wide;
typedef struct MS { char a; double b[]; } real;
typedef struct MS { int a; long long b[][2]; } rows;
typedef struct MS { int a; long long b[0]; } zero;
typedef struct MS { long long a[1]; char b[]; } after;
typedef long long unsized[];
typedef struct MS { int a; unsized b; } alias;
typedef struct MS { char a; struct { long long q; } b[]; } records;

CHECK(wide, 8, 8, 8);
CHECK(real, 8, 8, 8);
CHECK(rows, 8, 8, 8);
CHECK(zero, 8, 4, 8);
CHECK(after, 8, 8, 8);
CHECK(alias, 8, 8, 8);
CHECK(records, 4, 4, 4);

wide object;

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
// IR-NEXT:     type @type[[TYPE0:[0-9]+]] = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 b: array<i64, incomplete>;
// IR-NEXT:     } [size=8, align=8, offsets=[0, 8]];
// IR-NEXT:     type @type[[TYPE_wide:[0-9]+]] wide = @type[[TYPE0]];
// IR-NEXT:     type @type[[TYPE1:[0-9]+]] = struct {
// IR-NEXT:         field0 a: i8;
// IR-NEXT:         field1 b: array<f64, incomplete>;
// IR-NEXT:     } [size=8, align=8, offsets=[0, 8]];
// IR-NEXT:     type @type[[TYPE_real:[0-9]+]] real = @type[[TYPE1]];
// IR-NEXT:     type @type[[TYPE2:[0-9]+]] = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 b: array<array<i64, 2>, incomplete>;
// IR-NEXT:     } [size=8, align=8, offsets=[0, 8]];
// IR-NEXT:     type @type[[TYPE_rows:[0-9]+]] rows = @type[[TYPE2]];
// IR-NEXT:     type @type[[TYPE3:[0-9]+]] = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 b: array<i64, 0>;
// IR-NEXT:     } [size=8, align=4, offsets=[0, 8]];
// IR-NEXT:     type @type[[TYPE_zero:[0-9]+]] zero = @type[[TYPE3]];
// IR-NEXT:     type @type[[TYPE4:[0-9]+]] = struct {
// IR-NEXT:         field0 a: array<i64, 1>;
// IR-NEXT:         field1 b: array<i8, incomplete>;
// IR-NEXT:     } [size=8, align=8, offsets=[0, 8]];
// IR-NEXT:     type @type[[TYPE_after:[0-9]+]] after = @type[[TYPE4]];
// IR-NEXT:     type @type[[TYPE_unsized:[0-9]+]] unsized = array<i64, incomplete>;
// IR-NEXT:     type @type[[TYPE5:[0-9]+]] = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 b: array<i64, incomplete> [c="unsized"];
// IR-NEXT:     } [size=8, align=8, offsets=[0, 8]];
// IR-NEXT:     type @type[[TYPE_alias:[0-9]+]] alias = @type[[TYPE5]];
// IR-NEXT:     type @type[[TYPE6:[0-9]+]] = struct {
// IR-NEXT:         field0 a: i8;
// IR-NEXT:         field1 b: array<@type[[TYPE7:[0-9]+]], incomplete>;
// IR-NEXT:     } [size=4, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE7]] = struct {
// IR-NEXT:         field0 q: i64;
// IR-NEXT:     } [size=8, align=4, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_records:[0-9]+]] records = @type[[TYPE6]];
// IR-NEXT:     global %[[VALUE_object:[0-9]+]] object: @type[[TYPE0]] [storage=static] [linkage=external] [c="wide"];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
