#include <stdio.h>

enum Color { Red, Green = 4, Blue };
enum Signed { Low = -3, Mid, High = 7 };
enum Small : unsigned char { Tiny = 1, Huge = 250 };
typedef enum { Off, On } Switch;

struct Lamp {
  Switch state;
  enum Color color;
  enum Small size;
};

static enum Color favorite = Blue;
static enum Signed levels[3] = {Low, Mid, High};

static enum Color next(enum Color color) {
  if (color == Red)
    return Green;
  if (color == Green)
    return Blue;
  return Red;
}

static Switch flip(Switch value) {
  if (value == On)
    return Off;
  return On;
}

int main(void) {
  struct Lamp lamp = {On, Green, Huge};
  enum Color color = Red;
  int sum = 0;
  for (int i = 0; i < 4; i++) {
    color = next(color);
    sum += color;
  }
  lamp.state = flip(lamp.state);
  lamp.color = next(lamp.color);
  enum Small size = lamp.size;
  size = (enum Small)(size + 3);
  printf("%d %d %d %d\n", sum, lamp.state, lamp.color, size);
  printf("%d %d %d %d\n", favorite, levels[0], levels[1], levels[2]);
  printf("%zu %zu %zu\n", sizeof(enum Color), sizeof(enum Small), sizeof(struct Lamp));
  return levels[0] + favorite;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Lamp {
// CHECK-NEXT:     state: u32,
// CHECK-NEXT:     color: u32,
// CHECK-NEXT:     size: u8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: const Red: u32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: const Green: u32 = 4;
// CHECK-EMPTY:
// CHECK-NEXT: const Blue: u32 = 5;
// CHECK-EMPTY:
// CHECK-NEXT: const Low: i32 = -3;
// CHECK-EMPTY:
// CHECK-NEXT: const Mid: i32 = -2;
// CHECK-EMPTY:
// CHECK-NEXT: const High: i32 = 7;
// CHECK-EMPTY:
// CHECK-NEXT: const Off: u32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: const On: u32 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: static mut favorite: u32 = Blue;
// CHECK-EMPTY:
// CHECK-NEXT: static mut levels: [i32; 3] = [Low, Mid, High];
// CHECK-EMPTY:
// CHECK-NEXT: fn next(color: u32) -> u32 {
// CHECK-NEXT:     if color == Red {
// CHECK-NEXT:         return Green;
// CHECK-NEXT:     }
// CHECK-NEXT:     if color == Green {
// CHECK-NEXT:         return Blue;
// CHECK-NEXT:     }
// CHECK-NEXT:     Red
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn flip(value: u32) -> u32 {
// CHECK-NEXT:     if value == On {
// CHECK-NEXT:         return Off;
// CHECK-NEXT:     }
// CHECK-NEXT:     On
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut lamp: Lamp = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: Lamp = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].state = On;
// CHECK-NEXT:         [[T_0]].color = Green;
// CHECK-NEXT:         [[T_0]].size = 250u8;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut color: u32 = Red;
// CHECK-NEXT:     let mut sum: i32 = 0;
// CHECK-NEXT:     for i in 0i32..4i32 {
// CHECK-NEXT:         color = next(color);
// CHECK-NEXT:         sum = (sum as u32).wrapping_add(color) as i32;
// CHECK-NEXT:     }
// CHECK-NEXT:     lamp.state = flip(lamp.state);
// CHECK-NEXT:     lamp.color = next(lamp.color);
// CHECK-NEXT:     let mut size: u8 = lamp.size;
// CHECK-NEXT:     size = (((size as i32) + 3) as u8) as u8;
// CHECK-NEXT:     println!("{} {} {} {}", sum, lamp.state, lamp.color, size as i32);
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         unsafe { favorite },
// CHECK-NEXT:         unsafe { levels[0] },
// CHECK-NEXT:         unsafe { levels[1] },
// CHECK-NEXT:         unsafe { levels[2] }
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%zu %zu %zu\n".as_ptr(),
// CHECK-NEXT:             core::mem::size_of::<u32>() as u64,
// CHECK-NEXT:             core::mem::size_of::<u8>() as u64,
// CHECK-NEXT:             core::mem::size_of::<Lamp>() as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe { (levels[0] as u32).wrapping_add(favorite) as i32 }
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
