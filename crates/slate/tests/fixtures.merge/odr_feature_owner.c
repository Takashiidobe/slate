// merge-sources: units/odr_feature_owner_helper.c
// merge-features: alpha beta
#include <stdio.h>

int helper_format(char *out, size_t size, int value);

int main(void) {
    char text[32];
#ifndef ALPHA
    snprintf(text, sizeof text, "main %d", 1);
    puts(text);
#endif
#ifdef BETA
    printf("beta\n");
#endif
    helper_format(text, sizeof text, 2);
    puts(text);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-x86_64: 5 compiles
// CHECK-NEXT:   odr_feature_owner.c: [alpha,beta] 4 compiled
// CHECK-NEXT:   units/odr_feature_owner_helper.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 5 compiles
// CHECK-NEXT:   odr_feature_owner.c: [alpha,beta] 4 compiled
// CHECK-NEXT:   units/odr_feature_owner_helper.c: [] 1 compiled
// CHECK-NEXT: total: 10 compiles across 2 targets
// CHECK-NEXT: unit odr_feature_owner: 11 items, 3 gated, 0 duplicated functions
// CHECK-NEXT:   spliced fn:__slate_main: 8 variants
// CHECK-NEXT: unit odr_feature_owner_helper: 15 items, 13 gated, 1 duplicated functions
// CHECK-NEXT:   duplicated fn:helper_format: 2 variants
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: projection: 8 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 3 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(all(unix, not(feature = "alpha")))]
// CHECK-NEXT: use slate_support::snprintf;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(all(windows, not(feature = "alpha")))]
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     #[link_name = "__slate_odr_snprintf"]
// CHECK-NEXT:     fn snprintf([[ARG_0:arg[0-9]+]]: *mut c_char, [[ARG_1:arg[0-9]+]]: size_t, [[ARG_2:arg[0-9]+]]: *const c_char, ...) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[path = "odr_feature_owner_helper.rs"]
// CHECK-NEXT: mod __slate_unit_odr_feature_owner_helper;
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
// CHECK-NEXT: //! merge-sources: units/odr_feature_owner_helper.c
// CHECK-NEXT: //!
// CHECK-NEXT: //! merge-features: alpha beta
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut text: __SlateAlignLargeArray<[c_char; 32]> = __SlateAlignLargeArray(
// CHECK-NEXT:         [0i8; 32],
// CHECK-NEXT:     );
// CHECK-NEXT:     #[cfg(all(windows, not(feature = "alpha")))]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             snprintf(
// CHECK-NEXT:                 text.0.as_mut_ptr() as *mut c_char,
// CHECK-NEXT:                 core::mem::size_of::<[c_char; 32]>() as size_t,
// CHECK-NEXT:                 c"main %d".as_ptr(),
// CHECK-NEXT:                 1i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(all(windows, any(not(feature = "alpha"), feature = "beta")))]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(all(windows, not(feature = "alpha")))]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::puts(text.0.as_mut_ptr() as *const c_char) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(all(windows, not(feature = "alpha"), feature = "beta"))]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(all(windows, feature = "beta"))]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::printf(c"beta\n".as_ptr()) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(all(unix, not(feature = "alpha")))]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             snprintf(
// CHECK-NEXT:                 (text.0.as_mut_ptr() as *mut c_char) as *mut core::ffi::c_char,
// CHECK-NEXT:                 (core::mem::size_of::<[c_char; 32]>() as size_t) as usize,
// CHECK-NEXT:                 c"main %d".as_ptr() as *const core::ffi::c_char,
// CHECK-NEXT:                 1i32,
// CHECK-NEXT:             ) as i32
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::c_println!(
// CHECK-NEXT:             "{}",
// CHECK-NEXT:             unsafe { slate_support::c_text(text.0.as_mut_ptr() as *const c_char) }
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(all(unix, feature = "beta"))]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!("beta");
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         helper_format(
// CHECK-NEXT:             text.0.as_mut_ptr() as *mut c_char,
// CHECK-NEXT:             core::mem::size_of::<[c_char; 32]>() as size_t,
// CHECK-NEXT:             2,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::puts(text.0.as_mut_ptr() as *const c_char) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         slate_support::c_println!(
// CHECK-NEXT:             "{}",
// CHECK-NEXT:             unsafe { slate_support::c_text(text.0.as_mut_ptr() as *const c_char) }
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn helper_format([[ARG_0]]: *mut c_char, [[ARG_1]]: size_t, [[ARG_2]]: i32) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlignLargeArray<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: use slate_support::size_t;
// CHECK-NEXT: file odr_feature_owner_helper.rs
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn helper_format(out: *mut c_char, size: size_t, value: i32) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         snprintf(
// CHECK-NEXT:             out as *mut core::ffi::c_char,
// CHECK-NEXT:             size as usize,
// CHECK-NEXT:             c"helper %d".as_ptr() as *const core::ffi::c_char,
// CHECK-NEXT:             value,
// CHECK-NEXT:         ) as i32
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: use slate_support::snprintf;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: #[unsafe(export_name = "__slate_odr___local_stdio_printf_options")]
// CHECK-NEXT: extern "C-unwind" fn __local_stdio_printf_options() -> *mut u64 {
// CHECK-NEXT:     core::ptr::addr_of_mut!(_OptionsStorage)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __crt_locale_data {}
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __crt_locale_pointers {
// CHECK-NEXT:     locinfo: *mut __crt_locale_data,
// CHECK-NEXT:     mbcinfo: *mut __crt_multibyte_data,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __crt_multibyte_data {}
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: #[unsafe(export_name = "__slate_odr_snprintf")]
// CHECK-NEXT: unsafe extern "C-unwind" fn snprintf(
// CHECK-NEXT:     _Buffer: *mut c_char,
// CHECK-NEXT:     _BufferCount: size_t,
// CHECK-NEXT:     _Format: *const c_char,
// CHECK-NEXT:     mut __va_args: ...,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     let mut _ArgList: *mut c_char = core::ptr::null_mut();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *core::ptr::addr_of_mut!(_ArgList) = core::mem::transmute::<core::ffi::VaList<'_>, *mut i8>(
// CHECK-NEXT:             __va_args.clone(),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let _Result: i32 = vsnprintf(_Buffer, _BufferCount, _Format, _ArgList);
// CHECK-NEXT:     _ArgList = core::ptr::null_mut::<c_char>();
// CHECK-NEXT:     _Result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: #[unsafe(export_name = "__slate_odr_vsnprintf")]
// CHECK-NEXT: extern "C-unwind" fn vsnprintf(
// CHECK-NEXT:     _Buffer: *mut c_char,
// CHECK-NEXT:     _BufferCount: size_t,
// CHECK-NEXT:     _Format: *const c_char,
// CHECK-NEXT:     _ArgList: *mut c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     let _Result: i32 = unsafe {
// CHECK-NEXT:         __stdio_common_vsprintf(
// CHECK-NEXT:             *__local_stdio_printf_options() | 1u64 << 1i32,
// CHECK-NEXT:             _Buffer,
// CHECK-NEXT:             _BufferCount,
// CHECK-NEXT:             _Format,
// CHECK-NEXT:             core::ptr::null_mut::<__crt_locale_pointers>(),
// CHECK-NEXT:             _ArgList,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     if _Result < 0 { -1 } else { _Result }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn helper_format(out: *mut c_char, size: size_t, value: i32) -> i32 {
// CHECK-NEXT:     unsafe { snprintf(out, size, c"helper %d".as_ptr(), value) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: static mut _OptionsStorage: u64 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __va_start([[ARG_0]]: *mut *mut c_char, ...);
// CHECK-NEXT:     fn __stdio_common_vsprintf(
// CHECK-NEXT:         [[ARG_0]]: u64,
// CHECK-NEXT:         [[ARG_1]]: *mut c_char,
// CHECK-NEXT:         [[ARG_2]]: size_t,
// CHECK-NEXT:         [[ARG_3:arg[0-9]+]]: *const c_char,
// CHECK-NEXT:         [[ARG_4:arg[0-9]+]]: *mut __crt_locale_pointers,
// CHECK-NEXT:         [[ARG_5:arg[0-9]+]]: *mut c_char,
// CHECK-NEXT:     ) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: use slate_support::size_t;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
