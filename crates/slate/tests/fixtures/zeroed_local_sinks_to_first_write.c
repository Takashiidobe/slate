#include <stdio.h>

static unsigned table[8];

static int insert(unsigned value) {
  unsigned h;
  if (value == 0) return -1;
  h = value % 8;
  while (table[h] != 0) {
    if (table[h] == value) return 0;
    h++;
    if (h >= 8) h = 0;
  }
  table[h] = value;
  return 1;
}

static int per_iteration(const int *values, int n) {
  int total = 0;
  int doubled;
  for (int i = 0; i < n; i++) {
    doubled = values[i] * 2;
    if (doubled > 6) doubled -= 1;
    total += doubled;
  }
  return total;
}

static int position(const int *values, int n, int target) {
  const int *p;
  for (p = values; p < values + n - 1 && *p != target; p++);
  return (int)(p - values);
}

static int kept(const int *values, int n, int pick) {
  int running;
  int chosen;
  int *escaped[2];
  int slot;
  running = 0;
  for (int i = 0; i < n; i++) running = running + values[i];
  if (pick) chosen = running; else chosen = -running;
  for (int i = 0; i < 2; i++) {
    if (i == 1) *escaped[0] += 100;
    slot = values[i];
    escaped[i] = &slot;
  }
  return chosen + slot;
}

int main(void) {
  static const int values[] = {1, 2, 3, 4, 5};
  int inserted = 0;
  for (unsigned v = 0; v < 6; v++) inserted += insert(v * 3 + 1);
  inserted += insert(4);
  printf("%d %d %d %d %d\n", inserted, per_iteration(values, 5), kept(values, 5, 1),
         kept(values, 5, 0), position(values, 5, 4));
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
// CHECK-NEXT: static mut table: __SlateAlign16<[u32; 8]> = __SlateAlign16(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn insert(value: u32) -> i32 {
// CHECK-NEXT:     if value == 0 {
// CHECK-NEXT:         return -1;
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut h: u32 = value % 8;
// CHECK-NEXT:     while (unsafe { table.0[h as usize] }) != 0 {
// CHECK-NEXT:         if (unsafe { table.0[h as usize] }) == value {
// CHECK-NEXT:             return 0;
// CHECK-NEXT:         }
// CHECK-NEXT:         h = h.wrapping_add(1);
// CHECK-NEXT:         if h >= 8 {
// CHECK-NEXT:             h = 0;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         table.0[h as usize] = value;
// CHECK-NEXT:     }
// CHECK-NEXT:     1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn per_iteration(values__0: &[i32]) -> i32 {
// CHECK-NEXT:     let n: i32 = values__0.len() as i32;
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let mut doubled: i32 = values__0[i as usize] * 2;
// CHECK-NEXT:         if doubled > 6 {
// CHECK-NEXT:             doubled -= 1;
// CHECK-NEXT:         }
// CHECK-NEXT:         total += doubled;
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn position(values__0: &[i32], target: i32) -> i32 {
// CHECK-NEXT:     let n: i32 = values__0.len() as i32;
// CHECK-NEXT:     let mut p: *const i32 = values__0.as_ptr();
// CHECK-NEXT:     while p < unsafe { values__0.as_ptr().offset(n as isize).sub(1) }
// CHECK-NEXT:         && (unsafe { *p }) != target {
// CHECK-NEXT:         p = unsafe { p.add(1) };
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { (p.offset_from(values__0.as_ptr() as *const i32) as i64) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn kept(values__0: &[i32], pick: i32) -> i32 {
// CHECK-NEXT:     let n: i32 = values__0.len() as i32;
// CHECK-NEXT:     let mut chosen: i32 = 0;
// CHECK-NEXT:     let mut escaped: __SlateAlign16<[*mut i32; 2]> = __SlateAlign16([0 as *mut i32; 2]);
// CHECK-NEXT:     let mut slot: i32 = 0;
// CHECK-NEXT:     let mut running: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         running = running + values__0[i as usize];
// CHECK-NEXT:     }
// CHECK-NEXT:     if pick != 0 {
// CHECK-NEXT:         chosen = running;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         chosen = -running;
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0i32..2i32 {
// CHECK-NEXT:         if i == 1 {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 *escaped.0[0] += 100;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:         slot = values__0[i as usize];
// CHECK-NEXT:         escaped.0[i as usize] = core::ptr::addr_of_mut!(slot);
// CHECK-NEXT:     }
// CHECK-NEXT:     chosen + slot
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut inserted: i32 = 0;
// CHECK-NEXT:     for v in 0u32..6u32 {
// CHECK-NEXT:         inserted += insert(v.wrapping_mul(3).wrapping_add(1));
// CHECK-NEXT:     }
// CHECK-NEXT:     inserted += insert(4u32);
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {} {}",
// CHECK-NEXT:         inserted,
// CHECK-NEXT:         per_iteration(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::slice::from_raw_parts(
// CHECK-NEXT:                     core::ptr::addr_of!(values.0) as *const i32,
// CHECK-NEXT:                     5 as usize,
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         ),
// CHECK-NEXT:         kept(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::slice::from_raw_parts(
// CHECK-NEXT:                     core::ptr::addr_of!(values.0) as *const i32,
// CHECK-NEXT:                     5 as usize,
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:             1i32,
// CHECK-NEXT:         ),
// CHECK-NEXT:         kept(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::slice::from_raw_parts(
// CHECK-NEXT:                     core::ptr::addr_of!(values.0) as *const i32,
// CHECK-NEXT:                     5 as usize,
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:             0i32,
// CHECK-NEXT:         ),
// CHECK-NEXT:         position(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::slice::from_raw_parts(
// CHECK-NEXT:                     core::ptr::addr_of!(values.0) as *const i32,
// CHECK-NEXT:                     5 as usize,
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:             4i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     );
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static values: __SlateAlign16<[i32; 5]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32, 5i32]);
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
