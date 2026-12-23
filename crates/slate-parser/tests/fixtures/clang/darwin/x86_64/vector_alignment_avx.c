// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir -mavx
typedef double V2 __attribute__((vector_size(16)));
typedef double V4 __attribute__((vector_size(32)));
typedef double V8 __attribute__((vector_size(64)));
typedef double V8Aligned __attribute__((vector_size(64), aligned(64)));

struct Gap {
    char pad;
    V8 value;
};

int alignments[] = {
    _Alignof(V2), _Alignof(V4), _Alignof(V8), _Alignof(V8Aligned), _Alignof(struct Gap),
};

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "x86_64-apple-darwin" {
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
// IR-NEXT:     type @type[[TYPE_V2:[0-9]+]] V2 = vector<f64, 2>;
// IR-NEXT:     type @type[[TYPE_V4:[0-9]+]] V4 = vector<f64, 4>;
// IR-NEXT:     type @type[[TYPE_V8:[0-9]+]] V8 = vector<f64, 8>;
// IR-NEXT:     type @type[[TYPE_V8Aligned:[0-9]+]] V8Aligned = vector<f64, 8>;
// IR-NEXT:     type @type[[TYPE_Gap:[0-9]+]] Gap = struct {
// IR-NEXT:         field0 pad: i8;
// IR-NEXT:         field1 value: vector<f64, 8> [c="V8"];
// IR-NEXT:     } [size=96, align=32, offsets=[0, 32]];
// IR-NEXT:     global %[[VALUE_alignments:[0-9]+]] alignments: array<i32, 5> [storage=static] [align=16] = aggregate<array<i32, 5>, zero_fill=false>(index0 = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=always>(align_of<u64, vector<f64, 2>>(16) [c="__size_t"])), index1 = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=always>(align_of<u64, vector<f64, 4>>(32) [c="__size_t"])), index2 = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=always>(align_of<u64, vector<f64, 8>>(32) [c="__size_t"])), index3 = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=always>(const<u64>(64) [c="__size_t"])), index4 = reinterpret<i32, reason=assign, fits=unknown>(truncate<u32, reason=assign, fits=always>(align_of<u64, @type[[TYPE_Gap]]>(32) [c="__size_t"]))) [linkage=external];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
