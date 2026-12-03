#include <stdio.h>

#define FIRST(array) ((array)[0])
#define LAST(count)  ((count) - 1)

static int direct(int n) {
  int values[n];
  for (int i = 0; i < n; i++) {
    values[i] = i * 3;
  }
  values[0] = 7;
  values[1] += values[2];
  values[2]++;
  values[n - 1] = values[0] + values[1];
  return values[n - 1] * 10 + values[2] + (int)(sizeof(values) / sizeof(values[0]));
}

static double floating(int n) {
  double samples[n + 1];
  float  weights[n];
  for (int i = 0; i < n; i++) {
    samples[i] = i + 0.5;
    weights[i] = 2;
  }
  samples[n] = 0;
  for (int i = 0; i < n; i++) {
    samples[n] += samples[i] * weights[i];
  }
  return samples[n];
}

static int bytes(unsigned char count) {
  unsigned char seen[count];
  for (unsigned char i = 0; i < count; i++) {
    seen[i] = (unsigned char)(250 + i);
  }
  return seen[count - 1];
}

static int jumps(int n) {
  int round = 0;
  int total = 0;
again:;
  int values[n + round];
  values[round] = round + 1;
  total += values[round];
  if (++round < 3) {
    goto again;
  }
  return total;
}

static int decayed(int n) {
  int  values[n];
  int *cursor = values;
  for (int i = 0; i < n; i++) {
    *cursor++ = i;
  }
  return values[n - 1];
}

static int element_address(int n) {
  int values[n];
  values[0]   = 1;
  int *second = &values[1];
  *second     = 5;
  values[0] += 1;
  return *second + values[0];
}

static int macro_index(int n) {
  int values[n];
  values[0]       = 4;
  values[LAST(n)] = 5;
  return values[0] + values[LAST(n)];
}

static int nested_read(int n) {
  int values[n];
  values[0] = 1;
  values[1] = 6;
  return values[values[0]];
}

static int nested_write(int n) {
  int values[n];
  values[0]         = 1;
  values[values[0]] = 3;
  values[values[0]] += 4;
  return values[1];
}

static int through_macro(int n) {
  int values[n];
  FIRST(values) = 4;
  values[1]     = 5;
  return FIRST(values) + values[1];
}

static int volatile_elements(int n) {
  volatile int values[n];
  values[0] = 6;
  return values[0];
}

static int pointers(int n) {
  int  target = 8;
  int *slots[n];
  slots[0] = &target;
  return *slots[0];
}

static int grid(int n) {
  int cells[n][n];
  cells[1][1] = 9;
  return cells[1][1];
}

int main(void) {
  printf("%d\n", direct(5));
  printf("%.2f\n", floating(4));
  printf("%d\n", bytes(10));
  printf("%d\n", jumps(2));
  printf("%d\n", decayed(4));
  printf("%d\n", element_address(3));
  printf("%d\n", macro_index(2));
  printf("%d\n", nested_read(2));
  printf("%d\n", nested_write(2));
  printf("%d\n", through_macro(2));
  printf("%d\n", volatile_elements(1));
  printf("%d\n", pointers(1));
  printf("%d\n", grid(2));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! FIRST {
// CHECK-NEXT:     ($array:expr) => {
// CHECK-NEXT:         unsafe { *(core::ptr::addr_of_mut!($array) as *mut i32).add(0) }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! LAST {
// CHECK-NEXT:     ($count:expr) => {
// CHECK-NEXT:         ($count) - 1
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn direct(n: i32) -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: u64 = n as u64;
// CHECK-NEXT:     let mut values: Vec<i32> = vec![0; [[V_0]] as usize];
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         values[i as usize] = i * 3;
// CHECK-NEXT:     }
// CHECK-NEXT:     values[0] = 7;
// CHECK-NEXT:     values[1] += values[2];
// CHECK-NEXT:     values[2] += 1;
// CHECK-NEXT:     values[(n - 1) as usize] = values[0] + values[1];
// CHECK-NEXT:     values[(n - 1) as usize] * 10 + values[2]
// CHECK-NEXT:         + (([[V_0]].wrapping_mul(4) / (core::mem::size_of::<i32>() as u64)) as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn floating(n: i32) -> f64 {
// CHECK-NEXT:     let [[V_0]]: u64 = (n + 1) as u64;
// CHECK-NEXT:     let mut samples: Vec<f64> = vec![0.0; [[V_0]] as usize];
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: u64 = n as u64;
// CHECK-NEXT:     let mut weights: Vec<f32> = vec![0.0; [[V_1]] as usize];
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         samples[i as usize] = (i as f64) + 0.5f64;
// CHECK-NEXT:         weights[i as usize] = 2i32 as f32;
// CHECK-NEXT:     }
// CHECK-NEXT:     samples[n as usize] = 0i32 as f64;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         samples[n as usize] += samples[i as usize] * (weights[i as usize] as f64);
// CHECK-NEXT:     }
// CHECK-NEXT:     samples[n as usize]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bytes(count: u8) -> i32 {
// CHECK-NEXT:     let [[V_0]]: u64 = count as u64;
// CHECK-NEXT:     let mut seen: Vec<u8> = vec![0; [[V_0]] as usize];
// CHECK-NEXT:     let mut i: u8 = 0;
// CHECK-NEXT:     while (i as i32) < (count as i32) {
// CHECK-NEXT:         seen[(i as i32) as usize] = (250 + (i as i32)) as u8;
// CHECK-NEXT:         i = ((i as i32) + 1) as u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     seen[((count as i32) - 1) as usize] as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn jumps(n: i32) -> i32 {
// CHECK-NEXT:     let mut round: i32 = 0;
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     let mut __slate_vla_1: Vec<i32> = Vec::new();
// CHECK-NEXT:     loop {
// CHECK-NEXT:         let mut [[V_2:__v[0-9]+]]: u64 = (n + round) as u64;
// CHECK-NEXT:         __slate_vla_1 = vec![0; [[V_2]] as usize];
// CHECK-NEXT:         __slate_vla_1[round as usize] = round + 1;
// CHECK-NEXT:         total += __slate_vla_1[round as usize];
// CHECK-NEXT:         let mut [[V_0]]: i32 = round + 1;
// CHECK-NEXT:         round = [[V_0]];
// CHECK-NEXT:         if !([[V_0]] < 3) {
// CHECK-NEXT:             break;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn decayed(n: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: u64 = n as u64;
// CHECK-NEXT:     let mut values: Vec<i32> = vec![0; [[V_0]] as usize];
// CHECK-NEXT:     let mut cursor: *mut i32 = (values.as_mut_ptr() as *mut [i32; 0]) as *mut i32;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let [[V_1]]: *mut i32 = cursor;
// CHECK-NEXT:         cursor = unsafe { [[V_1]].add(1) };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *[[V_1]] = i;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).offset((n - 1) as isize)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn element_address(n: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: u64 = n as u64;
// CHECK-NEXT:     let mut values: Vec<i32> = vec![0; [[V_0]] as usize];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).add(0) = 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     let second: *mut i32 = unsafe {
// CHECK-NEXT:         ((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).add(1)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *second = 5;
// CHECK-NEXT:         *((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).add(0) += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { *second + *((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).add(0) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn macro_index(n: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: u64 = n as u64;
// CHECK-NEXT:     let mut values: Vec<i32> = vec![0; [[V_0]] as usize];
// CHECK-NEXT:     values[0] = 4;
// CHECK-NEXT:     values[LAST!(n) as usize] = 5;
// CHECK-NEXT:     values[0] + values[LAST!(n) as usize]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nested_read(n: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: u64 = n as u64;
// CHECK-NEXT:     let mut values: Vec<i32> = vec![0; [[V_0]] as usize];
// CHECK-NEXT:     values[0] = 1;
// CHECK-NEXT:     values[1] = 6;
// CHECK-NEXT:     values[values[0] as usize]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nested_write(n: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: u64 = n as u64;
// CHECK-NEXT:     let mut values: Vec<i32> = vec![0; [[V_0]] as usize];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).add(0) = 1;
// CHECK-NEXT:         *((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32)
// CHECK-NEXT:             .offset(
// CHECK-NEXT:                 *((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).add(0) as isize,
// CHECK-NEXT:             ) = 3;
// CHECK-NEXT:         *((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32)
// CHECK-NEXT:             .offset(
// CHECK-NEXT:                 *((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).add(0) as isize,
// CHECK-NEXT:             ) += 4;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { *((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).add(1) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn through_macro(n: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: u64 = n as u64;
// CHECK-NEXT:     let mut values: Vec<i32> = vec![0; [[V_0]] as usize];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).add(0) = 4;
// CHECK-NEXT:         *((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).add(1) = 5;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         FIRST!(*(values.as_mut_ptr() as *mut [i32; 0]))
// CHECK-NEXT:             + *((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).add(1)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn volatile_elements(n: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: u64 = n as u64;
// CHECK-NEXT:     let mut values: Vec<i32> = vec![0; [[V_0]] as usize];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(
// CHECK-NEXT:             ((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).add(0),
// CHECK-NEXT:             6i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(
// CHECK-NEXT:             ((values.as_mut_ptr() as *mut [i32; 0]) as *mut i32).add(0),
// CHECK-NEXT:         )
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pointers(n: i32) -> i32 {
// CHECK-NEXT:     let mut target: i32 = 8;
// CHECK-NEXT:     let [[V_0]]: u64 = n as u64;
// CHECK-NEXT:     let mut slots: Vec<*mut i32> = {
// CHECK-NEXT:         let mut __slate_vla: Vec<*mut i32> = Vec::with_capacity([[V_0]] as usize);
// CHECK-NEXT:         unsafe { __slate_vla.as_mut_ptr().write_bytes(0u8, [[V_0]] as usize) };
// CHECK-NEXT:         __slate_vla
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *((slots.as_mut_ptr() as *mut [*mut i32; 0]) as *mut *mut i32).add(0) = core::ptr::addr_of_mut!(target);
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { *(*((slots.as_mut_ptr() as *mut [*mut i32; 0]) as *mut *mut i32).add(0)) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn grid(n: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: u64 = n as u64;
// CHECK-NEXT:     let [[V_1]]: u64 = n as u64;
// CHECK-NEXT:     let mut cells: Vec<i32> = {
// CHECK-NEXT:         let mut __slate_vla: Vec<i32> = Vec::with_capacity(
// CHECK-NEXT:             ([[V_0]] as usize) * ([[V_1]] as usize),
// CHECK-NEXT:         );
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             __slate_vla.as_mut_ptr().write_bytes(0u8, ([[V_0]] as usize) * ([[V_1]] as usize))
// CHECK-NEXT:         };
// CHECK-NEXT:         __slate_vla
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *(((cells.as_mut_ptr() as *mut {{\[\[}}i32; 0]; 0]) as *mut [i32; 0])
// CHECK-NEXT:                 .byte_offset(
// CHECK-NEXT:                     1 * ((([[V_1]] as usize) * core::mem::size_of::<i32>()) as isize),
// CHECK-NEXT:                 ) as *mut i32)
// CHECK-NEXT:             .add(1) = 9;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *(((cells.as_mut_ptr() as *mut {{\[\[}}i32; 0]; 0]) as *mut [i32; 0])
// CHECK-NEXT:                 .byte_offset(
// CHECK-NEXT:                     1 * ((([[V_1]] as usize) * core::mem::size_of::<i32>()) as isize),
// CHECK-NEXT:                 ) as *mut i32)
// CHECK-NEXT:             .add(1)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("{}", direct(5i32));
// CHECK-NEXT:     unsafe { slate_support::printf(c"%.2f\n".as_ptr(), floating(4i32)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("{}", bytes(10u8));
// CHECK-NEXT:     println!("{}", jumps(2i32));
// CHECK-NEXT:     println!("{}", decayed(4i32));
// CHECK-NEXT:     println!("{}", element_address(3i32));
// CHECK-NEXT:     println!("{}", macro_index(2i32));
// CHECK-NEXT:     println!("{}", nested_read(2i32));
// CHECK-NEXT:     println!("{}", nested_write(2i32));
// CHECK-NEXT:     println!("{}", through_macro(2i32));
// CHECK-NEXT:     println!("{}", volatile_elements(1i32));
// CHECK-NEXT:     println!("{}", pointers(1i32));
// CHECK-NEXT:     println!("{}", grid(2i32));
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
