// merge-sources: units/signature_compatible_helper.c
#include <stdio.h>

#ifdef ALPHA
typedef long value_t;
#else
typedef int value_t;
#endif

struct opaque;
typedef struct {
    int q;
} *handle;

extern value_t scale(value_t);
extern long native_long(long);
extern int unprototyped();
extern int table[];
extern int big_unsized[];
extern int big_sized[32];
extern const char *label(void);
extern int read_opaque(struct opaque *);
extern struct opaque *make_opaque(void);
extern int read_handle(handle);
extern void quit(int) __attribute__((noreturn));

int main(void) {
    printf("%ld %ld %d %d %d %d %s %d %d\n", (long)scale(2), native_long(3), unprototyped(4), table[1],
           big_unsized[2], big_sized[3],
           label(), read_opaque(make_opaque()), read_handle(0));
    quit(0);
    return 1;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-x86_64: 6 compiles
// CHECK-NEXT:   signature_compatible.c: [alpha] 2 compiled
// CHECK-NEXT:   units/signature_compatible_helper.c: [alpha,beta] 4 compiled
// CHECK-NEXT: target windows-x86_64: 6 compiles
// CHECK-NEXT:   signature_compatible.c: [alpha] 2 compiled
// CHECK-NEXT:   units/signature_compatible_helper.c: [alpha,beta] 4 compiled
// CHECK-NEXT: total: 12 compiles across 2 targets
// CHECK-NEXT: unit signature_compatible: 20 items, 3 gated, 0 duplicated functions
// CHECK-NEXT:   spliced fn:__slate_main: 2 variants
// CHECK-NEXT: unit signature_compatible_helper: 24 items, 5 gated, 0 duplicated functions
// CHECK-NEXT:   hoisted fn:scale: 2 variants
// CHECK-NEXT:   spliced record:opaque: 2 variants
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 22 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(feature = "alpha")]
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn scale([[ARG_0:arg[0-9]+]]: c_long) -> c_long;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(feature = "alpha"))]
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn scale([[ARG_0]]: i32) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[path = "signature_compatible_helper.rs"]
// CHECK-NEXT: mod __slate_unit_signature_compatible_helper;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_signature_compatible_c_11 {
// CHECK-NEXT:     q: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct opaque {}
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
// CHECK-NEXT: //! merge-sources: units/signature_compatible_helper.c
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%ld %ld %d %d %d %d %s %d %d\n".as_ptr(),
// CHECK-NEXT:                 scale(2) as c_long,
// CHECK-NEXT:                 native_long(3),
// CHECK-NEXT:                 unprototyped(4i32),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(table) as *mut i32).add(1),
// CHECK-NEXT:                 *(core::ptr::addr_of_mut!(big_unsized) as *mut i32).add(2),
// CHECK-NEXT:                 big_sized[3],
// CHECK-NEXT:                 label(),
// CHECK-NEXT:                 read_opaque(make_opaque()),
// CHECK-NEXT:                 read_handle(
// CHECK-NEXT:                     core::ptr::null_mut::<__SlateRecord_signature_compatible_c_11>(),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         slate_support::c_println!(
// CHECK-NEXT:             "{} {} {} {} {} {} {} {} {}",
// CHECK-NEXT:             unsafe { scale(2) as c_long },
// CHECK-NEXT:             unsafe { native_long(3) },
// CHECK-NEXT:             unsafe { unprototyped(4i32) },
// CHECK-NEXT:             { unsafe { *(core::ptr::addr_of_mut!(table) as *mut i32).add(1) } },
// CHECK-NEXT:             { unsafe { *(core::ptr::addr_of_mut!(big_unsized) as *mut i32).add(2) } },
// CHECK-NEXT:             unsafe { big_sized[3] },
// CHECK-NEXT:             unsafe { slate_support::c_text(label()) },
// CHECK-NEXT:             unsafe { read_opaque(make_opaque()) },
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 read_handle(
// CHECK-NEXT:                     core::ptr::null_mut::<__SlateRecord_signature_compatible_c_11>(),
// CHECK-NEXT:                 )
// CHECK-NEXT:             }
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { quit(0) };
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { core::hint::unreachable_unchecked() };
// CHECK-NEXT:     }
// CHECK-NEXT:     1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     static mut table: [i32; 0];
// CHECK-NEXT:     static mut big_unsized: [i32; 0];
// CHECK-NEXT:     static mut big_sized: [i32; 32];
// CHECK-NEXT:     fn native_long([[ARG_0]]: c_long) -> c_long;
// CHECK-NEXT:     fn unprototyped(...) -> i32;
// CHECK-NEXT:     fn label() -> *const c_char;
// CHECK-NEXT:     fn read_opaque([[ARG_0]]: *mut opaque) -> i32;
// CHECK-NEXT:     fn make_opaque() -> *mut opaque;
// CHECK-NEXT:     fn read_handle([[ARG_0]]: *mut __SlateRecord_signature_compatible_c_11) -> i32;
// CHECK-NEXT:     fn quit([[ARG_0]]: i32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: use core::ffi::c_long;
// CHECK-NEXT: file signature_compatible_helper.rs
// CHECK-NEXT: #[cfg(feature = "alpha")]
// CHECK-NEXT: type __SlateHoist_scale = c_long;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(feature = "beta")]
// CHECK-NEXT: static mut shared: opaque = opaque {
// CHECK-NEXT:     value: 7i32,
// CHECK-NEXT:     ..opaque::ZERO
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(feature = "alpha"))]
// CHECK-NEXT: type __SlateHoist_scale = i32;
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(not(feature = "beta"))]
// CHECK-NEXT: static mut shared: opaque = opaque { value: 7i32 };
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_signature_compatible_helper_c_15 {
// CHECK-NEXT:     q: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct opaque {
// CHECK-NEXT:     value: i32,
// CHECK-NEXT:     #[cfg(feature = "beta")]
// CHECK-NEXT:     extra: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlignLargeArray<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn label() -> *const c_char {
// CHECK-NEXT:     c"ok".as_ptr()
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn make_opaque() -> *mut opaque {
// CHECK-NEXT:     core::ptr::addr_of_mut!(shared)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn native_long(x: c_long) -> c_long {
// CHECK-NEXT:     x + (core::mem::size_of::<c_long>() as c_long)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn quit(code: i32) {
// CHECK-NEXT:     std::process::exit(code);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn read_handle(
// CHECK-NEXT:     h: *mut __SlateRecord_signature_compatible_helper_c_15,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     if !h.is_null() { unsafe { (*h).q } } else { 9 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn read_opaque(opaque: *mut opaque) -> i32 {
// CHECK-NEXT:     unsafe { (*opaque).value }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn scale(x: __SlateHoist_scale) -> __SlateHoist_scale {
// CHECK-NEXT:     return x * 2;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn unprototyped(x: i32) -> i32 {
// CHECK-NEXT:     x + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: static mut big_sized: __SlateAlignLargeArray<[i32; 32]> = __SlateAlignLargeArray(
// CHECK-NEXT:     {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: [i32; 32] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]][0] = 1i32;
// CHECK-NEXT:         [[T_0]][1] = 2i32;
// CHECK-NEXT:         [[T_0]][2] = 3i32;
// CHECK-NEXT:         [[T_0]][3] = 4i32;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: static mut big_unsized: __SlateAlignLargeArray<[i32; 32]> = __SlateAlignLargeArray(
// CHECK-NEXT:     {
// CHECK-NEXT:         let mut [[T_0]]: [i32; 32] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]][0] = 1i32;
// CHECK-NEXT:         [[T_0]][1] = 2i32;
// CHECK-NEXT:         [[T_0]][2] = 3i32;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: static mut table: [i32; 3] = [1, 2, 3];
// CHECK-EMPTY:
// CHECK-NEXT: impl opaque {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         value: 0i32,
// CHECK-NEXT:         #[cfg(feature = "beta")]
// CHECK-NEXT:         extra: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlignLargeArray<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: use core::ffi::c_long;
// CHECK-NEXT: use slate_support::size_t;
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::exit;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
