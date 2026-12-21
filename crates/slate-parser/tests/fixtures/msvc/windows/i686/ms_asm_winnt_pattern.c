// SLATE-FILECHECK-DEFINES DEFAULT

// the i686 winnt.h shapes: EDX:EAX results and a bare `__asm int` statement.
typedef unsigned __int64 ULONGLONG;
typedef long long LONGLONG;
typedef unsigned long DWORD;

#pragma warning(disable:4035)

__inline ULONGLONG Int64ShllMod32(ULONGLONG Value, DWORD ShiftCount) {
    __asm {
        mov     ecx, ShiftCount
        mov     eax, dword ptr [Value]
        mov     edx, dword ptr [Value+4]
        shld    edx, eax, cl
        shl     eax, cl
    }
}

__inline LONGLONG Int64ShraMod32(LONGLONG Value, DWORD ShiftCount) {
    __asm {
        mov     ecx, ShiftCount
        mov     eax, dword ptr [Value]
        mov     edx, dword ptr [Value+4]
        shrd    eax, edx, cl
        sar     edx, cl
    }
}

#pragma warning(default:4035)

__inline void DbgRaiseAssertionFailure(void) {
    __asm int 0x2c
}

ULONGLONG shift(ULONGLONG value, DWORD count) {
    DbgRaiseAssertionFailure();
    return Int64ShllMod32(value, count) + (ULONGLONG)Int64ShraMod32((LONGLONG)value, count);
}

// SLATE-FILECHECK-BEGIN DEFAULT
// DEFAULT: module {
// DEFAULT-NEXT:     target "i686-pc-windows-msvc" {
// DEFAULT-NEXT:         endian = little;
// DEFAULT-NEXT:         pointer [size=4, align=4];
// DEFAULT-NEXT:         stack_alignment = 4;
// DEFAULT-NEXT:         long_double = f64;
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
// DEFAULT-NEXT:         storage f128 [size=16, align=16];
// DEFAULT-NEXT:         storage d32 [size=4, align=4];
// DEFAULT-NEXT:         storage d64 [size=8, align=8];
// DEFAULT-NEXT:         storage d128 [size=16, align=16];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     atomic_layout = lock_prefix;
// DEFAULT-NEXT:     type @type[[TYPE_ULONGLONG:[0-9]+]] ULONGLONG = u64;
// DEFAULT-NEXT:     type @type[[TYPE_LONGLONG:[0-9]+]] LONGLONG = i64;
// DEFAULT-NEXT:     type @type[[TYPE_DWORD:[0-9]+]] DWORD = u32;
// DEFAULT-NEXT:     fn %[[VALUE_Int64ShllMod32:[0-9]+]] @Int64ShllMod32(%[[VALUE_Value:[0-9]+]] Value: u64 [c="ULONGLONG"], %[[VALUE_ShiftCount:[0-9]+]] ShiftCount: u32 [c="DWORD"]) -> u64 [linkage=external] [inline=hint] [definition=discardable] [fallthrough=ret(or<u64>(widen<u64, reason=return>(read<u32>(%[[VALUE0:[0-9]+]])), shl<u64, overflow=wrap, amount_out_of_range=ub>(widen<u64, reason=return>(read<u32>(%[[VALUE1:[0-9]+]])), const<u32>(32))))] [c="ULONGLONG(ULONGLONG, DWORD)"] {
// DEFAULT-NEXT:         let %[[VALUE0]]: u32 [synthetic] = const<u32>(0);
// DEFAULT-NEXT:         let %[[VALUE1]]: u32 [synthetic] = const<u32>(0);
// DEFAULT-NEXT:         asm volatile "mov ecx, ShiftCount\nmov eax, dword ptr [Value]\nmov edx, dword ptr [Value + 4]\nshld edx, eax, cl\nshl eax, cl" [dialect=intel] {
// DEFAULT-NEXT:             template: "mov ecx, " addr(%2) "\nmov eax, " addr<dword>(%3) "\nmov edx, " addr<dword>(%3 + 4) "\nshld edx, eax, cl\nshl eax, cl";
// DEFAULT-NEXT:             out 0 "{eax}" [{ax}] width 32 place<u32>(%[[VALUE0]]);
// DEFAULT-NEXT:             out 1 "{edx}" [{dx}] width 32 place<u32>(%[[VALUE1]]);
// DEFAULT-NEXT:             in 2 [ShiftCount] mem<read> place<u32>(%[[VALUE_ShiftCount]]);
// DEFAULT-NEXT:             in 3 [Value] mem<read> place<u64>(%[[VALUE_Value]]);
// DEFAULT-NEXT:             clobbers: "ecx" as cx;
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_Int64ShraMod32:[0-9]+]] @Int64ShraMod32(%[[VALUE_Value_2:[0-9]+]] Value: i64 [c="LONGLONG"], %[[VALUE_ShiftCount_2:[0-9]+]] ShiftCount: u32 [c="DWORD"]) -> i64 [linkage=external] [inline=hint] [definition=discardable] [fallthrough=ret(reinterpret<i64, reason=return, fits=unknown>(or<u64>(widen<u64, reason=return>(read<u32>(%[[VALUE2:[0-9]+]])), shl<u64, overflow=wrap, amount_out_of_range=ub>(widen<u64, reason=return>(read<u32>(%[[VALUE3:[0-9]+]])), const<u32>(32)))))] [c="LONGLONG(LONGLONG, DWORD)"] {
// DEFAULT-NEXT:         let %[[VALUE2]]: u32 [synthetic] = const<u32>(0);
// DEFAULT-NEXT:         let %[[VALUE3]]: u32 [synthetic] = const<u32>(0);
// DEFAULT-NEXT:         asm volatile "mov ecx, ShiftCount\nmov eax, dword ptr [Value]\nmov edx, dword ptr [Value + 4]\nshrd eax, edx, cl\nsar edx, cl" [dialect=intel] {
// DEFAULT-NEXT:             template: "mov ecx, " addr(%2) "\nmov eax, " addr<dword>(%3) "\nmov edx, " addr<dword>(%3 + 4) "\nshrd eax, edx, cl\nsar edx, cl";
// DEFAULT-NEXT:             out 0 "{eax}" [{ax}] width 32 place<u32>(%[[VALUE2]]);
// DEFAULT-NEXT:             out 1 "{edx}" [{dx}] width 32 place<u32>(%[[VALUE3]]);
// DEFAULT-NEXT:             in 2 [ShiftCount] mem<read> place<u32>(%[[VALUE_ShiftCount_2]]);
// DEFAULT-NEXT:             in 3 [Value] mem<read> place<i64>(%[[VALUE_Value_2]]);
// DEFAULT-NEXT:             clobbers: "ecx" as cx;
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_DbgRaiseAssertionFailure:[0-9]+]] @DbgRaiseAssertionFailure() -> void [linkage=external] [inline=hint] [definition=discardable] [fallthrough=ret_void] {
// DEFAULT-NEXT:         asm volatile "int 44" [dialect=intel] {
// DEFAULT-NEXT:             template: "int 44";
// DEFAULT-NEXT:         }
// DEFAULT-NEXT:     }
// DEFAULT-NEXT:     fn %[[VALUE_shift:[0-9]+]] @shift(%[[VALUE_value:[0-9]+]] value: u64 [c="ULONGLONG"], %[[VALUE_count:[0-9]+]] count: u32 [c="DWORD"]) -> u64 [linkage=external] [fallthrough=ub_if_used] [c="ULONGLONG(ULONGLONG, DWORD)"] {
// DEFAULT-NEXT:         call<void, signature=fn() -> void>(%[[VALUE_DbgRaiseAssertionFailure]]);
// DEFAULT-NEXT:         return add<u64, overflow=wrap>(call<u64, signature=fn(u64, u32) -> u64>(%[[VALUE_Int64ShllMod32]], read<u64>(%[[VALUE_value]]) [c="ULONGLONG"], read<u32>(%[[VALUE_count]]) [c="DWORD"]) [c="ULONGLONG"], reinterpret<u64, reason=explicit, fits=unknown>(call<i64, signature=fn(i64, u32) -> i64>(%[[VALUE_Int64ShraMod32]], reinterpret<i64, reason=explicit, fits=unknown>(read<u64>(%[[VALUE_value]]) [c="ULONGLONG"]) [c="LONGLONG"], read<u32>(%[[VALUE_count]]) [c="DWORD"]) [c="LONGLONG"]) [c="ULONGLONG"]) [c="ULONGLONG"];
// DEFAULT-NEXT:     }
// DEFAULT-NEXT: }
// SLATE-FILECHECK-END DEFAULT
