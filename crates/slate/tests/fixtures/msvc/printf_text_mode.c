#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>

#define LOG(text) fprintf(stderr, "<%s>\n", text)

static const char *pick(int index) {
  static const char *const names[] = {"zero", "two\nlines", NULL};
  return names[index];
}

static int show(const char *text) {
  printf("show %s\n", text);
  return (int)strlen(text);
}

int main(int argc, char **argv) {
  static const char name[] = "name";
  char latin[] = "caf\xe9\r\n";
  char open[4] = {'o', 'p', 'e', 'n'};

  printf("start\n\nliteral %d\n", argc);
  printf("%5d|%-5d|%05d|%+d|%x|%lu|%llu\n", argc, argc, argc, argc, 255, 7ul, 1ull << 40);
  printf("%s %s\n", name, argc ? "yes" : "no");
  printf("%s and %s", latin, pick(argc));
  printf("[%.4s|%8s|%-8s|%.2s]\n", open, pick(0), pick(0), latin);
  printf("%s|%.3s|%.6s|%9s\n", pick(argc + 1), pick(argc + 1), pick(argc + 1), pick(argc + 1));
  printf("%c%c%3c\n", latin[3], 'a' + argc, 'z');
  printf("%d\n", show("argument"));
  printf_s("printf_s %d\n", argc);
  puts("puts");
  puts(pick(1));
  putchar('p');
  putchar('0' + argc);
  putchar('\n');
  fputs("fputs\n", stdout);
  fputs(pick(1), stdout);
  putc('\n', stdout);
  printf("%.2f\n", 1.5);
  fprintf(stdout, "stdout %d\n", argc);

  fprintf(stderr, "stderr %d\n", argc);
  fputs("stderr fputs\n", stderr);
  fputs(pick(1), stderr);
  LOG("macro");
  LOG(latin);

  fflush(stdout);
  _setmode(_fileno(stdout), _O_BINARY);
  printf("binary %d\n", argc);
  printf("%s\n", pick(1));
  puts("binary puts");
  int length = printf("%s\n", name);
  return length != 5;
}

// SLATE-FILECHECK-BEGIN x86_64-pc-windows-msvc i686-pc-windows-msvc aarch64-pc-windows-msvc
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! LOG {
// CHECK-NEXT:     ($text:expr) => {
// CHECK-NEXT:         slate_support::c_eprintln!("<{}>", unsafe { slate_support::c_text($text) });
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn _setmode([[ARG_0:arg[0-9]+]]: i32, [[ARG_1:arg[0-9]+]]: i32) -> i32;
// CHECK-NEXT:     fn open([[ARG_0]]: *const i8, [[ARG_1]]: i32, ...) -> i32;
// CHECK-NEXT:     fn fflush([[ARG_0]]: *mut slate_support::FILE) -> i32;
// CHECK-NEXT:     fn _fileno([[ARG_0]]: *mut slate_support::FILE) -> i32;
// CHECK-NEXT:     fn __stdio_common_vfprintf_s(
// CHECK-NEXT:         [[ARG_0]]: u64,
// CHECK-NEXT:         [[ARG_1]]: *mut slate_support::FILE,
// CHECK-NEXT:         [[ARG_2:arg[0-9]+]]: *const i8,
// CHECK-NEXT:         [[ARG_3:arg[0-9]+]]: *mut __crt_locale_pointers,
// CHECK-NEXT:         [[ARG_4:arg[0-9]+]]: *mut i8,
// CHECK-NEXT:     ) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __crt_locale_pointers {
// CHECK-NEXT:     locinfo: *mut __crt_locale_data,
// CHECK-NEXT:     mbcinfo: *mut __crt_multibyte_data,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __crt_locale_data {}
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __crt_multibyte_data {}
// CHECK-EMPTY:
// X86_64-PC-WINDOWS-MSVC-NEXT: #[repr(C, align(16))]
// X86_64-PC-WINDOWS-MSVC-NEXT: struct __SlateAlign16<T>(T);
// I686-PC-WINDOWS-MSVC-NEXT: #[repr(transparent)]
// I686-PC-WINDOWS-MSVC-NEXT: struct __SlateConst<T>(T);
// AARCH64-PC-WINDOWS-MSVC-NEXT: #[repr(transparent)]
// AARCH64-PC-WINDOWS-MSVC-NEXT: struct __SlateConst<T>(T);
// CHECK-EMPTY:
// X86_64-PC-WINDOWS-MSVC-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// I686-PC-WINDOWS-MSVC-NEXT: unsafe impl<T> Sync for __SlateConst<T> {}
// AARCH64-PC-WINDOWS-MSVC-NEXT: unsafe impl<T> Sync for __SlateConst<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn __local_stdio_printf_options() -> *mut u64 {
// CHECK-NEXT:     core::ptr::addr_of_mut!(_OptionsStorage)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut _OptionsStorage: u64 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn _vfprintf_s_l(
// CHECK-NEXT:     _Stream: *mut slate_support::FILE,
// CHECK-NEXT:     _Format: *const i8,
// CHECK-NEXT:     _Locale: *mut __crt_locale_pointers,
// CHECK-NEXT:     _ArgList: *mut i8,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         __stdio_common_vfprintf_s(
// CHECK-NEXT:             *__local_stdio_printf_options(),
// CHECK-NEXT:             _Stream,
// CHECK-NEXT:             _Format,
// CHECK-NEXT:             _Locale,
// CHECK-NEXT:             _ArgList,
// CHECK-NEXT:         )
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::strlen;
// CHECK-EMPTY:
// X86_64-PC-WINDOWS-MSVC-NEXT: unsafe extern "C-unwind" fn printf_s(_Format: *const i8, mut __va_args: ...) -> i32 {
// X86_64-PC-WINDOWS-MSVC-NEXT:     let mut _ArgList: *mut i8 = core::ptr::null_mut();
// X86_64-PC-WINDOWS-MSVC-NEXT:     unsafe {
// X86_64-PC-WINDOWS-MSVC-NEXT:         *core::ptr::addr_of_mut!(_ArgList) = core::mem::transmute::<core::ffi::VaList<'_>, *mut i8>(
// X86_64-PC-WINDOWS-MSVC-NEXT:             __va_args.clone(),
// X86_64-PC-WINDOWS-MSVC-NEXT:         );
// X86_64-PC-WINDOWS-MSVC-NEXT:     }
// I686-PC-WINDOWS-MSVC-NEXT: unsafe extern "C-unwind" fn printf_s(mut _Format: *const i8, mut __va_args: ...) -> i32 {
// I686-PC-WINDOWS-MSVC-NEXT:     let mut _ArgList: *mut i8 = unsafe {
// I686-PC-WINDOWS-MSVC-NEXT:         (core::ptr::addr_of!(_Format) as *mut i8)
// I686-PC-WINDOWS-MSVC-NEXT:             .add(
// I686-PC-WINDOWS-MSVC-NEXT:                 ((core::mem::size_of::<*const i8>() as u32)
// I686-PC-WINDOWS-MSVC-NEXT:                     .wrapping_add(core::mem::size_of::<i32>() as u32)
// I686-PC-WINDOWS-MSVC-NEXT:                     .wrapping_sub(1)
// I686-PC-WINDOWS-MSVC-NEXT:                     & !(core::mem::size_of::<i32>() as u32).wrapping_sub(1)) as usize,
// I686-PC-WINDOWS-MSVC-NEXT:             )
// I686-PC-WINDOWS-MSVC-NEXT:     };
// AARCH64-PC-WINDOWS-MSVC-NEXT: unsafe extern "C-unwind" fn printf_s(_Format: *const i8, mut __va_args: ...) -> i32 {
// AARCH64-PC-WINDOWS-MSVC-NEXT:     let mut _ArgList: *mut i8 = core::ptr::null_mut();
// AARCH64-PC-WINDOWS-MSVC-NEXT:     unsafe {
// AARCH64-PC-WINDOWS-MSVC-NEXT:         *core::ptr::addr_of_mut!(_ArgList) = core::mem::transmute::<core::ffi::VaList<'_>, *mut i8>(
// AARCH64-PC-WINDOWS-MSVC-NEXT:             __va_args.clone(),
// AARCH64-PC-WINDOWS-MSVC-NEXT:         );
// AARCH64-PC-WINDOWS-MSVC-NEXT:     }
// CHECK-NEXT:     let _Result: i32 = _vfprintf_s_l(
// CHECK-NEXT:         slate_support::stdout(),
// CHECK-NEXT:         _Format,
// CHECK-NEXT:         core::ptr::null_mut::<__crt_locale_pointers>(),
// CHECK-NEXT:         _ArgList,
// CHECK-NEXT:     );
// CHECK-NEXT:     _ArgList = core::ptr::null_mut::<i8>();
// CHECK-NEXT:     _Result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick(index: i32) -> *const i8 {
// CHECK-NEXT:     names.0[index as usize]
// CHECK-NEXT: }
// CHECK-EMPTY:
// X86_64-PC-WINDOWS-MSVC-NEXT: static names: __SlateAlign16<[*const i8; 3]> = __SlateAlign16(
// I686-PC-WINDOWS-MSVC-NEXT: static names: __SlateConst<[*const i8; 3]> = __SlateConst(
// AARCH64-PC-WINDOWS-MSVC-NEXT: static names: __SlateConst<[*const i8; 3]> = __SlateConst(
// CHECK-NEXT:     [c"zero".as_ptr(), c"two\nlines".as_ptr(), core::ptr::null::<i8>()],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn show(text: *const i8) -> i32 {
// CHECK-NEXT:     slate_support::c_println!("show {}", unsafe { slate_support::c_text(text) });
// X86_64-PC-WINDOWS-MSVC-NEXT:     unsafe { (strlen(text as *const core::ffi::c_char) as u64) as i32 }
// I686-PC-WINDOWS-MSVC-NEXT:     unsafe { (strlen(text as *const core::ffi::c_char) as u32) as i32 }
// AARCH64-PC-WINDOWS-MSVC-NEXT:     unsafe { (strlen(text as *const core::ffi::c_char) as u64) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     let mut latin: [i8; 7] = slate_support::__slate_chars(b"caf\xe9\r\n\0");
// CHECK-NEXT:     let mut open: [i8; 4] = [b'o' as i8, b'p' as i8, b'e' as i8, b'n' as i8];
// CHECK-NEXT:     slate_support::c_println!("start\n\nliteral {}", argc);
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{:5}|{:<5}|{:05}|{:+}|{:x}|{}|{}",
// CHECK-NEXT:         argc,
// CHECK-NEXT:         argc,
// CHECK-NEXT:         argc,
// CHECK-NEXT:         argc,
// CHECK-NEXT:         255i32,
// CHECK-NEXT:         7u32,
// CHECK-NEXT:         1u64 << 40i32
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         name.to_str().unwrap(),
// CHECK-NEXT:         if argc != 0 { "yes" } else { "no" }
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_print!(
// CHECK-NEXT:         "{} and {}",
// CHECK-NEXT:         unsafe { slate_support::c_text(latin.as_mut_ptr()) },
// CHECK-NEXT:         unsafe { slate_support::c_text(pick(argc)) }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "[{:.4}|{:>8}|{:<8}|{:.2}]",
// CHECK-NEXT:         unsafe { slate_support::c_text(open.as_mut_ptr()) },
// CHECK-NEXT:         unsafe { slate_support::c_text(pick(0)) },
// CHECK-NEXT:         unsafe { slate_support::c_text(pick(0)) },
// CHECK-NEXT:         unsafe { slate_support::c_text(latin.as_mut_ptr()) }
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{}|{:.3}|{:.6}|{:>9}",
// CHECK-NEXT:         unsafe { slate_support::c_text(pick(argc + 1)) },
// CHECK-NEXT:         unsafe { slate_support::c_text(pick(argc + 1)) },
// CHECK-NEXT:         unsafe { slate_support::c_text(pick(argc + 1)) },
// CHECK-NEXT:         unsafe { slate_support::c_text(pick(argc + 1)) }
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{}{}{:>3}",
// CHECK-NEXT:         slate_support::c_byte(latin[3] as u8),
// CHECK-NEXT:         slate_support::c_byte(((b'a' as i32) + argc) as u8),
// CHECK-NEXT:         "z"
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_println!("{}", show(c"argument".as_ptr()));
// CHECK-NEXT:     unsafe { printf_s(c"printf_s %d\n".as_ptr(), argc) };
// CHECK-NEXT:     slate_support::c_println!("puts");
// CHECK-NEXT:     slate_support::c_println!("{}", unsafe { slate_support::c_text(pick(1)) });
// CHECK-NEXT:     slate_support::c_print!("p");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     slate_support::c_print!("{}", slate_support::c_byte(((b'0' as i32) + argc) as u8));
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     slate_support::c_println!();
// CHECK-NEXT:     slate_support::c_println!("fputs");
// CHECK-NEXT:     slate_support::c_print!("{}", unsafe { slate_support::c_text(pick(1)) });
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::putc(b'\n' as i32, slate_support::stdout()) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%.2f\n".as_ptr(), 1.5f64) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     slate_support::c_println!("stdout {}", argc);
// CHECK-NEXT:     slate_support::c_eprintln!("stderr {}", argc);
// CHECK-NEXT:     slate_support::c_eprintln!("stderr fputs");
// CHECK-NEXT:     slate_support::c_eprint!("{}", unsafe { slate_support::c_text(pick(1)) });
// CHECK-NEXT:     LOG!(c"macro".as_ptr() as *mut i8);
// CHECK-NEXT:     LOG!(latin.as_mut_ptr());
// CHECK-NEXT:     unsafe { fflush(slate_support::stdout()) };
// CHECK-NEXT:     unsafe { _setmode(_fileno(slate_support::stdout()), 0x8000) };
// CHECK-NEXT:     slate_support::c_println!("binary {}", argc);
// CHECK-NEXT:     slate_support::c_println!("{}", unsafe { slate_support::c_text(pick(1)) });
// CHECK-NEXT:     slate_support::c_println!("binary puts");
// CHECK-NEXT:     let length: i32 = unsafe { slate_support::printf(c"%s\n".as_ptr(), name.as_ptr()) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     (length != 5) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static name: &core::ffi::CStr = c"name";
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main(argc as _, argv as _) }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
