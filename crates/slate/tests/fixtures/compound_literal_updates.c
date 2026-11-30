#include <stdio.h>

struct counter {
  int           hits;
  unsigned char low : 3;
};

static int calls;
static int cells[4][3];

static int next(void) { return ++calls; }

static int (*next_row(void))[3] {
  calls++;
  return cells;
}

static void *next_cells(void) {
  calls++;
  return cells;
}

static void discarded(void) {
  (int){next()} += 2;
  (char){next()} += 2;
  (_Bool){next()} += 2;
  (int (*)[3]){next_row()} += 1;
  (int (*)[3]){next_row()}++;
  (struct counter){next(), 1}.low += 3;
  (int[]){next(), 4}[1] += 3;
  printf("discarded %d\n", calls);
}

static void variable(int n) {
  (int (*)[n]){next_cells()} += 1;
  --(int (*)[n]){next_cells()};
  printf("variable %d\n", calls);
}

static void results(void) {
  int   added  = (int){next()} += 10;
  int   old    = (int){next()}++;
  char  narrow = (char){next()} += 1;
  int   field  = (struct counter){next(), 2}.low += 3;
  int   hits   = ++(struct counter){.hits = next()}.hits;
  int (*row)[3] = (int (*)[3]){next_row()} += 1;
  printf("results %d %d %d %d %d %d %d\n", added, old, narrow, field, hits, (int)(row - cells), calls);
}

static int loop(int rounds) {
  int total = 0;
  for (int i = 0; i < rounds; i++) {
    total += (int){i} += 5;
    total += ++(int){next()};
  }
  return total;
}

int main(void) {
  discarded();
  variable(3);
  results();
  printf("loop %d\n", loop(4));
  printf("calls %d\n", calls);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct counter {
// CHECK-NEXT:     hits: i32,
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits0U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits0U0 {
// CHECK-NEXT:         #[bits(3)]
// CHECK-NEXT:         pub low: u8,
// CHECK-NEXT:         #[bits(5, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static mut cells: __SlateAlign16<{{\[\[}}i32; 3]; 4]> = __SlateAlign16(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn next() -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = (unsafe { calls }) + 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls = [[V_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn next_row() -> *mut [i32; 3] {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { core::ptr::addr_of_mut!(cells.0) as *mut [i32; 3] }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn next_cells() -> *mut () {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { core::ptr::addr_of_mut!(cells.0) as *mut () }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn discarded() {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: i32 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_1:__slate_compound_[0-9]+]]: i8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_2:__slate_compound_[0-9]+]]: bool = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_3:__slate_compound_[0-9]+]]: *mut [i32; 3] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_4:__slate_compound_[0-9]+]]: *mut [i32; 3] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_5:__slate_compound_[0-9]+]]: counter = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_6:__slate_compound_[0-9]+]]: [i32; 2] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let [[V_0]]: *mut i32 = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = next();
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_0]] += 2;
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: *mut i8 = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_1]] = next() as i8;
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_1]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_1]] = ((*[[V_1]] as i32) + 2) as i8;
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: *mut bool = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_2]] = next() != 0;
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_2]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_2]] = (*[[V_2]] as i32) + 2 != 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[V_3:__v[0-9]+]]: *mut *mut [i32; 3] = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_3]] = next_row();
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_3]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_3]] = (*[[V_3]]).add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[V_4:__v[0-9]+]]: *mut *mut [i32; 3] = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_4]] = next_row();
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_4]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_4]] = (*[[V_4]]).add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[V_5:__v[0-9]+]]: *mut counter = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_5]] = {
// CHECK-NEXT:                 let mut [[T_0:__t[0-9]+]]: counter = core::mem::zeroed();
// CHECK-NEXT:                 [[T_0]].hits = next();
// CHECK-NEXT:                 [[T_0]].__slate_bits_0.__set_low(1u8);
// CHECK-NEXT:                 [[T_0]]
// CHECK-NEXT:             };
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_5]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*[[V_5]]).__slate_bits_0
// CHECK-NEXT:             .__set_low((((*[[V_5]]).__slate_bits_0.__get_low() as i32) + 3) as u8)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_6:__v[0-9]+]]: *mut i32 = unsafe {
// CHECK-NEXT:         (*{
// CHECK-NEXT:                 [[SLATE_COMPOUND_6]] = [next(), 4i32];
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_6]])
// CHECK-NEXT:             })
// CHECK-NEXT:             .as_mut_ptr()
// CHECK-NEXT:             .add(1)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_6]] += 3;
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("discarded {}", unsafe { calls });
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn variable(n: i32) {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_7:__slate_compound_[0-9]+]]: *mut [i32; 0] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_2]]: *mut [i32; 0] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let [[V_0]]: u64 = n as u64;
// CHECK-NEXT:     let [[V_7:__v[0-9]+]]: *mut *mut [i32; 0] = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_7]] = next_cells() as *mut [i32; 0];
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_7]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_7]] = (*[[V_7]])
// CHECK-NEXT:             .byte_offset(1 * ((([[V_0]] as usize) * core::mem::size_of::<i32>()) as isize));
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[V_8:__v[0-9]+]]: u64 = n as u64;
// CHECK-NEXT:     let [[V_2]]: *mut *mut [i32; 0] = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_2]] = next_cells() as *mut [i32; 0];
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_2]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_2]] = (*[[V_2]])
// CHECK-NEXT:             .byte_offset(
// CHECK-NEXT:                 -1 * ((([[V_8]] as usize) * core::mem::size_of::<i32>()) as isize),
// CHECK-NEXT:             );
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("variable {}", unsafe { calls });
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn results() {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: i32 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_8:__slate_compound_[0-9]+]]: i32 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_3]]: i8 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_9:__slate_compound_[0-9]+]]: counter = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_6]]: counter = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_10:__slate_compound_[0-9]+]]: *mut [i32; 3] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let [[V_0]]: *mut i32 = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_0]] = next();
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_1]]: i32 = (unsafe { *[[V_0]] }) + 10;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_0]] = [[V_1]];
// CHECK-NEXT:     }
// CHECK-NEXT:     let added: i32 = [[V_1]];
// CHECK-NEXT:     let [[V_8]]: *mut i32 = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_8]] = next();
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_8]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_9:__v[0-9]+]]: i32 = unsafe { *[[V_8]] };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_8]] = [[V_9]] + 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     let old: i32 = [[V_9]];
// CHECK-NEXT:     let [[V_3]]: *mut i8 = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_3]] = next() as i8;
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_3]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_4]]: i8 = ((unsafe { *[[V_3]] as i32 }) + 1) as i8;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_3]] = [[V_4]];
// CHECK-NEXT:     }
// CHECK-NEXT:     let narrow: i8 = [[V_4]];
// CHECK-NEXT:     let [[V_10:__v[0-9]+]]: *mut counter = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_9]] = {
// CHECK-NEXT:                 let mut [[T_0]]: counter = core::mem::zeroed();
// CHECK-NEXT:                 [[T_0]].hits = next();
// CHECK-NEXT:                 [[T_0]].__slate_bits_0.__set_low(2u8);
// CHECK-NEXT:                 [[T_0]]
// CHECK-NEXT:             };
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_9]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_11:__v[0-9]+]]: u8 = ((unsafe { (*[[V_10]]).__slate_bits_0.__get_low() as i32 }) + 3) as u8;
// CHECK-NEXT:     unsafe { (*[[V_10]]).__slate_bits_0.__set_low([[V_11]]) };
// CHECK-NEXT:     let field: i32 = ((([[V_11]] as u8) & 7) as u8) as i32;
// CHECK-NEXT:     let [[V_6]]: *mut counter = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_6]] = {
// CHECK-NEXT:                 let mut [[T_1:__t[0-9]+]]: counter = core::mem::zeroed();
// CHECK-NEXT:                 [[T_1]].hits = next();
// CHECK-NEXT:                 [[T_1]]
// CHECK-NEXT:             };
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_6]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_12:__v[0-9]+]]: i32 = (unsafe { (*[[V_6]]).hits }) + 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*[[V_6]]).hits = [[V_12]];
// CHECK-NEXT:     }
// CHECK-NEXT:     let hits: i32 = [[V_12]];
// CHECK-NEXT:     let [[V_13:__v[0-9]+]]: *mut *mut [i32; 3] = unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(*{
// CHECK-NEXT:             [[SLATE_COMPOUND_10]] = next_row();
// CHECK-NEXT:             core::ptr::addr_of_mut!([[SLATE_COMPOUND_10]])
// CHECK-NEXT:         })
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_14:__v[0-9]+]]: *mut [i32; 3] = unsafe { (*[[V_13]]).add(1) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_13]] = [[V_14]];
// CHECK-NEXT:     }
// CHECK-NEXT:     let row: *mut [i32; 3] = [[V_14]];
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "results {} {} {} {} {} {} {}",
// CHECK-NEXT:         added,
// CHECK-NEXT:         old,
// CHECK-NEXT:         narrow as i32,
// CHECK-NEXT:         field,
// CHECK-NEXT:         hits,
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             (row
// CHECK-NEXT:                 .offset_from(
// CHECK-NEXT:                     (core::ptr::addr_of_mut!(cells.0) as *mut [i32; 3]) as *mut [i32; 3],
// CHECK-NEXT:                 ) as i64) as i32
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe { calls }
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn r#loop(rounds: i32) -> i32 {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0]]: i32 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_8]]: i32 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for i in 0..rounds {
// CHECK-NEXT:         let [[V_0]]: *mut i32 = unsafe {
// CHECK-NEXT:             core::ptr::addr_of_mut!(*{
// CHECK-NEXT:                 [[SLATE_COMPOUND_0]] = i;
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:             })
// CHECK-NEXT:         };
// CHECK-NEXT:         let [[V_1]]: i32 = (unsafe { *[[V_0]] }) + 5;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *[[V_0]] = [[V_1]];
// CHECK-NEXT:         }
// CHECK-NEXT:         total += [[V_1]];
// CHECK-NEXT:         let [[V_8]]: *mut i32 = unsafe {
// CHECK-NEXT:             core::ptr::addr_of_mut!(*{
// CHECK-NEXT:                 [[SLATE_COMPOUND_8]] = next();
// CHECK-NEXT:                 core::ptr::addr_of_mut!([[SLATE_COMPOUND_8]])
// CHECK-NEXT:             })
// CHECK-NEXT:         };
// CHECK-NEXT:         let [[V_9]]: i32 = (unsafe { *[[V_8]] }) + 1;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *[[V_8]] = [[V_9]];
// CHECK-NEXT:         }
// CHECK-NEXT:         total += [[V_9]];
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     discarded();
// CHECK-NEXT:     variable(3i32);
// CHECK-NEXT:     results();
// CHECK-NEXT:     println!("loop {}", r#loop(4i32));
// CHECK-NEXT:     println!("calls {}", unsafe { calls });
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
