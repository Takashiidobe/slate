// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir --compact-ir

#define FASTCALL __attribute__((fastcall))
struct one { int a; };
struct chars { char a[3]; };
struct pair { int a, b; };
struct wrapped { float a; };
struct triple { int a, b, c; };
int FASTCALL plain(int a, double b, int c, int d);
int FASTCALL wide_first(long long a, int b, int c);
int FASTCALL wide_middle(int a, long long b, int c);
int FASTCALL one_first(struct one a, int b, int c);
int FASTCALL chars_first(struct chars a, int b, int c);
int FASTCALL pair_first(struct pair a, int b);
int FASTCALL wrapped_first(struct wrapped a, int b);
int FASTCALL complex_first(_Complex float a, int b);
struct triple FASTCALL result(int a, int b, int c);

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
// IR-NEXT:     atomic_layout = promote;
// IR-NEXT:     type @type[[TYPE_one:[0-9]+]] one = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_chars:[0-9]+]] chars = struct {
// IR-NEXT:         field0 a: array<i8, 3>;
// IR-NEXT:     } [size=3, align=1, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_pair:[0-9]+]] pair = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 b: i32;
// IR-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// IR-NEXT:     type @type[[TYPE_wrapped:[0-9]+]] wrapped = struct {
// IR-NEXT:         field0 a: f32;
// IR-NEXT:     } [size=4, align=4, offsets=[0]];
// IR-NEXT:     type @type[[TYPE_triple:[0-9]+]] triple = struct {
// IR-NEXT:         field0 a: i32;
// IR-NEXT:         field1 b: i32;
// IR-NEXT:         field2 c: i32;
// IR-NEXT:     } [size=12, align=4, offsets=[0, 4, 8]];
// IR-NEXT:     fn %[[VALUE_plain:[0-9]+]] @plain(%[[VALUE_a:[0-9]+]] a: i32, %[[VALUE_b:[0-9]+]] b: f64, %[[VALUE_c:[0-9]+]] c: i32, %[[VALUE_d:[0-9]+]] d: i32) -> i32 [linkage=external] [abi=x86_cdecl fastcall(scalar, scalar, scalar, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_wide_first:[0-9]+]] @wide_first(%[[VALUE_a_2:[0-9]+]] a: i64, %[[VALUE_b_2:[0-9]+]] b: i32, %[[VALUE_c_2:[0-9]+]] c: i32) -> i32 [linkage=external] [abi=x86_cdecl fastcall register_order=[1, 2](scalar, scalar, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_wide_middle:[0-9]+]] @wide_middle(%[[VALUE_a_3:[0-9]+]] a: i32, %[[VALUE_b_3:[0-9]+]] b: i64, %[[VALUE_c_3:[0-9]+]] c: i32) -> i32 [linkage=external] [abi=x86_cdecl fastcall register_order=[0, 2](scalar, scalar, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_one_first:[0-9]+]] @one_first(%[[VALUE_a_4:[0-9]+]] a: @type[[TYPE_one]], %[[VALUE_b_4:[0-9]+]] b: i32, %[[VALUE_c_4:[0-9]+]] c: i32) -> i32 [linkage=external] [abi=x86_cdecl fastcall register_order=[unused, 1](native_c, scalar, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_chars_first:[0-9]+]] @chars_first(%[[VALUE_a_5:[0-9]+]] a: @type[[TYPE_chars]], %[[VALUE_b_5:[0-9]+]] b: i32, %[[VALUE_c_5:[0-9]+]] c: i32) -> i32 [linkage=external] [abi=x86_cdecl fastcall register_order=[1, unused](native_c, scalar, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_pair_first:[0-9]+]] @pair_first(%[[VALUE_a_6:[0-9]+]] a: @type[[TYPE_pair]], %[[VALUE_b_6:[0-9]+]] b: i32) -> i32 [linkage=external] [abi=x86_cdecl fastcall register_order=[unused, unused](native_c, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_wrapped_first:[0-9]+]] @wrapped_first(%[[VALUE_a_7:[0-9]+]] a: @type[[TYPE_wrapped]], %[[VALUE_b_7:[0-9]+]] b: i32) -> i32 [linkage=external] [abi=x86_cdecl fastcall(native_c, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_complex_first:[0-9]+]] @complex_first(%[[VALUE_a_8:[0-9]+]] a: complex<f32>, %[[VALUE_b_8:[0-9]+]] b: i32) -> i32 [linkage=external] [abi=x86_cdecl fastcall register_order=[unused, unused](native_c, scalar) -> scalar];
// IR-NEXT:     fn %[[VALUE_result:[0-9]+]] @result(%[[VALUE_a_9:[0-9]+]] a: i32, %[[VALUE_b_9:[0-9]+]] b: i32, %[[VALUE_c_6:[0-9]+]] c: i32) -> @type[[TYPE_triple]] [linkage=external] [abi=x86_cdecl fastcall(scalar, scalar, scalar) -> native_c];
// IR-NEXT: }
// SLATE-FILECHECK-END IR
