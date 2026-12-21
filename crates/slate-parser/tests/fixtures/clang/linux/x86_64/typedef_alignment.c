typedef int raised __attribute__((aligned(16)));
typedef int lowered __attribute__((aligned(1)));
typedef raised chained;
typedef raised overridden __attribute__((aligned(4)));
typedef long long packed_long __attribute__((aligned(2)));

struct holds_raised { char c; raised value; };
struct holds_lowered { char c; lowered value; };
struct holds_chain { char c; chained first; overridden second; };
struct holds_array { char c; packed_long values[2]; };

raised global_raised;
lowered global_lowered;
packed_long global_requested __attribute__((aligned(4)));

unsigned long alignments[] = {
    _Alignof(struct holds_raised), _Alignof(struct holds_lowered),
    _Alignof(struct holds_chain),  _Alignof(struct holds_array),
    _Alignof(raised),              _Alignof(lowered),
    _Alignof(chained),             _Alignof(overridden),
    _Alignof(packed_long[3]),      _Alignof(_Atomic raised),
    __alignof__(global_lowered),
};

int locals(void) {
  raised r = 1;
  lowered l = 2;
  return r + l;
}



// SLATE-FILECHECK-ARGS --dump-ir --compact-ir
// SLATE-FILECHECK-DEFINES IR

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
// IR-NEXT:     type @type[[TYPE_raised:[0-9]+]] raised = i32;
// IR-NEXT:     type @type[[TYPE_lowered:[0-9]+]] lowered = i32;
// IR-NEXT:     type @type[[TYPE_chained:[0-9]+]] chained = i32 [c="raised"];
// IR-NEXT:     type @type[[TYPE_overridden:[0-9]+]] overridden = i32 [c="raised"];
// IR-NEXT:     type @type[[TYPE_packed_long:[0-9]+]] packed_long = i64;
// IR-NEXT:     type @type[[TYPE_holds_raised:[0-9]+]] holds_raised = struct {
// IR-NEXT:         field0 c: i8;
// IR-NEXT:         field1 value: i32 [c="raised"];
// IR-NEXT:     } [size=32, align=16, offsets=[0, 16]];
// IR-NEXT:     type @type[[TYPE_holds_lowered:[0-9]+]] holds_lowered = struct {
// IR-NEXT:         field0 c: i8;
// IR-NEXT:         field1 value: i32 [c="lowered"];
// IR-NEXT:     } [size=5, align=1, offsets=[0, 1], underaligned=[1]];
// IR-NEXT:     type @type[[TYPE_holds_chain:[0-9]+]] holds_chain = struct {
// IR-NEXT:         field0 c: i8;
// IR-NEXT:         field1 first: i32 [c="chained"];
// IR-NEXT:         field2 second: i32 [c="overridden"];
// IR-NEXT:     } [size=32, align=16, offsets=[0, 16, 20]];
// IR-NEXT:     type @type[[TYPE_holds_array:[0-9]+]] holds_array = struct {
// IR-NEXT:         field0 c: i8;
// IR-NEXT:         field1 values: array<i64, 2> [c="packed_long[2]"];
// IR-NEXT:     } [size=18, align=2, offsets=[0, 2], underaligned=[1]];
// IR-NEXT:     global %[[VALUE_global_raised:[0-9]+]] global_raised: i32 [storage=static] [align=16] [linkage=external] [c="raised"];
// IR-NEXT:     global %[[VALUE_global_lowered:[0-9]+]] global_lowered: i32 [storage=static] [align=1] [linkage=external] [c="lowered"];
// IR-NEXT:     global %[[VALUE_global_requested:[0-9]+]] global_requested: i64 [storage=static] [align=4] [linkage=external] [c="packed_long"];
// IR-NEXT:     global %[[VALUE_alignments:[0-9]+]] alignments: array<u64, 11> [storage=static] [align=16] = aggregate<array<u64, 11>, zero_fill=false>(index0 = reinterpret<u64>(align_of<u64, @type[[TYPE_holds_raised]]>(16) [c="__size_t"]), index1 = reinterpret<u64>(align_of<u64, @type[[TYPE_holds_lowered]]>(1) [c="__size_t"]), index2 = reinterpret<u64>(align_of<u64, @type[[TYPE_holds_chain]]>(16) [c="__size_t"]), index3 = reinterpret<u64>(align_of<u64, @type[[TYPE_holds_array]]>(2) [c="__size_t"]), index4 = reinterpret<u64>(const<u64>(16) [c="__size_t"]), index5 = reinterpret<u64>(const<u64>(1) [c="__size_t"]), index6 = reinterpret<u64>(const<u64>(16) [c="__size_t"]), index7 = reinterpret<u64>(align_of<u64, i32>(4) [c="__size_t"]), index8 = reinterpret<u64>(const<u64>(2) [c="__size_t"]), index9 = reinterpret<u64>(const<u64>(4) [c="__size_t"]), index10 = reinterpret<u64>(const<u64>(1) [c="__size_t"])) [linkage=external];
// IR-NEXT:     fn %[[VALUE_locals:[0-9]+]] @locals() -> i32 [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         let %[[VALUE_r:[0-9]+]] r: i32 [storage=automatic] [align=16] = reinterpret<i32>(const<i32>(1)) [c="raised"] [c="raised"];
// IR-NEXT:         let %[[VALUE_l:[0-9]+]] l: i32 [storage=automatic] [align=1] = reinterpret<i32>(const<i32>(2)) [c="lowered"] [c="lowered"];
// IR-NEXT:         return reinterpret<i32>(add<i32>(read<i32>(%[[VALUE_r]]) [c="raised"], reinterpret<i32>(read<i32, align=1>(%[[VALUE_l]]) [c="lowered"]) [c="raised"]) [c="raised"]);
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
