// merge-extra-targets: linux-aarch64 aarch64-unknown-linux-gnu clang
#include <stdio.h>

const char copyright[] = " deflate 1.3.1 Copyright 1995-2024 Jean-loup Gailly and Mark Adler ";
static const unsigned char magic[4] = "\x1f\x8b";
static signed char sign[3] = "-+";
static const char banner[] = "merged banner";

int main(void) {
    char word[8] = "merge";
    word[0] = 'M';
    puts(banner);
    printf("%s %s %d %d %d\n", copyright, word, magic[0], magic[1], sign[0]);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-aarch64: 1 compiles
// CHECK-NEXT:   string_initialized_arrays.c: [] 1 compiled
// CHECK-NEXT: target linux-x86_64: 1 compiles
// CHECK-NEXT:   string_initialized_arrays.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 1 compiles
// CHECK-NEXT:   string_initialized_arrays.c: [] 1 compiled
// CHECK-NEXT: total: 3 compiles across 3 targets
// CHECK-NEXT: unit string_initialized_arrays: 13 items, 5 gated, 0 duplicated functions
// CHECK-NEXT:   spliced fn:__slate_main: 2 variants
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 0 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(target_arch = "aarch64")]
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: struct __SlateAlignLargeArray<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(target_arch = "x86_64")]
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlignLargeArray<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(unix)]
// CHECK-NEXT: static banner: &str = "merged banner";
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: static banner: &core::ffi::CStr = c"merged banner";
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: static copyright: __SlateAlignLargeArray<[c_char; 68]> = __SlateAlignLargeArray(
// CHECK-NEXT:     slate_support::__slate_chars(
// CHECK-NEXT:         b" deflate 1.3.1 Copyright 1995-2024 Jean-loup Gailly and Mark Adler \0",
// CHECK-NEXT:     ),
// CHECK-NEXT: );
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
// CHECK-NEXT: //! merge-extra-targets: linux-aarch64 aarch64-unknown-linux-gnu clang
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "aarch64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut word: [c_char; 8] = slate_support::__slate_chars(b"merge\0\0\0");
// CHECK-NEXT:     word[0] = b'M' as c_char;
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe { slate_support::puts(banner.as_ptr()) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%s %s %d %d %d\n".as_ptr(),
// CHECK-NEXT:                 core::ptr::addr_of!(copyright.0) as *const c_char,
// CHECK-NEXT:                 word.as_mut_ptr() as *mut c_char,
// CHECK-NEXT:                 magic[0] as i32,
// CHECK-NEXT:                 magic[1] as i32,
// CHECK-NEXT:                 sign[0] as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!("{}", banner);
// CHECK-NEXT:         slate_support::c_println!(
// CHECK-NEXT:             "{} {} {} {} {}",
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 slate_support::c_text(core::ptr::addr_of!(copyright.0) as *const c_char)
// CHECK-NEXT:             },
// CHECK-NEXT:             unsafe { slate_support::c_text(word.as_mut_ptr() as *mut c_char) },
// CHECK-NEXT:             magic[0] as i32,
// CHECK-NEXT:             magic[1] as i32,
// CHECK-NEXT:             unsafe { sign[0] as i32 }
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static magic: [u8; 4] = *b"\x1f\x8b\0\0";
// CHECK-EMPTY:
// CHECK-NEXT: static mut sign: [i8; 3] = slate_support::__slate_chars(b"-+\0");
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlignLargeArray<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
