// SLATE-FILECHECK-DEFINES DEFAULT
// SLATE-FILECHECK-ARGS --dump-ir --show-metadata

#include <stddef.h>

size_t read_items(void *buffer, size_t count);

size_t full_items(void *buffer, size_t size, size_t length) {
    return length ? read_items(buffer, length) / size : 0;
}

size_t either(size_t length, int flag) {
    return flag && read_items(NULL, length);
}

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
// DEFAULT-NEXT:     type @type[[TYPE_size_t:[0-9]+]] size_t = u64 [c="unsigned long"];
// DEFAULT-NEXT:     fn %[[VALUE_read_items:[0-9]+]] @read_items(%[[VALUE_buffer:[0-9]+]] buffer: ptr<void> [c="void *"], %[[VALUE_count:[0-9]+]] count: u64 [c="size_t"] [c_canon="unsigned long"] [typedef_chain="size_t"]) -> u64 [linkage=external] [c="size_t(void *, size_t)"] [c_canon="unsigned long(void *, unsigned long)"] [typedef_chain="size_t"];
// DEFAULT-NEXT:     fn %[[VALUE_full_items:[0-9]+]] @full_items(%[[VALUE_buffer_2:[0-9]+]] buffer: ptr<void> [c="void *"], %[[VALUE_size:[0-9]+]] size: u64 [c="size_t"] [c_canon="unsigned long"] [typedef_chain="size_t"], %[[VALUE_length:[0-9]+]] length: u64 [c="size_t"] [c_canon="unsigned long"] [typedef_chain="size_t"]) -> u64 [linkage=external] [fallthrough=ub_if_used] [c_storage="none"] [c_return="size_t"] [c="size_t(void *, size_t, size_t)"] [c_canon="unsigned long(void *, unsigned long, unsigned long)"] [typedef_chain="size_t"] {
// DEFAULT-NEXT:         let %[[VALUE0:[0-9]+]]: u64 [synthetic] [c="size_t"];
// DEFAULT-NEXT:         if ne<u64>(read<u64>(%[[VALUE_length]]) [c="size_t"], const<u64>(0))
// DEFAULT-NEXT:             write<u64>(%[[VALUE0]], div<u64, by_zero=ub>(call<u64, signature=fn(ptr<void>, u64) -> u64>(%[[VALUE_read_items]], read<ptr<void>>(%[[VALUE_buffer_2]]), read<u64>(%[[VALUE_length]]) [c="size_t"]) [c="size_t"], read<u64>(%[[VALUE_size]]) [c="size_t"]) [c="size_t"]) [c="size_t"];
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<u64>(%[[VALUE0]], reinterpret<u64, reason=usual_arith, fits=unknown>(widen<i64, reason=usual_arith>(const<i32>(0))) [c="size_t"]) [c="size_t"];
// DEFAULT-NEXT:         return read<u64>(%[[VALUE0]]) [c="size_t"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_either:[0-9]+]] @either(%[[VALUE_length_2:[0-9]+]] length: u64 [c="size_t"] [c_canon="unsigned long"] [typedef_chain="size_t"], %[[VALUE_flag:[0-9]+]] flag: i32 [c="int"]) -> u64 [linkage=external] [fallthrough=ub_if_used] [c_storage="none"] [c_return="size_t"] [c="size_t(size_t, int)"] [c_canon="unsigned long(unsigned long, int)"] [typedef_chain="size_t"] {
// DEFAULT-NEXT:         let %[[VALUE1:[0-9]+]]: bool [synthetic];
// DEFAULT-NEXT:         if ne<i32>(read<i32>(%[[VALUE_flag]]), const<i32>(0))
// DEFAULT-NEXT:             write<bool>(%[[VALUE1]], ne<u64>(call<u64, signature=fn(ptr<void>, u64) -> u64>(%[[VALUE_read_items]], null<ptr<void>>, read<u64>(%[[VALUE_length_2]]) [c="size_t"]) [c="size_t"], const<u64>(0)));
// DEFAULT-NEXT:         else
// DEFAULT-NEXT:             write<bool>(%[[VALUE1]], const<bool>(false));
// DEFAULT-NEXT:         return from_bool<u64, reason=return>(read<bool>(%[[VALUE1]])) [c="size_t"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
