// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-STD IR gnu2y
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

void by_size(char (*a)[3][5], int (*x)[sizeof(*a)]);
void by_count(char (*a)[3][5], int (*x)[_Countof(*a)]);
void by_align(long (*a)[2], int (*x)[_Alignof(*a)]);
void by_cast(char (*a)[3], int (*x)[(int)sizeof(**a) + 1]);
void from_array(char a[4][6], int (*x)[sizeof(*a)]);
void runtime(int n, int (*x)[n]);
void defined(char (*a)[3][5], int (*x)[sizeof(*a)]) {}

void call(void) {
  char c35[3][5];
  int i3[3];
  int i15[15];
  by_size(&c35, &i15);
  by_count(&c35, &i3);
}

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
// IR-NEXT:     fn %[[VALUE_by_size:[0-9]+]] @by_size(%[[VALUE_a:[0-9]+]] a: ptr<array<array<i8, 5>, 3>>, %[[VALUE_x:[0-9]+]] x: ptr<array<i32, 15>>) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_by_count:[0-9]+]] @by_count(%[[VALUE_a_2:[0-9]+]] a: ptr<array<array<i8, 5>, 3>>, %[[VALUE_x_2:[0-9]+]] x: ptr<array<i32, 3>>) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_by_align:[0-9]+]] @by_align(%[[VALUE_a_3:[0-9]+]] a: ptr<array<i64, 2>>, %[[VALUE_x_3:[0-9]+]] x: ptr<array<i32, 8>>) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_by_cast:[0-9]+]] @by_cast(%[[VALUE_a_4:[0-9]+]] a: ptr<array<i8, 3>>, %[[VALUE_x_4:[0-9]+]] x: ptr<array<i32, 2>>) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_from_array:[0-9]+]] @from_array(%[[VALUE_a_5:[0-9]+]] a: ptr<array<i8, 6>> [array=4], %[[VALUE_x_5:[0-9]+]] x: ptr<array<i32, 6>>) -> void [linkage=external] [c="void(char[4][6], int (*)[6])"];
// IR-NEXT:     fn %[[VALUE_runtime:[0-9]+]] @runtime(%[[VALUE_n:[0-9]+]] n: i32, %[[VALUE_x_6:[0-9]+]] x: ptr<vla<i32, *>>) -> void [linkage=external];
// IR-NEXT:     fn %[[VALUE_defined:[0-9]+]] @defined(%[[VALUE_a_6:[0-9]+]] a: ptr<array<array<i8, 5>, 3>>, %[[VALUE_x_7:[0-9]+]] x: ptr<array<i32, 15>>) -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_call:[0-9]+]] @call() -> void [linkage=external] [fallthrough=ret_void] {
// IR-NEXT:         let %[[VALUE_c35:[0-9]+]] c35: array<array<i8, 5>, 3> [storage=automatic];
// IR-NEXT:         let %[[VALUE_i3:[0-9]+]] i3: array<i32, 3> [storage=automatic];
// IR-NEXT:         let %[[VALUE_i15:[0-9]+]] i15: array<i32, 15> [storage=automatic] [align=16];
// IR-NEXT:         call<void>(%[[VALUE_by_size]], addr_of<ptr<array<array<i8, 5>, 3>>>(%[[VALUE_c35]]), addr_of<ptr<array<i32, 15>>>(%[[VALUE_i15]]));
// IR-NEXT:         call<void>(%[[VALUE_by_count]], addr_of<ptr<array<array<i8, 5>, 3>>>(%[[VALUE_c35]]), addr_of<ptr<array<i32, 3>>>(%[[VALUE_i3]]));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
