#include <stdio.h>

static int run(const unsigned char *pc, int n) {
  static void *table[] = {&&done, &&save, &&search};
  unsigned idx = 0, acc = 0;
  goto *table[*pc++];
save:
  idx = 2 * *pc++;
  acc += idx;
  goto *table[*pc++];
search: {
  unsigned lo = 0, hi = 8, idx;
  while (lo < hi) {
    idx = (lo + hi) / 2;
    if (idx < (unsigned)n)
      lo = idx + 1;
    else
      hi = idx;
  }
  acc += lo * 100;
}
  goto *table[*pc++];
done:
  return (int)(acc + idx * 10000);
}

int main(void) {
  unsigned char p[] = {1, 3, 2, 1, 4, 0};
  printf("%d %d\n", run(p, 2), run(p, 5));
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
// CHECK-NEXT: fn run(mut pc: *const u8, n: i32) -> i32 {
// CHECK-NEXT:     let mut idx: u32 = 0;
// CHECK-NEXT:     let mut acc: u32 = 0;
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:     pc = unsafe { [[V_0]].add(1) };
// CHECK-NEXT:     let mut hi: u32 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut lo: u32 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut __slate_state: usize = 8usize;
// CHECK-NEXT:     '[[JOIN_0:__join_[0-9]+]]: {
// CHECK-NEXT:         match unsafe { table.0[(*[[V_0]] as i32) as usize] as usize } {
// CHECK-NEXT:             4 => {
// CHECK-NEXT:                 __slate_state = 7;
// CHECK-NEXT:             }
// CHECK-NEXT:             5 => {
// CHECK-NEXT:                 __slate_state = 6;
// CHECK-NEXT:             }
// CHECK-NEXT:             6 => {
// CHECK-NEXT:                 break '[[JOIN_0]];
// CHECK-NEXT:             }
// CHECK-NEXT:             _ => {
// CHECK-NEXT:                 unreachable!();
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:         loop {
// CHECK-NEXT:             match __slate_state {
// CHECK-NEXT:                 6 => {
// CHECK-NEXT:                     lo = 0;
// CHECK-NEXT:                     hi = 8;
// CHECK-NEXT:                     while lo < hi {
// CHECK-NEXT:                         let idx__1: u32 = lo.wrapping_add(hi) / 2;
// CHECK-NEXT:                         if idx__1 < (n as u32) {
// CHECK-NEXT:                             lo = idx__1.wrapping_add(1);
// CHECK-NEXT:                         } else {
// CHECK-NEXT:                             hi = idx__1;
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                     acc = acc.wrapping_add(lo.wrapping_mul(100));
// CHECK-NEXT:                     let [[V_1:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                     pc = unsafe { [[V_1]].add(1) };
// CHECK-NEXT:                     match unsafe { table.0[(*[[V_1]] as i32) as usize] as usize } {
// CHECK-NEXT:                         4 => {
// CHECK-NEXT:                             __slate_state = 7;
// CHECK-NEXT:                         }
// CHECK-NEXT:                         5 => {
// CHECK-NEXT:                             __slate_state = 6;
// CHECK-NEXT:                         }
// CHECK-NEXT:                         6 => {
// CHECK-NEXT:                             break;
// CHECK-NEXT:                         }
// CHECK-NEXT:                         _ => {
// CHECK-NEXT:                             unreachable!();
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:                 _ => {
// CHECK-NEXT:                     let [[V_2:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                     pc = unsafe { [[V_2]].add(1) };
// CHECK-NEXT:                     idx = (2 * unsafe { *[[V_2]] as i32 }) as u32;
// CHECK-NEXT:                     acc = acc.wrapping_add(idx);
// CHECK-NEXT:                     let [[V_3:__v[0-9]+]]: *const u8 = pc;
// CHECK-NEXT:                     pc = unsafe { [[V_3]].add(1) };
// CHECK-NEXT:                     match unsafe { table.0[(*[[V_3]] as i32) as usize] as usize } {
// CHECK-NEXT:                         4 => {
// CHECK-NEXT:                             __slate_state = 7;
// CHECK-NEXT:                         }
// CHECK-NEXT:                         5 => {
// CHECK-NEXT:                             __slate_state = 6;
// CHECK-NEXT:                         }
// CHECK-NEXT:                         6 => {
// CHECK-NEXT:                             break;
// CHECK-NEXT:                         }
// CHECK-NEXT:                         _ => {
// CHECK-NEXT:                             unreachable!();
// CHECK-NEXT:                         }
// CHECK-NEXT:                     }
// CHECK-NEXT:                 }
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     acc.wrapping_add(idx.wrapping_mul(10000)) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut table: __SlateAlign16<[*mut (); 3]> = __SlateAlign16(
// CHECK-NEXT:     [6usize as *mut (), 4usize as *mut (), 5usize as *mut ()],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut p: [u8; 6] = [1, 3, 2, 1, 4, 0];
// CHECK-NEXT:     let __slate_printf_arg0 = run(p.as_mut_ptr() as *const u8, 2i32);
// CHECK-NEXT:     let __slate_printf_arg1 = run(p.as_mut_ptr() as *const u8, 5i32);
// CHECK-NEXT:     println!("{} {}", __slate_printf_arg0, __slate_printf_arg1);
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
