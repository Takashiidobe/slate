// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir -std=c11

int x;
int arr[4];
_Static_assert(__builtin_parity(0 / 0) || 1, "gcc drops a trapping builtin the right operand decides");
_Static_assert(x || 1, "gcc drops a variable read");
_Static_assert(!(x && 0), "and with a false right operand");
_Static_assert((x + (0 / 0)) || 1, "an operand that is not all constants");
_Static_assert(arr[2] || 1, "an element read");
enum { E = x || 1 };
struct S { int b : x || 2; };

int label(int n) {
  switch (n) {
  case x || 1:
    return E;
  }
  return 0;
}

unsigned long bound(void) {
  char a[x || 1];
  return sizeof(a);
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
// IR-NEXT:     type @type[[TYPE0:[0-9]+]] = enum : u32 {
// IR-NEXT:         %[[VALUE_E:[0-9]+]] E = const<i32>(1);
// IR-NEXT:     } [size=4, align=4];
// IR-NEXT:     type @type[[TYPE_S:[0-9]+]] S = struct {
// IR-NEXT:         field0 b: i32 : 1;
// IR-NEXT:     } [size=4, align=4, offsets=[0], bit_offsets=[Some(0)], bit_units=[(0, 1)], field_units=[Some(0)]];
// IR-NEXT:     global %[[VALUE_x:[0-9]+]] x: i32 [storage=static] [linkage=external];
// IR-NEXT:     global %[[VALUE_arr:[0-9]+]] arr: array<i32, 4> [storage=static] [align=16] [linkage=external];
// IR-NEXT:     fn %[[VALUE_label:[0-9]+]] @label(%[[VALUE_n:[0-9]+]] n: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         switch %[[VALUE0:[0-9]+]] read<i32>(%[[VALUE_n]])
// IR-NEXT:             {
// IR-NEXT:                 case %[[VALUE0]] const<i32>(1):
// IR-NEXT:                     return const<i32>(1);
// IR-NEXT:             }
// IR-NEXT:         return const<i32>(0);
// IR-NEXT:     }
// IR-NEXT:     fn %[[VALUE_bound:[0-9]+]] @bound() -> u64 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE1:[0-9]+]]: u64 [synthetic] = from_bool<u64, reason=assign>(logical_or<bool>(ne<i32>(read<i32>(%[[VALUE_x]]), const<i32>(0)), ne<i32>(const<i32>(1), const<i32>(0)))) [c="__size_t"];
// IR-NEXT:         let %[[VALUE_a:[0-9]+]] a: vla<i8, %[[VALUE1]]> [storage=automatic];
// IR-NEXT:         return reinterpret<u64, reason=return>(mul<u64, overflow=wrap>(read<u64>(%[[VALUE1]]) [c="__size_t"], const<u64>(1) [c="__size_t"]) [c="__size_t"]);
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
