#include <stdio.h>

#define MASK 0xF0u

static const unsigned char magic[] = {'G', 'I', 'F', 0x38, 071, 10};
static unsigned flags = 0x1000;

static char letter(int upper) {
  char c = 'a';
  if (upper)
    c = 'A';
  return c;
}

static int escapes(void) {
  signed char newline = '\n';
  unsigned char quote = '\'';
  unsigned char dquote = '"';
  unsigned char backslash = '\\';
  unsigned char nul = '\0';
  unsigned char escape = '\x1b';
  return newline + quote + dquote + backslash + nul + escape;
}

static unsigned radixes(unsigned x) {
  unsigned long long wide = 0x10;
  short narrow = 017;
  unsigned char wrapped = 0x1FF;
  int negative = -0x10;
  int all = 0xFFFFFFFF;
  x |= 0x8000;
  x ^= 0b00101;
  x += 0x076dc419 & 0x0200;
  return (x & MASK) + (unsigned)wide + narrow + wrapped + negative + all;
}

static int shifted(int x) {
  int sum = 0;
  for (int i = 0; i < 0x8; i++)
    sum += (x >> i) & 0x1;
  return sum;
}

int main(void) {
  char buffer[0x10];
  char *p = buffer;
  *p++ = 'o';
  *p++ = 'k';
  *p = '\0';
  printf("%s %c %c\n", buffer, letter(0), letter(1));
  printf("%d %u %d\n", escapes(), radixes(0x123), shifted(0xFF));
  for (unsigned i = 0; i < sizeof magic; i++)
    printf("%u ", magic[i]);
  printf("%u\n", flags);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: const MASK: u32 = 0xf0u32;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static magic: [u8; 6] = [b'G', b'I', b'F', 0x38, 0o71, 10];
// CHECK-EMPTY:
// CHECK-NEXT: static mut flags: u32 = 0x1000;
// CHECK-EMPTY:
// CHECK-NEXT: fn letter(upper: i32) -> i8 {
// CHECK-NEXT:     let mut c: i8 = b'a' as i8;
// CHECK-NEXT:     if upper != 0 {
// CHECK-NEXT:         c = b'A' as i8;
// CHECK-NEXT:     }
// CHECK-NEXT:     c
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn escapes() -> i32 {
// CHECK-NEXT:     let newline: i8 = b'\n' as i8;
// CHECK-NEXT:     let quote: u8 = b'\'';
// CHECK-NEXT:     let dquote: u8 = b'"';
// CHECK-NEXT:     let backslash: u8 = b'\\';
// CHECK-NEXT:     let nul: u8 = b'\0';
// CHECK-NEXT:     let escape: u8 = b'\x1b';
// CHECK-NEXT:     (newline as i32) + (quote as i32) + (dquote as i32) + (backslash as i32)
// CHECK-NEXT:         + (nul as i32) + (escape as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn radixes(mut x: u32) -> u32 {
// CHECK-NEXT:     let wide: u64 = 0x10;
// CHECK-NEXT:     let narrow: i16 = 0o17;
// CHECK-NEXT:     let wrapped: u8 = 255;
// CHECK-NEXT:     let negative: i32 = -0x10;
// CHECK-NEXT:     let all: i32 = -1;
// CHECK-NEXT:     x |= 0x8000;
// CHECK-NEXT:     x ^= 0b00101;
// CHECK-NEXT:     x = x.wrapping_add((0x076dc419i32 & 0x0200i32) as u32);
// CHECK-NEXT:     (x & MASK)
// CHECK-NEXT:         .wrapping_add(wide as u32)
// CHECK-NEXT:         .wrapping_add(narrow as u32)
// CHECK-NEXT:         .wrapping_add(wrapped as u32)
// CHECK-NEXT:         .wrapping_add(negative as u32)
// CHECK-NEXT:         .wrapping_add(all as u32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn shifted(x: i32) -> i32 {
// CHECK-NEXT:     let mut sum: i32 = 0;
// CHECK-NEXT:     for i in 0i32..0x8i32 {
// CHECK-NEXT:         sum += x >> i & 0x1;
// CHECK-NEXT:     }
// CHECK-NEXT:     sum
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut buffer: __SlateAlign16<[i8; 16]> = __SlateAlign16([0i8; 16]);
// CHECK-NEXT:     let mut p: *mut i8 = buffer.0.as_mut_ptr();
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: *mut i8 = p;
// CHECK-NEXT:     p = unsafe { [[V_0]].add(1) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_0]] = b'o' as i8;
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: *mut i8 = p;
// CHECK-NEXT:     p = unsafe { [[V_1]].add(1) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_1]] = b'k' as i8;
// CHECK-NEXT:         *p = b'\0' as i8;
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %c %c\n".as_ptr(),
// CHECK-NEXT:             buffer.0.as_mut_ptr(),
// CHECK-NEXT:             letter(0i32) as i32,
// CHECK-NEXT:             letter(1i32) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %u %d\n".as_ptr(),
// CHECK-NEXT:             escapes(),
// CHECK-NEXT:             radixes(0x123u32),
// CHECK-NEXT:             shifted(0xffi32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64) < (core::mem::size_of::<[u8; 6]>() as u64) {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe { slate_support::printf(c"%u ".as_ptr(), magic[i as usize] as i32) };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%u\n".as_ptr(), flags) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     0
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
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
