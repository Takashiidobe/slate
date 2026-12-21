// SLATE-FILECHECK-DEFINES IR
// SLATE-FILECHECK-ARGS --dump-ir
#include <string.h>

__declspec(deprecated("a" "b")) int old_api(void);

char *copy(char *destination, const char *source) {
    return strcpy(destination, source) + old_api();
}

// SLATE-FILECHECK-BEGIN IR
// IR: module {
// IR-NEXT:     target "x86_64-pc-windows-msvc" {
// IR-NEXT:         endian = little;
// IR-NEXT:         pointer [size=8, align=8];
// IR-NEXT:         stack_alignment = 16;
// IR-NEXT:         long_double = f64;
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
// IR-NEXT:         storage f128 [size=16, align=16];
// IR-NEXT:         storage d32 [size=4, align=4];
// IR-NEXT:         storage d64 [size=8, align=8];
// IR-NEXT:         storage d128 [size=16, align=16];
// IR-NEXT:     }
// IR-NEXT:     atomic_layout = lock_prefix;
// IR-NEXT:     fn %[[VALUE_strcpy:[0-9]+]] @strcpy(%[[VALUE__Destination:[0-9]+]] _Destination: ptr<i8>, %[[VALUE__Source:[0-9]+]] _Source: ptr<const i8>) -> ptr<i8> [linkage=external];
// IR-NEXT:     fn %[[VALUE_old_api:[0-9]+]] @old_api() -> i32 [linkage=external];
// IR-NEXT:     fn %[[VALUE_copy:[0-9]+]] @copy(%[[VALUE_destination:[0-9]+]] destination: ptr<i8>, %[[VALUE_source:[0-9]+]] source: ptr<const i8>) -> ptr<i8> [linkage=external] [fallthrough=ub_if_used] {
// IR-NEXT:         return ptr_offset<ptr<i8>, subtract=false, element=i8, overflow=ub>(call<ptr<i8>, signature=fn(ptr<i8>, ptr<const i8>) -> ptr<i8>>(%[[VALUE_strcpy]], read<ptr<i8>>(%[[VALUE_destination]]), read<ptr<const i8>>(%[[VALUE_source]])), call<i32, signature=fn() -> i32>(%[[VALUE_old_api]]));
// IR-NEXT:     }
// IR-NEXT: }
// SLATE-FILECHECK-END IR
