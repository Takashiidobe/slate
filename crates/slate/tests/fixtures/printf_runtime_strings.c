#include <stdio.h>
#include <string.h>

#define SHOW(text) printf("<%s>\n", text)
#define SHOW_CHAR(c) printf("<%c>\n", c)

struct __attribute__((packed)) tag {
  char letter;
  int  number;
  char name[4];
};

static char changing[8] = "before";
static char buffer[8]   = "buffer";

static int change(void) {
  strcpy(changing, "after");
  return 1;
}

static const char *pick(int index) {
  static const char *const names[] = {"zero", "one", NULL};
  return names[index];
}

static size_t shown(const char *text) {
  printf("%s has %zu\n", text, strlen(text));
  return strlen(text);
}

static void bytes(const unsigned char *text, void *any) {
  printf("%s %s\n", text, (char *)any);
  printf("[%6s|%-6s|%.2s|%5.1s]\n", text, text, text, text);
}

int main(int argc, char **argv) {
  char latin[]      = "caf\xe9";
  char utf8[]       = "caf\u00e9";
  char open[4]      = {'o', 'p', 'e', 'n'};
  char empty[1]     = "";
  char long_text[300];
  memset(long_text, 'x', sizeof long_text - 1);
  long_text[sizeof long_text - 1] = 0;

  printf("%s and %s %d%%\n", latin, pick(argc), argc);
  bytes((unsigned char *)latin, utf8);
  bytes((unsigned char *)utf8, latin);
  printf("%.4s|%.*s\n", open, 4, open);
  printf("%.4s|\n", open);
  printf("[%s|%3s|%-3s]\n", empty, empty, empty);
  printf("%s\n", long_text);
  printf("%s {}\n", pick(argc + 1));
  printf("%8s|\n", pick(argc + 1));
  printf("%s %d\n", changing, change());
  shown(utf8);
  printf("%s\n", buffer);
  printf("%s", latin);
  printf("\n");

  puts(latin);
  puts(pick(0));
  fputs(latin, stdout);
  fputs("\n", stdout);
  fputs(pick(1), stderr);
  fprintf(stderr, ": %s\n", latin);

  char       c   = latin[3];
  struct tag tag = {'t', 7, "tag"};
  printf("%c%c%c\n", c, 'a' + argc, latin[0]);
  printf("[%3c|%-3c]\n", c, c);
  printf("%c %d %s\n", tag.letter, tag.number, tag.name);
  printf("%c", 0x100 + argc);
  for (int i = 0; latin[i]; i++) putchar(latin[i]);
  putchar('0' + argc);
  putchar('\n');

  SHOW(latin);
  SHOW("literal");
  SHOW_CHAR(c);
  SHOW_CHAR('l');
  int length = printf("%s\n", latin);
  return length != 5;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu i686-unknown-linux-gnu aarch64-unknown-linux-gnu armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW_CHAR {
// CHECK-NEXT:     ($c:expr) => {
// CHECK-NEXT:         slate_support::c_println!("<{}>", slate_support::c_byte(($c) as u8));
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHOW {
// CHECK-NEXT:     ($text:expr) => {
// CHECK-NEXT:         slate_support::c_println!("<{}>", unsafe { slate_support::c_text($text) });
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct tag {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     letter: i8,
// I686-UNKNOWN-LINUX-GNU-NEXT:     letter: i8,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     letter: u8,
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     letter: u8,
// CHECK-NEXT:     number: i32,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     name: [i8; 4],
// I686-UNKNOWN-LINUX-GNU-NEXT:     name: [i8; 4],
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     name: [u8; 4],
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     name: [u8; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: #[repr(C, align(16))]
// X86_64-UNKNOWN-LINUX-GNU-NEXT: struct __SlateAlign16<T>(T);
// I686-UNKNOWN-LINUX-GNU-NEXT: #[repr(transparent)]
// I686-UNKNOWN-LINUX-GNU-NEXT: struct __SlateConst<T>(T);
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: #[repr(transparent)]
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: struct __SlateConst<T>(T);
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: #[repr(transparent)]
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: struct __SlateConst<T>(T);
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// I686-UNKNOWN-LINUX-GNU-NEXT: unsafe impl<T> Sync for __SlateConst<T> {}
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: unsafe impl<T> Sync for __SlateConst<T> {}
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: unsafe impl<T> Sync for __SlateConst<T> {}
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: static mut changing: [i8; 8] = slate_support::__slate_chars(b"before\0\0");
// I686-UNKNOWN-LINUX-GNU-NEXT: static mut changing: [i8; 8] = slate_support::__slate_chars(b"before\0\0");
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: static mut changing: [u8; 8] = *b"before\0\0";
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: static mut changing: [u8; 8] = *b"before\0\0";
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: static mut buffer: [i8; 8] = slate_support::__slate_chars(b"buffer\0\0");
// I686-UNKNOWN-LINUX-GNU-NEXT: static mut buffer: [i8; 8] = slate_support::__slate_chars(b"buffer\0\0");
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: static mut buffer: [u8; 8] = *b"buffer\0\0";
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: static mut buffer: [u8; 8] = *b"buffer\0\0";
// CHECK-EMPTY:
// CHECK-NEXT: fn change() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         strcpy(
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             (core::ptr::addr_of_mut!(changing) as *mut i8) as *mut core::ffi::c_char,
// I686-UNKNOWN-LINUX-GNU-NEXT:             (core::ptr::addr_of_mut!(changing) as *mut i8) as *mut core::ffi::c_char,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             (core::ptr::addr_of_mut!(changing) as *mut u8) as *mut core::ffi::c_char,
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:             (core::ptr::addr_of_mut!(changing) as *mut u8) as *mut core::ffi::c_char,
// CHECK-NEXT:             c"after".as_ptr() as *const core::ffi::c_char,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         ) as *mut i8
// I686-UNKNOWN-LINUX-GNU-NEXT:         ) as *mut i8
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         ) as *mut u8
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         ) as *mut u8
// CHECK-NEXT:     };
// CHECK-NEXT:     1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::strcpy;
// CHECK-NEXT: use slate_support::strlen;
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: fn pick(index: i32) -> *const i8 {
// I686-UNKNOWN-LINUX-GNU-NEXT: fn pick(index: i32) -> *const i8 {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: fn pick(index: i32) -> *const u8 {
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: fn pick(index: i32) -> *const u8 {
// CHECK-NEXT:     names.0[index as usize]
// CHECK-NEXT: }
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: static names: __SlateAlign16<[*const i8; 3]> = __SlateAlign16(
// I686-UNKNOWN-LINUX-GNU-NEXT: static names: __SlateConst<[*const i8; 3]> = __SlateConst(
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     [c"zero".as_ptr(), c"one".as_ptr(), core::ptr::null::<i8>()],
// I686-UNKNOWN-LINUX-GNU-NEXT:     [c"zero".as_ptr(), c"one".as_ptr(), core::ptr::null::<i8>()],
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: static names: __SlateConst<[*const u8; 3]> = __SlateConst(
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     [c"zero".as_ptr(), c"one".as_ptr(), core::ptr::null::<u8>()],
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: static names: __SlateConst<[*const u8; 3]> = __SlateConst(
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     [c"zero".as_ptr(), c"one".as_ptr(), core::ptr::null::<u8>()],
// CHECK-NEXT: );
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: fn shown(text: *const i8) -> u64 {
// I686-UNKNOWN-LINUX-GNU-NEXT: fn shown(text: *const i8) -> u32 {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: fn shown(text: *const u8) -> u64 {
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: fn shown(text: *const u8) -> u32 {
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{} has {}",
// CHECK-NEXT:         unsafe { slate_support::c_text(text) },
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { strlen(text as *const core::ffi::c_char) as u64 }
// I686-UNKNOWN-LINUX-GNU-NEXT:         unsafe { strlen(text as *const core::ffi::c_char) as u32 }
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { strlen(text as *const core::ffi::c_char) as u64 }
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         unsafe { strlen(text as *const core::ffi::c_char) as u32 }
// CHECK-NEXT:     );
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     unsafe { strlen(text as *const core::ffi::c_char) as u64 }
// I686-UNKNOWN-LINUX-GNU-NEXT:     unsafe { strlen(text as *const core::ffi::c_char) as u32 }
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     unsafe { strlen(text as *const core::ffi::c_char) as u64 }
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     unsafe { strlen(text as *const core::ffi::c_char) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bytes(text: *const u8, any: *mut ()) {
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         unsafe { slate_support::c_text(text) },
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(any as *mut i8) }
// I686-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(any as *mut i8) }
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(any as *mut u8) }
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         unsafe { slate_support::c_text(any as *mut u8) }
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "[{:>6}|{:<6}|{:.2}|{:>5.1}]",
// CHECK-NEXT:         unsafe { slate_support::c_text(text) },
// CHECK-NEXT:         unsafe { slate_support::c_text(text) },
// CHECK-NEXT:         unsafe { slate_support::c_text(text) },
// CHECK-NEXT:         unsafe { slate_support::c_text(text) }
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// I686-UNKNOWN-LINUX-GNU-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let mut latin: [i8; 5] = slate_support::__slate_chars(b"caf\xe9\0");
// I686-UNKNOWN-LINUX-GNU-NEXT:     let mut latin: [i8; 5] = slate_support::__slate_chars(b"caf\xe9\0");
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let mut utf8: [i8; 6] = slate_support::__slate_chars(b"caf\xc3\xa9\0");
// I686-UNKNOWN-LINUX-GNU-NEXT:     let mut utf8: [i8; 6] = slate_support::__slate_chars(b"caf\xc3\xa9\0");
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let mut open: [i8; 4] = [b'o' as i8, b'p' as i8, b'e' as i8, b'n' as i8];
// I686-UNKNOWN-LINUX-GNU-NEXT:     let mut open: [i8; 4] = [b'o' as i8, b'p' as i8, b'e' as i8, b'n' as i8];
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let mut empty: [i8; 1] = slate_support::__slate_chars(b"\0");
// I686-UNKNOWN-LINUX-GNU-NEXT:     let mut empty: [i8; 1] = slate_support::__slate_chars(b"\0");
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let mut long_text: __SlateAlign16<[i8; 300]> = __SlateAlign16([0i8; 300]);
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     long_text.0[0usize..(core::mem::size_of::<[i8; 300]>() as u64).wrapping_sub(1)
// I686-UNKNOWN-LINUX-GNU-NEXT:     let mut long_text: [i8; 300] = [0i8; 300];
// I686-UNKNOWN-LINUX-GNU-NEXT:     long_text[0usize..(core::mem::size_of::<[i8; 300]>() as u32).wrapping_sub(1)
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let mut latin: [u8; 5] = *b"caf\xe9\0";
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let mut utf8: [u8; 6] = *b"caf\xc3\xa9\0";
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let mut open: [u8; 4] = [b'o', b'p', b'e', b'n'];
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let mut empty: [u8; 1] = *b"\0";
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let mut long_text: [u8; 300] = [0u8; 300];
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     long_text[0usize..(core::mem::size_of::<[u8; 300]>() as u64).wrapping_sub(1)
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     let mut latin: [u8; 5] = *b"caf\xe9\0";
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     let mut utf8: [u8; 6] = *b"caf\xc3\xa9\0";
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     let mut open: [u8; 4] = [b'o', b'p', b'e', b'n'];
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     let mut empty: [u8; 1] = *b"\0";
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     let mut long_text: [u8; 300] = [0u8; 300];
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     long_text[0usize..(core::mem::size_of::<[u8; 300]>() as u32).wrapping_sub(1)
// CHECK-NEXT:             as usize]
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         .fill((b'x' as i32) as i8);
// I686-UNKNOWN-LINUX-GNU-NEXT:         .fill((b'x' as i32) as i8);
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     long_text.0[(core::mem::size_of::<[i8; 300]>() as u64).wrapping_sub(1) as usize] = 0;
// I686-UNKNOWN-LINUX-GNU-NEXT:     long_text[(core::mem::size_of::<[i8; 300]>() as u32).wrapping_sub(1) as usize] = 0;
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         .fill((b'x' as i32) as u8);
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     long_text[(core::mem::size_of::<[u8; 300]>() as u64).wrapping_sub(1) as usize] = 0;
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         .fill((b'x' as i32) as u8);
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     long_text[(core::mem::size_of::<[u8; 300]>() as u32).wrapping_sub(1) as usize] = 0;
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{} and {} {}%",
// CHECK-NEXT:         unsafe { slate_support::c_text(latin.as_mut_ptr()) },
// CHECK-NEXT:         unsafe { slate_support::c_text(pick(argc)) },
// CHECK-NEXT:         argc
// CHECK-NEXT:     );
// CHECK-NEXT:     bytes((latin.as_mut_ptr() as *mut u8) as *const u8, utf8.as_mut_ptr() as *mut ());
// CHECK-NEXT:     bytes((utf8.as_mut_ptr() as *mut u8) as *const u8, latin.as_mut_ptr() as *mut ());
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%.4s|%.*s\n".as_ptr(),
// CHECK-NEXT:             open.as_mut_ptr(),
// CHECK-NEXT:             4i32,
// CHECK-NEXT:             open.as_mut_ptr(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{:.4}|",
// CHECK-NEXT:         unsafe { slate_support::c_text(open.as_mut_ptr()) }
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "[{}|{:>3}|{:<3}]",
// CHECK-NEXT:         unsafe { slate_support::c_text(empty.as_mut_ptr()) },
// CHECK-NEXT:         unsafe { slate_support::c_text(empty.as_mut_ptr()) },
// CHECK-NEXT:         unsafe { slate_support::c_text(empty.as_mut_ptr()) }
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{}",
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(long_text.0.as_mut_ptr()) }
// I686-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(long_text.as_mut_ptr()) }
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(long_text.as_mut_ptr()) }
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         unsafe { slate_support::c_text(long_text.as_mut_ptr()) }
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{} {{[{][{]}}}}",
// CHECK-NEXT:         unsafe { slate_support::c_text(pick(argc + 1)) }
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{:>8}|",
// CHECK-NEXT:         unsafe { slate_support::c_text(pick(argc + 1)) }
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{} {}",
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(core::ptr::addr_of_mut!(changing) as *mut i8) },
// I686-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(core::ptr::addr_of_mut!(changing) as *mut i8) },
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(core::ptr::addr_of_mut!(changing) as *mut u8) },
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         unsafe { slate_support::c_text(core::ptr::addr_of_mut!(changing) as *mut u8) },
// CHECK-NEXT:         change()
// CHECK-NEXT:     );
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     shown(utf8.as_mut_ptr() as *const i8);
// I686-UNKNOWN-LINUX-GNU-NEXT:     shown(utf8.as_mut_ptr() as *const i8);
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     shown(utf8.as_mut_ptr() as *const u8);
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     shown(utf8.as_mut_ptr() as *const u8);
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{}",
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(core::ptr::addr_of_mut!(buffer) as *mut i8) }
// I686-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(core::ptr::addr_of_mut!(buffer) as *mut i8) }
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(core::ptr::addr_of_mut!(buffer) as *mut u8) }
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         unsafe { slate_support::c_text(core::ptr::addr_of_mut!(buffer) as *mut u8) }
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_print!("{}", unsafe { slate_support::c_text(latin.as_mut_ptr()) });
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     println!();
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{}",
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(latin.as_mut_ptr() as *const i8) }
// I686-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(latin.as_mut_ptr() as *const i8) }
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(latin.as_mut_ptr() as *const u8) }
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         unsafe { slate_support::c_text(latin.as_mut_ptr() as *const u8) }
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_println!("{}", unsafe { slate_support::c_text(pick(0)) });
// CHECK-NEXT:     slate_support::c_print!(
// CHECK-NEXT:         "{}",
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(latin.as_mut_ptr() as *const i8) }
// I686-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(latin.as_mut_ptr() as *const i8) }
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         unsafe { slate_support::c_text(latin.as_mut_ptr() as *const u8) }
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         unsafe { slate_support::c_text(latin.as_mut_ptr() as *const u8) }
// CHECK-NEXT:     );
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     println!();
// CHECK-NEXT:     slate_support::c_eprint!("{}", unsafe { slate_support::c_text(pick(1)) });
// CHECK-NEXT:     slate_support::c_eprintln!(
// CHECK-NEXT:         ": {}",
// CHECK-NEXT:         unsafe { slate_support::c_text(latin.as_mut_ptr()) }
// CHECK-NEXT:     );
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     let c: i8 = latin[3];
// I686-UNKNOWN-LINUX-GNU-NEXT:     let c: i8 = latin[3];
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     let c: u8 = latin[3];
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     let c: u8 = latin[3];
// CHECK-NEXT:     let mut tag: tag = tag {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         letter: b't' as i8,
// I686-UNKNOWN-LINUX-GNU-NEXT:         letter: b't' as i8,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         letter: b't',
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         letter: b't',
// CHECK-NEXT:         number: 7,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         name: slate_support::__slate_chars(b"tag\0"),
// I686-UNKNOWN-LINUX-GNU-NEXT:         name: slate_support::__slate_chars(b"tag\0"),
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         name: *b"tag\0",
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         name: *b"tag\0",
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "{}{}{}",
// CHECK-NEXT:         slate_support::c_byte(c as u8),
// CHECK-NEXT:         slate_support::c_byte(((b'a' as i32) + argc) as u8),
// CHECK-NEXT:         slate_support::c_byte(latin[0] as u8)
// CHECK-NEXT:     );
// CHECK-NEXT:     slate_support::c_println!(
// CHECK-NEXT:         "[{:>3}|{:<3}]",
// CHECK-NEXT:         slate_support::c_byte(c as u8),
// CHECK-NEXT:         slate_support::c_byte(c as u8)
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%c %d %s\n".as_ptr(),
// CHECK-NEXT:             tag.letter as i32,
// CHECK-NEXT:             tag.number,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:             core::ptr::addr_of_mut!(tag.name) as *mut i8,
// I686-UNKNOWN-LINUX-GNU-NEXT:             core::ptr::addr_of_mut!(tag.name) as *mut i8,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:             core::ptr::addr_of_mut!(tag.name) as *mut u8,
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:             core::ptr::addr_of_mut!(tag.name) as *mut u8,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     slate_support::c_print!("{}", slate_support::c_byte((0x100 + argc) as u8));
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let mut i: i32 = 0;
// CHECK-NEXT:     while latin[i as usize] != 0 {
// CHECK-NEXT:         slate_support::c_print!("{}", slate_support::c_byte(latin[i as usize] as u8));
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         i += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     slate_support::c_print!("{}", slate_support::c_byte(((b'0' as i32) + argc) as u8));
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     println!();
// CHECK-NEXT:     SHOW!(latin.as_mut_ptr());
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     SHOW!(c"literal".as_ptr() as *mut i8);
// I686-UNKNOWN-LINUX-GNU-NEXT:     SHOW!(c"literal".as_ptr() as *mut i8);
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     SHOW!(c"literal".as_ptr() as *mut u8);
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     SHOW!(c"literal".as_ptr() as *mut u8);
// CHECK-NEXT:     SHOW_CHAR!(c);
// CHECK-NEXT:     SHOW_CHAR!(b'l' as i32);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     let length: i32 = unsafe {
// CHECK-NEXT:         slate_support::printf(c"%s\n".as_ptr(), latin.as_mut_ptr())
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     (length != 5) as i32
// CHECK-NEXT: }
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
