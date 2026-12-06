#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char storage[64];

static int render(const char *fmt, int precision, int alt, int sign, int big) {
  char *bufpt;
  char *out;
  char *extra = 0;
  unsigned char flag_dp;
  int length = 0;
  int width = 0;
  int total = 0;
  for (; *fmt; fmt++) {
    switch (*fmt) {
      case 'f': {
        if (big) {
          if (precision == 0) {
            bufpt = malloc(32);
            if (bufpt == 0) return -1;
            extra = bufpt;
          } else if (precision < 0) {
            width = length = 0;
            break;
          } else {
            bufpt = storage;
          }
        } else {
          bufpt = storage;
        }
        out = bufpt;
        flag_dp = (precision > 0 ? 1 : 0) | alt;
        if (sign) *(bufpt++) = '-';
        *(bufpt++) = '1';
        if (flag_dp) *(bufpt++) = '.';
        if (flag_dp && alt) *(bufpt++) = '0';
        length = (int)(bufpt - out);
        bufpt = out;
        break;
      }
      case 's':
        bufpt = "str";
        length = 3;
        goto adjust;
      case 'q':
        bufpt = "q";
        length = 1;
      adjust:
        width -= length;
        break;
      default:
        bufpt = "?";
        length = 1;
        break;
    }
    total += length + width;
    if (length) printf("%.*s|", length, bufpt);
  }
  free(extra);
  printf("\n");
  return total;
}

int main(void) {
  int total = 0;
  for (int p = -1; p < 3; p++)
    for (int a = 0; a < 2; a++)
      for (int b = 0; b < 2; b++)
        total += render("fsqfx", p, a, a ^ b, b);
  printf("%d\n", total);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut storage: __SlateAlign16<[i8; 64]> = __SlateAlign16(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::malloc;
// CHECK-NEXT: use slate_support::free;
// CHECK-EMPTY:
// CHECK-NEXT: fn render(mut fmt: *const i8, precision: i32, alt: i32, sign: i32, big: i32) -> i32 {
// CHECK-NEXT:     let mut bufpt: *mut i8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut extra: *mut i8 = core::ptr::null_mut::<i8>();
// CHECK-NEXT:     let mut length: i32 = 0;
// CHECK-NEXT:     let mut width: i32 = 0;
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     while (unsafe { *fmt }) != 0 {
// CHECK-NEXT:         let mut out: *mut i8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let mut flag_dp: u8 = 0;
// CHECK-NEXT:         '[[JOIN_0:__join_[0-9]+]]: {
// CHECK-NEXT:             let [[T_0:__t[0-9]+]]: i32 = unsafe { *fmt as i32 };
// CHECK-NEXT:             if [[T_0]] == (b'f' as i32) {
// CHECK-NEXT:                 if big != 0 {
// CHECK-NEXT:                     if precision == 0 {
// CHECK-NEXT:                         bufpt = unsafe {
// CHECK-NEXT:                             (malloc(32u64 as usize) as *mut ()) as *mut i8
// CHECK-NEXT:                         };
// CHECK-NEXT:                         if bufpt.is_null() {
// CHECK-NEXT:                             return -1;
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             extra = bufpt;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         if precision < 0 {
// CHECK-NEXT:                             length = 0;
// CHECK-NEXT:                             width = 0;
// CHECK-NEXT:                             break '[[JOIN_0]];
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             bufpt = unsafe {
// CHECK-NEXT:                                 core::ptr::addr_of_mut!(storage.0) as *mut i8
// CHECK-NEXT:                             };
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     bufpt = unsafe { core::ptr::addr_of_mut!(storage.0) as *mut i8 };
// CHECK-NEXT:                 }
// CHECK-NEXT:                 out = bufpt;
// CHECK-NEXT:                 flag_dp = (((precision > 0) as i32) | alt) as u8;
// CHECK-NEXT:                 if sign != 0 {
// CHECK-NEXT:                     let mut [[V_0:__v[0-9]+]]: *mut i8 = bufpt;
// CHECK-NEXT:                     bufpt = unsafe { [[V_0]].add(1) };
// CHECK-NEXT:                     unsafe {
// CHECK-NEXT:                         *[[V_0]] = b'-' as i8;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:                 let mut [[V_1:__v[0-9]+]]: *mut i8 = bufpt;
// CHECK-NEXT:                 bufpt = unsafe { [[V_1]].add(1) };
// CHECK-NEXT:                 unsafe {
// CHECK-NEXT:                     *[[V_1]] = b'1' as i8;
// CHECK-NEXT:                 }
// CHECK-NEXT:                 if flag_dp != 0 {
// CHECK-NEXT:                     let mut [[V_2:__v[0-9]+]]: *mut i8 = bufpt;
// CHECK-NEXT:                     bufpt = unsafe { [[V_2]].add(1) };
// CHECK-NEXT:                     unsafe {
// CHECK-NEXT:                         *[[V_2]] = b'.' as i8;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:                 if flag_dp != 0 && alt != 0 {
// CHECK-NEXT:                     let mut [[V_3:__v[0-9]+]]: *mut i8 = bufpt;
// CHECK-NEXT:                     bufpt = unsafe { [[V_3]].add(1) };
// CHECK-NEXT:                     unsafe {
// CHECK-NEXT:                         *[[V_3]] = b'0' as i8;
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:                 length = unsafe { (bufpt.offset_from(out as *mut i8) as i64) as i32 };
// CHECK-NEXT:                 bufpt = out;
// CHECK-NEXT:                 break '[[JOIN_0]];
// CHECK-NEXT:             } else {
// CHECK-NEXT:                 if [[T_0]] == (b's' as i32) {
// CHECK-NEXT:                     bufpt = c"str".as_ptr() as *mut i8;
// CHECK-NEXT:                     length = 3;
// CHECK-NEXT:                 } else {
// CHECK-NEXT:                     if [[T_0]] == (b'q' as i32) {
// CHECK-NEXT:                         bufpt = c"q".as_ptr() as *mut i8;
// CHECK-NEXT:                         length = 1;
// CHECK-NEXT:                     } else {
// CHECK-NEXT:                         bufpt = c"?".as_ptr() as *mut i8;
// CHECK-NEXT:                         length = 1;
// CHECK-NEXT:                         break '[[JOIN_0]];
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:             width -= length;
// CHECK-NEXT:         }
// CHECK-NEXT:         total += length + width;
// CHECK-NEXT:         if length != 0 {
// CHECK-NEXT:             let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:             unsafe { slate_support::printf(c"%.*s|".as_ptr(), length, bufpt) };
// CHECK-NEXT:             slate_support::__slate_flush_stdout();
// CHECK-NEXT:         }
// CHECK-NEXT:         fmt = unsafe { fmt.add(1) };
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { free(extra as *mut core::ffi::c_void) };
// CHECK-NEXT:     println!("");
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for p in -1i32..3i32 {
// CHECK-NEXT:         for a in 0i32..2i32 {
// CHECK-NEXT:             for b in 0i32..2i32 {
// CHECK-NEXT:                 total += render(c"fsqfx".as_ptr(), p, a, a ^ b, b);
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("{}", total);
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
