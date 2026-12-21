// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir-types -std=c23

typedef int arr_t[3];

void fixed(int a[10]);

void qualified(const int a[restrict static 4]);

void typedefed(arr_t a);

void unspecified(int a[]);

void variable(int n, int a[n]);

void star(int a[*]);

void function(int cb(int), int (*fp)(void));

void multidimensional(int a[2][3]);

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
// IR-NEXT:     type @type[[TYPE_arr_t:[0-9]+]] arr_t = array<i32, 3>;
// IR-NEXT:     fn %[[VALUE_fixed:[0-9]+]] @fixed(%[[VALUE_a:[0-9]+]] a: ptr<i32> [array=10]) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_qualified:[0-9]+]] @qualified(%[[VALUE_a_2:[0-9]+]] a: ptr<const i32> [restrict] [array=static 4]) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_typedefed:[0-9]+]] @typedefed(%[[VALUE_a_3:[0-9]+]] a: ptr<i32> [array=3]) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_unspecified:[0-9]+]] @unspecified(%[[VALUE_a_4:[0-9]+]] a: ptr<i32>) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_variable:[0-9]+]] @variable(%[[VALUE_n:[0-9]+]] n: i32, %[[VALUE_a_5:[0-9]+]] a: ptr<i32> [array=*]) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_star:[0-9]+]] @star(%[[VALUE_a_6:[0-9]+]] a: ptr<i32> [array=*]) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_function:[0-9]+]] @function(%[[VALUE_cb:[0-9]+]] cb: ptr<fn(i32) -> i32>, %[[VALUE_fp:[0-9]+]] fp: ptr<fn() -> i32>) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_multidimensional:[0-9]+]] @multidimensional(%[[VALUE_a_7:[0-9]+]] a: ptr<array<i32, 3>> [array=2]) -> void [linkage=external];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
