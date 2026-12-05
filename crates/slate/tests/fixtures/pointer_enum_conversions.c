#include <stdint.h>
#include <stdio.h>

enum Color { RED, GREEN = 5, BLUE };
enum Signed { NEG = -3, POS = 3 };
enum Big { BIG = 0xffffffffu };

static int as_int(enum Color color) { return color; }
static enum Color from_int(int value) { return value; }
static enum Signed flip(enum Signed value) { return (enum Signed)-value; }

int main(void) {
  printf("%d %d %d\n", as_int(RED), as_int(GREEN), as_int(BLUE));
  enum Color color = from_int(6);
  printf("%d %d\n", color == BLUE, color + 1);
  color = (enum Color)42;
  printf("%d\n", (int)color);
  color++;
  printf("%d\n", color);
  printf("%d %d\n", flip(NEG), flip(POS) < 0);
  printf("%u %d\n", (unsigned)BIG, BIG > 0);
  long long wide = NEG;
  unsigned char narrow = (unsigned char)NEG;
  printf("%lld %u\n", wide, (unsigned)narrow);

  int values[4] = {10, 20, 30, 40};
  int *p        = values;
  uintptr_t address = (uintptr_t)p;
  int *back         = (int *)address;
  printf("%d %d\n", back == p, *back);
  printf("%d\n", (int)((uintptr_t)(p + 3) - address));
  intptr_t signed_address = (intptr_t)(p + 2);
  printf("%d\n", *(int *)signed_address);

  void *opaque           = &values[1];
  const int *read_only   = opaque;
  int *writable          = (int *)read_only;
  *writable             += 5;
  printf("%d\n", values[1]);

  unsigned char *bytes = (unsigned char *)&values[0];
  printf("%u %u\n", (unsigned)bytes[0], (unsigned)bytes[1]);

  void *null = (void *)0;
  printf("%d %d %d\n", null == 0, !null, (intptr_t)null == 0);
  int *from_zero = (int *)(uintptr_t)0;
  printf("%d\n", from_zero == NULL);
  printf("%d\n", (_Bool)p);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: const RED: u32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: const GREEN: u32 = 5;
// CHECK-EMPTY:
// CHECK-NEXT: const BLUE: u32 = 6;
// CHECK-EMPTY:
// CHECK-NEXT: const NEG: i32 = -3;
// CHECK-EMPTY:
// CHECK-NEXT: const POS: i32 = 3;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: fn as_int(color: u32) -> i32 {
// CHECK-NEXT:     color as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn from_int(value: i32) -> u32 {
// CHECK-NEXT:     value as u32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn flip(value: i32) -> i32 {
// CHECK-NEXT:     -value as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("{} {} {}", as_int(RED), as_int(GREEN), as_int(BLUE));
// CHECK-NEXT:     let mut color: u32 = from_int(6i32);
// CHECK-NEXT:     println!("{} {}", (color == BLUE) as i32, color.wrapping_add(1));
// CHECK-NEXT:     color = (42i32 as u32) as u32;
// CHECK-NEXT:     println!("{}", color as i32);
// CHECK-NEXT:     color = color.wrapping_add(1);
// CHECK-NEXT:     println!("{}", color);
// CHECK-NEXT:     println!("{} {}", flip(NEG), (flip(POS) < 0) as i32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %d\n".as_ptr(),
// CHECK-NEXT:             4294967295u32,
// CHECK-NEXT:             (4294967295u32 > 0u32) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let wide: i64 = NEG as i64;
// CHECK-NEXT:     let narrow: u8 = NEG as u8;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%lld %u\n".as_ptr(), wide, narrow as u32) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut values: __SlateAlign16<[i32; 4]> = __SlateAlign16(
// CHECK-NEXT:         [10i32, 20i32, 30i32, 40i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let p: *mut i32 = values.0.as_mut_ptr();
// CHECK-NEXT:     let address: u64 = p as u64;
// CHECK-NEXT:     let back: *mut i32 = address as *mut i32;
// CHECK-NEXT:     println!("{} {}", (back == p) as i32, unsafe { *back });
// CHECK-NEXT:     println!("{}", unsafe { (p.add(3) as u64).wrapping_sub(address) as i32 });
// CHECK-NEXT:     let signed_address: i64 = unsafe { p.add(2) as i64 };
// CHECK-NEXT:     println!("{}", unsafe { *(signed_address as *mut i32) });
// CHECK-NEXT:     let opaque: *mut () = unsafe { values.0.as_mut_ptr().add(1) as *mut () };
// CHECK-NEXT:     let read_only: *const i32 = opaque as *const i32;
// CHECK-NEXT:     let writable: *mut i32 = read_only as *mut i32;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *writable += 5;
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("{}", values.0[1]);
// CHECK-NEXT:     let bytes: *mut u8 = unsafe { values.0.as_mut_ptr().add(0) as *mut u8 };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %u\n".as_ptr(),
// CHECK-NEXT:             *bytes.add(0) as u32,
// CHECK-NEXT:             *bytes.add(1) as u32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let null: *mut () = core::ptr::null_mut::<()>();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         null.is_null() as i32,
// CHECK-NEXT:         null.is_null() as i32,
// CHECK-NEXT:         ((null as i64) == 0) as i32
// CHECK-NEXT:     );
// CHECK-NEXT:     let from_zero: Option<&i32> = None;
// CHECK-NEXT:     println!("{}", from_zero.is_none() as i32);
// CHECK-NEXT:     println!("{}", !p.is_null() as i32);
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
