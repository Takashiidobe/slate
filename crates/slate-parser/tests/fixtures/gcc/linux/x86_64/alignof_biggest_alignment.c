// SLATE-FILECHECK-DEFINES SSE
// SLATE-FILECHECK-DEFINES AVX
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-PREFIX-ARGS AVX -mavx
typedef double wide __attribute__((vector_size(32)));
typedef wide raised __attribute__((aligned(32)));
struct natural { wide value; };
struct requested { raised value; };
struct __attribute__((aligned(32))) record { int value; };
union both { wide value; int tag; };
wide object;

#ifdef __AVX__
#define LIMIT 32
#else
#define LIMIT 16
#endif

_Static_assert(_Alignof(wide) == LIMIT, "type");
_Static_assert(_Alignof(const wide) == LIMIT, "qualified");
_Static_assert(_Alignof(wide[3]) == LIMIT, "array");
_Static_assert(_Alignof(struct natural) == LIMIT, "record");
_Static_assert(_Alignof(union both) == LIMIT, "union");
_Static_assert(_Alignof(raised) == 32, "aligned typedef");
_Static_assert(_Alignof(struct requested) == 32, "aligned member");
_Static_assert(_Alignof(struct record) == 32, "aligned record");
_Static_assert(__alignof__(wide) == 32, "preferred");
_Static_assert(_Alignof(object) == 32, "object");

int limit = _Alignof(wide);

// SLATE-FILECHECK-BEGIN SSE
// SSE: module {
// SSE-NEXT:     target "x86_64-unknown-linux-gnu" {
// SSE-NEXT:         endian = little;
// SSE-NEXT:         pointer [size=8, align=8];
// SSE-NEXT:         stack_alignment = 16;
// SSE-NEXT:         long_double = f80;
// SSE-NEXT:         storage bool [size=1, align=1];
// SSE-NEXT:         storage i8, u8 [size=1, align=1];
// SSE-NEXT:         storage i16, u16 [size=2, align=2];
// SSE-NEXT:         storage i32, u32 [size=4, align=4];
// SSE-NEXT:         storage i64, u64 [size=8, align=8];
// SSE-NEXT:         storage i128, u128 [size=16, align=16];
// SSE-NEXT:         storage bf16 [size=2, align=2];
// SSE-NEXT:         storage f16 [size=2, align=2];
// SSE-NEXT:         storage f32 [size=4, align=4];
// SSE-NEXT:         storage f64 [size=8, align=8];
// SSE-NEXT:         storage f80 [size=16, align=16];
// SSE-NEXT:         storage f128 [size=16, align=16];
// SSE-NEXT:         storage d32 [size=4, align=4];
// SSE-NEXT:         storage d64 [size=8, align=8];
// SSE-NEXT:         storage d128 [size=16, align=16];
// SSE-NEXT:     }
// SSE-NEXT:     atomic_layout = unchanged;
// SSE-NEXT:     alloca [padding=8, align=16];
// SSE-NEXT:     type @type[[TYPE_wide:[0-9]+]] wide = vector<f64, 4>;
// SSE-NEXT:     type @type[[TYPE_raised:[0-9]+]] raised = vector<f64, 4> [c="wide"];
// SSE-NEXT:     type @type[[TYPE_natural:[0-9]+]] natural = struct {
// SSE-NEXT:         field0 value: vector<f64, 4> [c="wide"];
// SSE-NEXT:     } [size=32, align=32, offsets=[0]];
// SSE-NEXT:     type @type[[TYPE_requested:[0-9]+]] requested = struct {
// SSE-NEXT:         field0 value: vector<f64, 4> [c="raised"];
// SSE-NEXT:     } [size=32, align=32, offsets=[0]];
// SSE-NEXT:     type @type[[TYPE_record:[0-9]+]] record = struct {
// SSE-NEXT:         field0 value: i32;
// SSE-NEXT:     } [size=32, align=32, offsets=[0]];
// SSE-NEXT:     type @type[[TYPE_both:[0-9]+]] both = union {
// SSE-NEXT:         field0 value: vector<f64, 4> [c="wide"];
// SSE-NEXT:         field1 tag: i32;
// SSE-NEXT:     } [size=32, align=32, offsets=[0, 0]];
// SSE-NEXT:     global %[[VALUE_object:[0-9]+]] object: vector<f64, 4> [storage=static] [linkage=external] [c="wide"];
// SSE-NEXT:     global %[[VALUE_limit:[0-9]+]] limit: i32 [storage=static] = reinterpret<i32>(truncate<u32>(const<u64>(16) [c="__size_t"])) [linkage=external];
// SSE-NEXT: }
// SLATE-FILECHECK-END SSE
// SLATE-FILECHECK-BEGIN AVX
// AVX: module {
// AVX-NEXT:     target "x86_64-unknown-linux-gnu" {
// AVX-NEXT:         endian = little;
// AVX-NEXT:         pointer [size=8, align=8];
// AVX-NEXT:         stack_alignment = 16;
// AVX-NEXT:         long_double = f80;
// AVX-NEXT:         storage bool [size=1, align=1];
// AVX-NEXT:         storage i8, u8 [size=1, align=1];
// AVX-NEXT:         storage i16, u16 [size=2, align=2];
// AVX-NEXT:         storage i32, u32 [size=4, align=4];
// AVX-NEXT:         storage i64, u64 [size=8, align=8];
// AVX-NEXT:         storage i128, u128 [size=16, align=16];
// AVX-NEXT:         storage bf16 [size=2, align=2];
// AVX-NEXT:         storage f16 [size=2, align=2];
// AVX-NEXT:         storage f32 [size=4, align=4];
// AVX-NEXT:         storage f64 [size=8, align=8];
// AVX-NEXT:         storage f80 [size=16, align=16];
// AVX-NEXT:         storage f128 [size=16, align=16];
// AVX-NEXT:         storage d32 [size=4, align=4];
// AVX-NEXT:         storage d64 [size=8, align=8];
// AVX-NEXT:         storage d128 [size=16, align=16];
// AVX-NEXT:     }
// AVX-NEXT:     atomic_layout = unchanged;
// AVX-NEXT:     alloca [padding=8, align=32];
// AVX-NEXT:     type @type[[TYPE_wide:[0-9]+]] wide = vector<f64, 4>;
// AVX-NEXT:     type @type[[TYPE_raised:[0-9]+]] raised = vector<f64, 4> [c="wide"];
// AVX-NEXT:     type @type[[TYPE_natural:[0-9]+]] natural = struct {
// AVX-NEXT:         field0 value: vector<f64, 4> [c="wide"];
// AVX-NEXT:     } [size=32, align=32, offsets=[0]];
// AVX-NEXT:     type @type[[TYPE_requested:[0-9]+]] requested = struct {
// AVX-NEXT:         field0 value: vector<f64, 4> [c="raised"];
// AVX-NEXT:     } [size=32, align=32, offsets=[0]];
// AVX-NEXT:     type @type[[TYPE_record:[0-9]+]] record = struct {
// AVX-NEXT:         field0 value: i32;
// AVX-NEXT:     } [size=32, align=32, offsets=[0]];
// AVX-NEXT:     type @type[[TYPE_both:[0-9]+]] both = union {
// AVX-NEXT:         field0 value: vector<f64, 4> [c="wide"];
// AVX-NEXT:         field1 tag: i32;
// AVX-NEXT:     } [size=32, align=32, offsets=[0, 0]];
// AVX-NEXT:     global %[[VALUE_object:[0-9]+]] object: vector<f64, 4> [storage=static] [linkage=external] [c="wide"];
// AVX-NEXT:     global %[[VALUE_limit:[0-9]+]] limit: i32 [storage=static] = reinterpret<i32>(truncate<u32>(align_of<u64, vector<f64, 4>>(32) [c="__size_t"])) [linkage=external];
// AVX-NEXT: }
// SLATE-FILECHECK-END AVX
