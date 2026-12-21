// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-ARGS --compact-ir

enum E { A };
void takes_unsigned(unsigned int);
void (*takes_enum)(enum E) = &takes_unsigned;

void takes_enum_value(enum E);
void (*takes_unsigned_value)(unsigned int) = takes_enum_value;

void takes_open_array(int (*)[]);
void (*takes_sized_array)(int (*)[3]) = takes_open_array;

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
// DEFAULT-NEXT:     global %[[VALUE_takes_enum:[0-9]+]] takes_enum: ptr<fn(@type[[TYPE_E]]) -> void> [storage=static] = pointer_cast<ptr<fn(@type[[TYPE_E]]) -> void>>(addr_of<ptr<fn(u32) -> void>>(%[[VALUE_takes_unsigned:[0-9]+]])) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_takes_unsigned_value:[0-9]+]] takes_unsigned_value: ptr<fn(u32) -> void> [storage=static] = pointer_cast<ptr<fn(u32) -> void>>(function_decay<ptr<fn(@type[[TYPE_E]]) -> void>>(%[[VALUE_takes_enum_value:[0-9]+]])) [linkage=external];
// DEFAULT-NEXT:     global %[[VALUE_takes_sized_array:[0-9]+]] takes_sized_array: ptr<fn(ptr<array<i32, 3>>) -> void> [storage=static] = pointer_cast<ptr<fn(ptr<array<i32, 3>>) -> void>>(function_decay<ptr<fn(ptr<array<i32, incomplete>>) -> void>>(%[[VALUE_takes_open_array:[0-9]+]])) [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_takes_unsigned]] @takes_unsigned(%[[VALUE0:[0-9]+]] <unnamed>: u32) -> void [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_takes_enum_value]] @takes_enum_value(%[[VALUE1:[0-9]+]] <unnamed>: @type[[TYPE_E]]) -> void [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_takes_open_array]] @takes_open_array(%[[VALUE2:[0-9]+]] <unnamed>: ptr<array<i32, incomplete>>) -> void [linkage=external];
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
