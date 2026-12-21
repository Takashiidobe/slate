// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir -std=gnu11

enum {
    scalar_imag = (int)__imag__ 3.5,
    scalar_real = (int)__real__ 4.5,
    int_real = __real__ 7i,
    int_imag = __imag__ 7i,
    float_real = (int)__real__ 2.5i,
    float_imag = (int)__imag__ 2.5i,
};
_Static_assert(scalar_imag == 0 && scalar_real == 4, "");
_Static_assert(int_real == 0 && int_imag == 7, "");
_Static_assert(float_real == 0 && float_imag == 2, "");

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
// IR-NEXT:     type @type[[TYPE0:[0-9]+]] = enum : u32 {
// IR-NEXT:         %[[VALUE_scalar_imag:[0-9]+]] scalar_imag = const<i32>(0);
// IR-NEXT:         %[[VALUE_scalar_real:[0-9]+]] scalar_real = const<i32>(4);
// IR-NEXT:         %[[VALUE_int_real:[0-9]+]] int_real = const<i32>(0);
// IR-NEXT:         %[[VALUE_int_imag:[0-9]+]] int_imag = const<i32>(7);
// IR-NEXT:         %[[VALUE_float_real:[0-9]+]] float_real = const<i32>(0);
// IR-NEXT:         %[[VALUE_float_imag:[0-9]+]] float_imag = const<i32>(2);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
