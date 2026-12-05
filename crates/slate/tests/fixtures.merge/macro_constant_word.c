#include <stdio.h>

#if defined(_WIN32)
#define Z_U4 unsigned
#else
#define Z_U8 unsigned long long
#define Z_U4 unsigned
#endif

#define W 8
#if W == 8 && defined(Z_U8)
typedef Z_U8 z_word_t;
#elif defined(Z_U4)
#undef W
#define W 4
typedef Z_U4 z_word_t;
#endif

static const z_word_t table[4] = {1, 3, 5, 7};

static z_word_t word_big(z_word_t data) {
    int k;
    for (k = 0; k < W; k++)
        data = (data << 8) ^ table[(data >> ((W - 1) << 3)) & 3];
    return data;
}

int main(void) {
    printf("%llu %d\n", (unsigned long long)word_big(0x0102030405060708ull & (z_word_t)-1), W);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-x86_64: 1 compiles
// CHECK-NEXT:   macro_constant_word.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 1 compiles
// CHECK-NEXT:   macro_constant_word.c: [] 1 compiled
// CHECK-NEXT: total: 2 compiles across 2 targets
// CHECK-NEXT: unit macro_constant_word: 13 items, 7 gated, 0 duplicated functions
// CHECK-NEXT:   hoisted fn:word_big: 2 variants
// CHECK-NEXT:   spliced fn:__slate_main: 2 variants
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 0 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: const W: i32 = 8i32;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: static table: __SlateAlignLargeArray<[u64; 4]> = __SlateAlignLargeArray(
// CHECK-NEXT:     [1u64, 3u64, 5u64, 7u64],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: type __SlateHoist_word_big = u64;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: const W: i32 = 4i32;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: static table: __SlateAlignLargeArray<[u32; 4]> = __SlateAlignLargeArray(
// CHECK-NEXT:     [1u32, 3u32, 5u32, 7u32],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: type __SlateHoist_word_big = u32;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlignLargeArray<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main() }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%llu %d\n".as_ptr(),
// CHECK-NEXT:                 word_big(0x0102030405060708 & (-1i32 as u64)) as u64,
// CHECK-NEXT:                 W,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%llu %d\n".as_ptr(),
// CHECK-NEXT:                 word_big((0x0102030405060708 & ((-1i32 as u32) as u64)) as u32) as u64,
// CHECK-NEXT:                 W,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn word_big(mut data: __SlateHoist_word_big) -> __SlateHoist_word_big {
// CHECK-NEXT:     for k in 0..W {
// CHECK-NEXT:         data = data << 8i32 ^ table.0[(data >> (W - 1 << 3i32) & 3) as usize];
// CHECK-NEXT:     }
// CHECK-NEXT:     return data;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlignLargeArray<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
