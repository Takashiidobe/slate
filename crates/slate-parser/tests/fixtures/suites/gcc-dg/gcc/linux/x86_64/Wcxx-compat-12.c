/* { dg-do compile } */
/* { dg-options "-fno-short-enums -Wc++-compat" } */

enum E { A };

enum E v;
unsigned int *p = &v;	     /* { dg-warning "incompatible in C\[+\]\[+\]" } */

void foo(unsigned int);
void (*pfn)(enum E) = &foo;  /* { dg-warning "incompatible in C\[+\]\[+\]" } */

// SLATE-FILECHECK-FLAVOR gcc
// SLATE-FILECHECK-ARGS -fno-short-enums -Wc++-compat
// SLATE-FILECHECK-STD DEFAULT gnu23
// SLATE-FILECHECK-DEFINES DEFAULT

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: module {
// DEFAULT-NEXT:     target "x86_64-unknown-linux-gnu" {
// DEFAULT-NEXT:         endian = little;
// DEFAULT-NEXT:         pointer [size=8, align=8];
// DEFAULT-NEXT:         stack_alignment = 16;
// DEFAULT-NEXT:         long_double = f80;
// DEFAULT-NEXT:         storage bool [size=1, align=1];
// DEFAULT-NEXT:         storage i8, u8 [size=1, align=1];
// DEFAULT-NEXT:         storage i16, u16 [size=2, align=2];
// DEFAULT-NEXT:         storage i32, u32 [size=4, align=4];
// DEFAULT-NEXT:         storage i64, u64 [size=8, align=8];
// DEFAULT-NEXT:         storage i128, u128 [size=16, align=16];
// DEFAULT-NEXT:         storage bf16 [size=2, align=2];
// DEFAULT-NEXT:         storage f16 [size=2, align=2];
// DEFAULT-NEXT:         storage f32 [size=4, align=4];
// DEFAULT-NEXT:         storage f64 [size=8, align=8];
// DEFAULT-NEXT:         storage f80 [size=16, align=16];
// DEFAULT-NEXT:         storage f128 [size=16, align=16];
// DEFAULT-NEXT:         storage d32 [size=4, align=4];
// DEFAULT-NEXT:         storage d64 [size=8, align=8];
// DEFAULT-NEXT:         storage d128 [size=16, align=16];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     atomic_layout = unchanged;
// DEFAULT-NEXT:     alloca [padding=8, align=16];
// DEFAULT-NEXT:     type @type[[TYPE_E:[0-9]+]] E = enum : u32 {
// DEFAULT-NEXT:         %[[VALUE_A:[0-9]+]] A = const<i32>(0);
// DEFAULT-NEXT:     } [size=4, align=4];
// DEFAULT-NEXT:     global %[[VALUE_v:[0-9]+]] v: @type[[TYPE_E]] [storage=static] [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_p:[0-9]+]] p: ptr<u32> [storage=static] = pointer_cast<ptr<u32>, reason=assign>(addr_of<ptr<@type[[TYPE_E]]>>(%[[VALUE_v]])) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_pfn:[0-9]+]] pfn: ptr<fn(@type[[TYPE_E]]) -> void> [storage=static] = pointer_cast<ptr<fn(@type[[TYPE_E]]) -> void>, reason=assign>(addr_of<ptr<fn(u32) -> void>>(%[[VALUE_foo:[0-9]+]])) [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_foo]] @foo(%[[VALUE0:[0-9]+]] <unnamed>: u32) -> void [linkage=external];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
