typedef unsigned long size_t;
size_t strlen(const char *);
int strcmp(const char *, const char *);
struct api { int id; unsigned char len; };
static struct api apis[] = { {1, strlen("AB")}, {2, strlen("hello")} };
static int order = strcmp("a", "b");
int get(int i) { return apis[i].len + order; }

// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-DEFINES FREESTANDING FREESTANDING
// SLATE-FILECHECK-PREFIX-ARGS FREESTANDING -ffreestanding
// SLATE-FILECHECK-DEFINES NO_BUILTIN_STRLEN NO_BUILTIN_STRLEN
// SLATE-FILECHECK-PREFIX-ARGS NO_BUILTIN_STRLEN -fno-builtin-strlen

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
// DEFAULT-NEXT:     atomic_layout = promote;
// DEFAULT-NEXT:     type @type[[TYPE_size_t:[0-9]+]] size_t = u64;
// DEFAULT-NEXT:     type @type[[TYPE_api:[0-9]+]] api = struct {
// DEFAULT-NEXT:         field0 id: i32;
// DEFAULT-NEXT:         field1 len: u8;
// DEFAULT-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// DEFAULT-NEXT:     global %[[VALUE_apis:[0-9]+]] apis: array<@type[[TYPE_api]], 2> [storage=static] [align=16] = aggregate<array<@type[[TYPE_api]], 2>, zero_fill=false>(index0 = aggregate<@type[[TYPE_api]], zero_fill=false>(field0 = const<i32>(1), field1 = truncate<u8, reason=assign, fits=always>(const<u64>(2) [c="__size_t"])), index1 = aggregate<@type[[TYPE_api]], zero_fill=false>(field0 = const<i32>(2), field1 = truncate<u8, reason=assign, fits=always>(const<u64>(5) [c="__size_t"]))) [linkage=internal];
// DEFAULT-NEXT:     global %[[VALUE_order:[0-9]+]] order: i32 [storage=static] = const<i32>(-1) [linkage=internal];
// DEFAULT-NEXT:     fn %[[VALUE_strlen:[0-9]+]] @strlen(%[[VALUE0:[0-9]+]] <unnamed>: ptr<const i8>) -> u64 [linkage=external] [c="size_t(const char *)"];
// DEFAULT-NEXT:     fn %[[VALUE_strcmp:[0-9]+]] @strcmp(%[[VALUE1:[0-9]+]] <unnamed>: ptr<const i8>, %[[VALUE2:[0-9]+]] <unnamed>: ptr<const i8>) -> i32 [linkage=external];
// DEFAULT-NEXT:     fn %[[VALUE_get:[0-9]+]] @get(%[[VALUE_i:[0-9]+]] i: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// DEFAULT-NEXT:         return add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u8>(field1(deref(ptr_offset<ptr<@type[[TYPE_api]]>, subtract=false, element=@type[[TYPE_api]], overflow=ub>(array_decay<ptr<@type[[TYPE_api]]>, length=Some(2)>(%[[VALUE_apis]]), read<i32>(%[[VALUE_i]]))))))), read<i32>(%[[VALUE_order]]));
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
// SLATE-FILECHECK-BEGIN FREESTANDING
// FREESTANDING: module {
// FREESTANDING-NEXT:     target "x86_64-unknown-linux-gnu" {
// FREESTANDING-NEXT:         endian = little;
// FREESTANDING-NEXT:         pointer [size=8, align=8];
// FREESTANDING-NEXT:         stack_alignment = 16;
// FREESTANDING-NEXT:         long_double = f80;
// FREESTANDING-NEXT:         storage bool [size=1, align=1];
// FREESTANDING-NEXT:         storage i8, u8 [size=1, align=1];
// FREESTANDING-NEXT:         storage i16, u16 [size=2, align=2];
// FREESTANDING-NEXT:         storage i32, u32 [size=4, align=4];
// FREESTANDING-NEXT:         storage i64, u64 [size=8, align=8];
// FREESTANDING-NEXT:         storage i128, u128 [size=16, align=16];
// FREESTANDING-NEXT:         storage bf16 [size=2, align=2];
// FREESTANDING-NEXT:         storage f16 [size=2, align=2];
// FREESTANDING-NEXT:         storage f32 [size=4, align=4];
// FREESTANDING-NEXT:         storage f64 [size=8, align=8];
// FREESTANDING-NEXT:         storage f80 [size=16, align=16];
// FREESTANDING-NEXT:         storage f128 [size=16, align=16];
// FREESTANDING-NEXT:         storage d32 [size=4, align=4];
// FREESTANDING-NEXT:         storage d64 [size=8, align=8];
// FREESTANDING-NEXT:         storage d128 [size=16, align=16];
// FREESTANDING-NEXT:     }
// FREESTANDING-NEXT:     freestanding;
// FREESTANDING-NEXT:     atomic_layout = promote;
// FREESTANDING-NEXT:     type @type[[TYPE_size_t:[0-9]+]] size_t = u64;
// FREESTANDING-NEXT:     type @type[[TYPE_api:[0-9]+]] api = struct {
// FREESTANDING-NEXT:         field0 id: i32;
// FREESTANDING-NEXT:         field1 len: u8;
// FREESTANDING-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// FREESTANDING-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<i8, 3> [storage=static] = code_units<array<i8, 3>>([65, 66, 0]) [linkage=internal];
// FREESTANDING-NEXT:     global %[[VALUE_str_2:[0-9]+]] .str[[VALUE_str_2]]: array<i8, 6> [storage=static] = code_units<array<i8, 6>>([104, 101, 108, 108, 111, 0]) [linkage=internal];
// FREESTANDING-NEXT:     global %[[VALUE_apis:[0-9]+]] apis: array<@type[[TYPE_api]], 2> [storage=static] [align=16] = aggregate<array<@type[[TYPE_api]], 2>, zero_fill=false>(index0 = aggregate<@type[[TYPE_api]], zero_fill=false>(field0 = const<i32>(1), field1 = truncate<u8, reason=assign, fits=unknown>(call<u64, signature=fn(ptr<const i8>) -> u64>(%[[VALUE_strlen:[0-9]+]], pointer_cast<ptr<const i8>, reason=arg>(array_decay<ptr<i8>, length=Some(3)>(%[[VALUE_str]]))) [c="size_t"])), index1 = aggregate<@type[[TYPE_api]], zero_fill=false>(field0 = const<i32>(2), field1 = truncate<u8, reason=assign, fits=unknown>(call<u64, signature=fn(ptr<const i8>) -> u64>(%[[VALUE_strlen]], pointer_cast<ptr<const i8>, reason=arg>(array_decay<ptr<i8>, length=Some(6)>(%[[VALUE_str_2]]))) [c="size_t"]))) [linkage=internal];
// FREESTANDING-NEXT:     global %[[VALUE_str_3:[0-9]+]] .str[[VALUE_str_3]]: array<i8, 2> [storage=static] = code_units<array<i8, 2>>([97, 0]) [linkage=internal];
// FREESTANDING-NEXT:     global %[[VALUE_str_4:[0-9]+]] .str[[VALUE_str_4]]: array<i8, 2> [storage=static] = code_units<array<i8, 2>>([98, 0]) [linkage=internal];
// FREESTANDING-NEXT:     global %[[VALUE_order:[0-9]+]] order: i32 [storage=static] = call<i32, signature=fn(ptr<const i8>, ptr<const i8>) -> i32>(%[[VALUE_strcmp:[0-9]+]], pointer_cast<ptr<const i8>, reason=arg>(array_decay<ptr<i8>, length=Some(2)>(%[[VALUE_str_3]])), pointer_cast<ptr<const i8>, reason=arg>(array_decay<ptr<i8>, length=Some(2)>(%[[VALUE_str_4]]))) [linkage=internal];
// FREESTANDING-NEXT:     fn %[[VALUE_strlen]] @strlen(%[[VALUE0:[0-9]+]] <unnamed>: ptr<const i8>) -> u64 [linkage=external] [c="size_t(const char *)"];
// FREESTANDING-NEXT:     fn %[[VALUE_strcmp]] @strcmp(%[[VALUE1:[0-9]+]] <unnamed>: ptr<const i8>, %[[VALUE2:[0-9]+]] <unnamed>: ptr<const i8>) -> i32 [linkage=external];
// FREESTANDING-NEXT:     fn %[[VALUE_get:[0-9]+]] @get(%[[VALUE_i:[0-9]+]] i: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// FREESTANDING-NEXT:         return add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u8>(field1(deref(ptr_offset<ptr<@type[[TYPE_api]]>, subtract=false, element=@type[[TYPE_api]], overflow=ub>(array_decay<ptr<@type[[TYPE_api]]>, length=Some(2)>(%[[VALUE_apis]]), read<i32>(%[[VALUE_i]]))))))), read<i32>(%[[VALUE_order]]));
// FREESTANDING-NEXT:     }
// FREESTANDING-NEXT: }
// SLATE-FILECHECK-END FREESTANDING
// SLATE-FILECHECK-BEGIN NO_BUILTIN_STRLEN
// NO_BUILTIN_STRLEN: module {
// NO_BUILTIN_STRLEN-NEXT:     target "x86_64-unknown-linux-gnu" {
// NO_BUILTIN_STRLEN-NEXT:         endian = little;
// NO_BUILTIN_STRLEN-NEXT:         pointer [size=8, align=8];
// NO_BUILTIN_STRLEN-NEXT:         stack_alignment = 16;
// NO_BUILTIN_STRLEN-NEXT:         long_double = f80;
// NO_BUILTIN_STRLEN-NEXT:         storage bool [size=1, align=1];
// NO_BUILTIN_STRLEN-NEXT:         storage i8, u8 [size=1, align=1];
// NO_BUILTIN_STRLEN-NEXT:         storage i16, u16 [size=2, align=2];
// NO_BUILTIN_STRLEN-NEXT:         storage i32, u32 [size=4, align=4];
// NO_BUILTIN_STRLEN-NEXT:         storage i64, u64 [size=8, align=8];
// NO_BUILTIN_STRLEN-NEXT:         storage i128, u128 [size=16, align=16];
// NO_BUILTIN_STRLEN-NEXT:         storage bf16 [size=2, align=2];
// NO_BUILTIN_STRLEN-NEXT:         storage f16 [size=2, align=2];
// NO_BUILTIN_STRLEN-NEXT:         storage f32 [size=4, align=4];
// NO_BUILTIN_STRLEN-NEXT:         storage f64 [size=8, align=8];
// NO_BUILTIN_STRLEN-NEXT:         storage f80 [size=16, align=16];
// NO_BUILTIN_STRLEN-NEXT:         storage f128 [size=16, align=16];
// NO_BUILTIN_STRLEN-NEXT:         storage d32 [size=4, align=4];
// NO_BUILTIN_STRLEN-NEXT:         storage d64 [size=8, align=8];
// NO_BUILTIN_STRLEN-NEXT:         storage d128 [size=16, align=16];
// NO_BUILTIN_STRLEN-NEXT:     }
// NO_BUILTIN_STRLEN-NEXT:     atomic_layout = promote;
// NO_BUILTIN_STRLEN-NEXT:     type @type[[TYPE_size_t:[0-9]+]] size_t = u64;
// NO_BUILTIN_STRLEN-NEXT:     type @type[[TYPE_api:[0-9]+]] api = struct {
// NO_BUILTIN_STRLEN-NEXT:         field0 id: i32;
// NO_BUILTIN_STRLEN-NEXT:         field1 len: u8;
// NO_BUILTIN_STRLEN-NEXT:     } [size=8, align=4, offsets=[0, 4]];
// NO_BUILTIN_STRLEN-NEXT:     global %[[VALUE_str:[0-9]+]] .str[[VALUE_str]]: array<i8, 3> [storage=static] = code_units<array<i8, 3>>([65, 66, 0]) [linkage=internal];
// NO_BUILTIN_STRLEN-NEXT:     global %[[VALUE_str_2:[0-9]+]] .str[[VALUE_str_2]]: array<i8, 6> [storage=static] = code_units<array<i8, 6>>([104, 101, 108, 108, 111, 0]) [linkage=internal];
// NO_BUILTIN_STRLEN-NEXT:     global %[[VALUE_apis:[0-9]+]] apis: array<@type[[TYPE_api]], 2> [storage=static] [align=16] = aggregate<array<@type[[TYPE_api]], 2>, zero_fill=false>(index0 = aggregate<@type[[TYPE_api]], zero_fill=false>(field0 = const<i32>(1), field1 = truncate<u8, reason=assign, fits=unknown>(call<u64, signature=fn(ptr<const i8>) -> u64>(%[[VALUE_strlen:[0-9]+]], pointer_cast<ptr<const i8>, reason=arg>(array_decay<ptr<i8>, length=Some(3)>(%[[VALUE_str]]))) [c="size_t"])), index1 = aggregate<@type[[TYPE_api]], zero_fill=false>(field0 = const<i32>(2), field1 = truncate<u8, reason=assign, fits=unknown>(call<u64, signature=fn(ptr<const i8>) -> u64>(%[[VALUE_strlen]], pointer_cast<ptr<const i8>, reason=arg>(array_decay<ptr<i8>, length=Some(6)>(%[[VALUE_str_2]]))) [c="size_t"]))) [linkage=internal];
// NO_BUILTIN_STRLEN-NEXT:     global %[[VALUE_order:[0-9]+]] order: i32 [storage=static] = const<i32>(-1) [linkage=internal];
// NO_BUILTIN_STRLEN-NEXT:     fn %[[VALUE_strlen]] @strlen(%[[VALUE0:[0-9]+]] <unnamed>: ptr<const i8>) -> u64 [linkage=external] [c="size_t(const char *)"];
// NO_BUILTIN_STRLEN-NEXT:     fn %[[VALUE_strcmp:[0-9]+]] @strcmp(%[[VALUE1:[0-9]+]] <unnamed>: ptr<const i8>, %[[VALUE2:[0-9]+]] <unnamed>: ptr<const i8>) -> i32 [linkage=external];
// NO_BUILTIN_STRLEN-NEXT:     fn %[[VALUE_get:[0-9]+]] @get(%[[VALUE_i:[0-9]+]] i: i32) -> i32 [linkage=external] [fallthrough=ub_if_used] {
// NO_BUILTIN_STRLEN-NEXT:         return add<i32, overflow=ub>(reinterpret<i32, reason=promotion, fits=unknown>(widen<u32, reason=promotion>(read<u8>(field1(deref(ptr_offset<ptr<@type[[TYPE_api]]>, subtract=false, element=@type[[TYPE_api]], overflow=ub>(array_decay<ptr<@type[[TYPE_api]]>, length=Some(2)>(%[[VALUE_apis]]), read<i32>(%[[VALUE_i]]))))))), read<i32>(%[[VALUE_order]]));
// NO_BUILTIN_STRLEN-NEXT:     }
// NO_BUILTIN_STRLEN-NEXT: }
// SLATE-FILECHECK-END NO_BUILTIN_STRLEN
