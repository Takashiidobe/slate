struct S {
  char a;
  int b;
};

int f(void) {
  struct S s = {1};
  return s.b;
}

// SLATE-FILECHECK-ARGS --dump-ir
// SLATE-FILECHECK-DEFINES STANDARD
// SLATE-FILECHECK-PREFIX-ARGS STANDARD -fzero-init-padding-bits=standard
// SLATE-FILECHECK-DEFINES UNIONS
// SLATE-FILECHECK-PREFIX-ARGS UNIONS -fzero-init-padding-bits=unions
// SLATE-FILECHECK-DEFINES ALL
// SLATE-FILECHECK-PREFIX-ARGS ALL -fzero-init-padding-bits=all

// SLATE-FILECHECK-BEGIN STANDARD
// STANDARD: module {
// STANDARD-NEXT:     target "x86_64-unknown-linux-gnu" {
// STANDARD-NEXT:         endian = little;
// STANDARD-NEXT:         pointer [size=8, align=8];
// STANDARD-NEXT:         stack_alignment = 16;
// STANDARD-NEXT:         long_double = f80;
// STANDARD-NEXT:         storage bool [size=1, align=1];
// STANDARD-NEXT:         storage i8, u8 [size=1, align=1];
// STANDARD-NEXT:         storage i16, u16 [size=2, align=2];
// STANDARD-NEXT:         storage i32, u32 [size=4, align=4];
// STANDARD-NEXT:         storage i64, u64 [size=8, align=8];
// STANDARD-NEXT:         storage i128, u128 [size=16, align=16];
// STANDARD-NEXT:         storage bf16 [size=2, align=2];
// STANDARD-NEXT:         storage f16 [size=2, align=2];
// STANDARD-NEXT:         storage f32 [size=4, align=4];
// STANDARD-NEXT:         storage f64 [size=8, align=8];
// STANDARD-NEXT:         storage f80 [size=16, align=16];
// STANDARD-NEXT:         storage f128 [size=16, align=16];
// STANDARD-NEXT:         storage d32 [size=4, align=4];
// STANDARD-NEXT:         storage d64 [size=8, align=8];
// STANDARD-NEXT:         storage d128 [size=16, align=16];
// STANDARD-NEXT:     }
// STANDARD-NEXT:     atomic_layout = unchanged;
// STANDARD-NEXT:     alloca [padding=8, align=16];
// STANDARD-NEXT:     type @type[[TYPE_S:[0-9]+]] S = struct {
// STANDARD-NEXT:         field0 a: i8;
// STANDARD-NEXT:         field1 b: i32;
// STANDARD-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// STANDARD-NEXT:     fn %[[VALUE_f:[0-9]+]] @f() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// STANDARD-NEXT:         let %[[VALUE_s:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic] = aggregate<@type[[TYPE_S]], zero_fill=true>(field0 = truncate<i8, reason=assign, fits=always>(const<i32>(1)));
// STANDARD-NEXT:         return read<i32>(field1(%[[VALUE_s]]));
// STANDARD-NEXT:     }
// STANDARD-NEXT: }
// SLATE-FILECHECK-END STANDARD
// SLATE-FILECHECK-BEGIN UNIONS
// UNIONS: module {
// UNIONS-NEXT:     target "x86_64-unknown-linux-gnu" {
// UNIONS-NEXT:         endian = little;
// UNIONS-NEXT:         pointer [size=8, align=8];
// UNIONS-NEXT:         stack_alignment = 16;
// UNIONS-NEXT:         long_double = f80;
// UNIONS-NEXT:         storage bool [size=1, align=1];
// UNIONS-NEXT:         storage i8, u8 [size=1, align=1];
// UNIONS-NEXT:         storage i16, u16 [size=2, align=2];
// UNIONS-NEXT:         storage i32, u32 [size=4, align=4];
// UNIONS-NEXT:         storage i64, u64 [size=8, align=8];
// UNIONS-NEXT:         storage i128, u128 [size=16, align=16];
// UNIONS-NEXT:         storage bf16 [size=2, align=2];
// UNIONS-NEXT:         storage f16 [size=2, align=2];
// UNIONS-NEXT:         storage f32 [size=4, align=4];
// UNIONS-NEXT:         storage f64 [size=8, align=8];
// UNIONS-NEXT:         storage f80 [size=16, align=16];
// UNIONS-NEXT:         storage f128 [size=16, align=16];
// UNIONS-NEXT:         storage d32 [size=4, align=4];
// UNIONS-NEXT:         storage d64 [size=8, align=8];
// UNIONS-NEXT:         storage d128 [size=16, align=16];
// UNIONS-NEXT:     }
// UNIONS-NEXT:     zero_init_padding_bits = unions;
// UNIONS-NEXT:     atomic_layout = unchanged;
// UNIONS-NEXT:     alloca [padding=8, align=16];
// UNIONS-NEXT:     type @type[[TYPE_S:[0-9]+]] S = struct {
// UNIONS-NEXT:         field0 a: i8;
// UNIONS-NEXT:         field1 b: i32;
// UNIONS-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// UNIONS-NEXT:     fn %[[VALUE_f:[0-9]+]] @f() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// UNIONS-NEXT:         let %[[VALUE_s:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic] = aggregate<@type[[TYPE_S]], zero_fill=true>(field0 = truncate<i8, reason=assign, fits=always>(const<i32>(1)));
// UNIONS-NEXT:         return read<i32>(field1(%[[VALUE_s]]));
// UNIONS-NEXT:     }
// UNIONS-NEXT: }
// SLATE-FILECHECK-END UNIONS
// SLATE-FILECHECK-BEGIN ALL
// ALL: module {
// ALL-NEXT:     target "x86_64-unknown-linux-gnu" {
// ALL-NEXT:         endian = little;
// ALL-NEXT:         pointer [size=8, align=8];
// ALL-NEXT:         stack_alignment = 16;
// ALL-NEXT:         long_double = f80;
// ALL-NEXT:         storage bool [size=1, align=1];
// ALL-NEXT:         storage i8, u8 [size=1, align=1];
// ALL-NEXT:         storage i16, u16 [size=2, align=2];
// ALL-NEXT:         storage i32, u32 [size=4, align=4];
// ALL-NEXT:         storage i64, u64 [size=8, align=8];
// ALL-NEXT:         storage i128, u128 [size=16, align=16];
// ALL-NEXT:         storage bf16 [size=2, align=2];
// ALL-NEXT:         storage f16 [size=2, align=2];
// ALL-NEXT:         storage f32 [size=4, align=4];
// ALL-NEXT:         storage f64 [size=8, align=8];
// ALL-NEXT:         storage f80 [size=16, align=16];
// ALL-NEXT:         storage f128 [size=16, align=16];
// ALL-NEXT:         storage d32 [size=4, align=4];
// ALL-NEXT:         storage d64 [size=8, align=8];
// ALL-NEXT:         storage d128 [size=16, align=16];
// ALL-NEXT:     }
// ALL-NEXT:     zero_init_padding_bits = all;
// ALL-NEXT:     atomic_layout = unchanged;
// ALL-NEXT:     alloca [padding=8, align=16];
// ALL-NEXT:     type @type[[TYPE_S:[0-9]+]] S = struct {
// ALL-NEXT:         field0 a: i8;
// ALL-NEXT:         field1 b: i32;
// ALL-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// ALL-NEXT:     fn %[[VALUE_f:[0-9]+]] @f() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// ALL-NEXT:         let %[[VALUE_s:[0-9]+]] s: @type[[TYPE_S]] [storage=automatic] = aggregate<@type[[TYPE_S]], zero_fill=true>(field0 = truncate<i8, reason=assign, fits=always>(const<i32>(1)));
// ALL-NEXT:         return read<i32>(field1(%[[VALUE_s]]));
// ALL-NEXT:     }
// ALL-NEXT: }
// SLATE-FILECHECK-END ALL
