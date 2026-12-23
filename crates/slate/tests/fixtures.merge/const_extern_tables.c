// merge-sources: units/const_extern_tables_helper.c
#include <stdio.h>

struct desc {
    const int *bits;
    int count;
};

extern const int lengths[];
extern const char *const names[3];
extern const struct desc length_desc;
extern const int limit;

static int sum(const int *values, int count) {
    int total = 0;
    for (int i = 0; i < count; i++) {
        total += values[i];
    }
    return total;
}

int main(void) {
    const int *tail = &lengths[1];
    printf("%d %d\n", lengths[0], *tail);
    printf("%s %s\n", names[0], names[2]);
    printf("%d %d\n", sum(length_desc.bits, length_desc.count), limit);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-x86_64: 2 compiles
// CHECK-NEXT:   const_extern_tables.c: [] 1 compiled
// CHECK-NEXT:   units/const_extern_tables_helper.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 2 compiles
// CHECK-NEXT:   const_extern_tables.c: [] 1 compiled
// CHECK-NEXT:   units/const_extern_tables_helper.c: [] 1 compiled
// CHECK-NEXT: total: 4 compiles across 2 targets
// CHECK-NEXT: unit const_extern_tables: 11 items, 1 gated, 0 duplicated functions
// CHECK-NEXT:   spliced fn:__slate_main: 2 variants
// CHECK-NEXT: unit const_extern_tables_helper: 11 items, 1 gated, 0 duplicated functions
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 8 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file const_extern_tables_helper.rs
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct desc {
// CHECK-NEXT:     bits: *const i32,
// CHECK-NEXT:     count: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlignLargeArray<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(transparent)]
// CHECK-NEXT: struct __SlateConst<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: static length_desc: __SlateConst<desc> = __SlateConst(
// CHECK-NEXT:     {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: desc = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].bits = core::ptr::addr_of!(lengths.0) as *const i32;
// CHECK-NEXT:         [[T_0]].count = 4i32;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: static lengths: __SlateAlignLargeArray<[i32; 4]> = __SlateAlignLargeArray(
// CHECK-NEXT:     [3i32, 5i32, 8i32, 13i32],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: static limit: i32 = 29;
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: static names: __SlateAlignLargeArray<[*const c_char; 3]> = __SlateAlignLargeArray(
// CHECK-NEXT:     [c"lit".as_ptr(), c"len".as_ptr(), c"dist".as_ptr()],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlignLargeArray<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateConst<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[path = "const_extern_tables_helper.rs"]
// CHECK-NEXT: mod __slate_unit_const_extern_tables_helper;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct desc {
// CHECK-NEXT:     bits: *const i32,
// CHECK-NEXT:     count: i32,
// CHECK-NEXT: }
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
// CHECK-NEXT: //! merge-sources: units/const_extern_tables_helper.c
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let tail: *const i32 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of!(lengths) as *const i32).add(1)
// CHECK-NEXT:     };
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%d %d\n".as_ptr(),
// CHECK-NEXT:                 *(core::ptr::addr_of!(lengths) as *const i32).add(0),
// CHECK-NEXT:                 *tail,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::printf(c"%s %s\n".as_ptr(), names[0], names[2]) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%d %d\n".as_ptr(),
// CHECK-NEXT:                 sum(length_desc.bits, length_desc.count),
// CHECK-NEXT:                 limit,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!(
// CHECK-NEXT:             "{} {}",
// CHECK-NEXT:             unsafe { *(core::ptr::addr_of!(lengths) as *const i32).add(0) },
// CHECK-NEXT:             unsafe { *tail }
// CHECK-NEXT:         );
// CHECK-NEXT:         slate_support::c_println!(
// CHECK-NEXT:             "{} {}",
// CHECK-NEXT:             unsafe { slate_support::c_text(names[0]) },
// CHECK-NEXT:             unsafe { slate_support::c_text(names[2]) }
// CHECK-NEXT:         );
// CHECK-NEXT:         println!(
// CHECK-NEXT:             "{} {}",
// CHECK-NEXT:             unsafe { sum(length_desc.bits, length_desc.count) },
// CHECK-NEXT:             unsafe { limit }
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn sum(values: *const i32, count: i32) -> i32 {
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for i in 0..count {
// CHECK-NEXT:         total += unsafe { *values.offset(i as isize) };
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     static lengths: [i32; 0];
// CHECK-NEXT:     static names: [*const c_char; 3];
// CHECK-NEXT:     static length_desc: desc;
// CHECK-NEXT:     static limit: i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
