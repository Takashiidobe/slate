#include <stdio.h>

static int scan(int n, int mode) {
  int i = 0, s = 0;
  if (mode) {
    for (;;) {
      if (i >= n) goto done;
      s += i;
      i++;
    }
  }
  s += 100;
done:
  printf("scan %d %d\n", s, i);
  return s;
}

static int flags(int c) {
  int fl = 0, w = 0, done = 0;
  do {
    switch (c) {
    case '-': fl = 1; c = '+'; break;
    case '+': fl = 2; c = 'x'; break;
    default: done = 1; break;
    case 'l':
      fl = 3;
      c += 1;
      if (c == 'l') { c += 1; fl = 4; }
      done = 1;
      break;
    case '1': case '2': {
      unsigned wx = c - '0';
      while ((c = c + 1) > '0' && c < '9') wx = wx * 10 + c - '0';
      w = wx;
      if (c != '.' && c != 'l') done = 1; else c--;
      break;
    }
    }
  } while (!done);
  printf("flags %d %d %d\n", fl, w, c);
  return fl + w;
}

int main(void) {
  scan(3, 0);
  scan(3, 1);
  flags('-');
  flags('l');
  flags('1');
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn scan(n: i32, mode: i32) -> i32 {
// CHECK-NEXT:     let mut i: i32 = 0;
// CHECK-NEXT:     let mut s: i32 = 0;
// CHECK-NEXT:     '[[SLATE_BREAK_0:__slate_break_[0-9]+]]: {
// CHECK-NEXT:         if mode != 0 {
// CHECK-NEXT:             loop {
// CHECK-NEXT:                 if i >= n {
// CHECK-NEXT:                     break '[[SLATE_BREAK_0]];
// CHECK-NEXT:                 }
// CHECK-NEXT:                 s += i;
// CHECK-NEXT:                 i += 1;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:         s += 100;
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("scan {} {}", s, i);
// CHECK-NEXT:     s
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn flags(mut c: i32) -> i32 {
// CHECK-NEXT:     let mut fl: i32 = 0;
// CHECK-NEXT:     let mut w: i32 = 0;
// CHECK-NEXT:     let mut done: bool = false;
// CHECK-NEXT:     loop {
// CHECK-NEXT:         match c {
// CHECK-NEXT:             45 => {
// CHECK-NEXT:                 fl = 1;
// CHECK-NEXT:                 c = b'+' as i32;
// CHECK-NEXT:             }
// CHECK-NEXT:             43 => {
// CHECK-NEXT:                 fl = 2;
// CHECK-NEXT:                 c = b'x' as i32;
// CHECK-NEXT:             }
// CHECK-NEXT:             108 => {
// CHECK-NEXT:                 fl = 3;
// CHECK-NEXT:                 c += 1;
// CHECK-NEXT:                 if c == (b'l' as i32) {
// CHECK-NEXT:                     c += 1;
// CHECK-NEXT:                     fl = 4;
// CHECK-NEXT:                 }
// CHECK-NEXT:                 done = true;
// CHECK-NEXT:             }
// CHECK-NEXT:             49 | 50 => {
// CHECK-NEXT:                 let mut wx: u32 = (c - (b'0' as i32)) as u32;
// CHECK-NEXT:                 loop {
// CHECK-NEXT:                     let [[V_0:__v[0-9]+]]: i32 = c + 1;
// CHECK-NEXT:                     c = [[V_0]];
// CHECK-NEXT:                     if !([[V_0]] > (b'0' as i32) && c < (b'9' as i32)) {
// CHECK-NEXT:                         break;
// CHECK-NEXT:                     }
// CHECK-NEXT:                     wx = wx
// CHECK-NEXT:                         .wrapping_mul(10)
// CHECK-NEXT:                         .wrapping_add(c as u32)
// CHECK-NEXT:                         .wrapping_sub(b'0' as u32);
// CHECK-NEXT:                 }
// CHECK-NEXT:                 w = wx as i32;
// CHECK-NEXT:                 if c != (b'.' as i32) && c != (b'l' as i32) {
// CHECK-NEXT:                     done = true;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     c -= 1;
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             _ => {
// CHECK-NEXT:                 done = true;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:         if done {
// CHECK-NEXT:             break;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("flags {} {} {}", fl, w, c);
// CHECK-NEXT:     fl + w
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     scan(3i32, 0i32);
// CHECK-NEXT:     scan(3i32, 1i32);
// CHECK-NEXT:     flags(b'-' as i32);
// CHECK-NEXT:     flags(b'l' as i32);
// CHECK-NEXT:     flags(b'1' as i32);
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
