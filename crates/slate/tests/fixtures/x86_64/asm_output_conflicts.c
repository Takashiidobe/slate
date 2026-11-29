#include <stdio.h>

struct pair {
  unsigned first;
  unsigned second;
};

static unsigned global;

static unsigned distinct_local(unsigned *staged) {
  unsigned later = 0;
  _Bool flag = 0;
  __asm__("movb $1, %0; movl $2, %1" : "=&q"(flag), "=r"(later));
  *staged = flag;
  return later;
}

static unsigned field_then_local(void) {
  struct pair pair = {0, 0};
  unsigned later = 0;
  __asm__("movl $5, %0; movl $6, %1" : "=&r"(pair.second), "=r"(later));
  return pair.first * 100 + pair.second * 10 + later;
}

static unsigned global_then_local(void) {
  unsigned later = 0;
  __asm__("movl $7, %0; movl $8, %1" : "=&r"(global), "=r"(later));
  return global * 10 + later;
}

static unsigned staged_then_flag(void) {
  struct pair pair = {0, 0};
  unsigned char carry = 0;
  __asm__("movl $9, %0; stc" : "=r"(pair.first), "=@ccc"(carry));
  return pair.first * 10 + carry;
}

static unsigned repeated_destination(void) {
  unsigned value = 0;
  __asm__("movl $3, %0; movl $4, %1" : "=b"(value), "=r"(value));
  return value;
}

static unsigned repeated_after_staged(unsigned long wide) {
  unsigned value = 0;
  __asm__("movl $3, %0; movl $4, %1" : "=b"(value), "=r"(value) : "b"(wide));
  return value;
}

static unsigned union_member_twice(void) {
  union {
    unsigned word;
    unsigned char bytes[4];
  } value = {0};
  unsigned later = 0;
  __asm__("movl $11, %0; movl $12, %1; movl $13, %2"
          : "=&r"(value.word), "=&r"(later), "=r"(value.word));
  return value.word * 100 + later;
}

static unsigned index_uses_later(unsigned *cells) {
  unsigned index = 0;
  __asm__("movl $7, %0; movl $1, %1" : "=&r"(cells[index]), "=r"(index));
  return index;
}

static unsigned pointer_then_local(unsigned *target) {
  unsigned later = 0;
  __asm__("movl $14, %0; movl $15, %1" : "=&r"(*target), "=r"(later));
  return later;
}

static unsigned pointer_alias(void) {
  unsigned value = 0;
  unsigned *alias = &value;
  __asm__("movl $16, %0; movl $17, %1" : "=&r"(*alias), "=r"(value));
  return value;
}

static unsigned volatile_then_local(void) {
  volatile unsigned first = 0;
  unsigned later = 0;
  __asm__("movl $18, %0; movl $19, %1" : "=&r"(first), "=r"(later));
  return first * 100 + later;
}

int main(void) {
  unsigned staged = 0;
  unsigned cells[2] = {0, 0};
  unsigned target = 0;
  unsigned distinct = distinct_local(&staged);
  unsigned index = index_uses_later(cells);
  unsigned pointed = pointer_then_local(&target);
  printf("%u %u %u %u %u\n", distinct, staged, field_then_local(),
         global_then_local(), staged_then_flag());
  printf("%u %u %u\n", repeated_destination(), repeated_after_staged(1),
         union_member_twice());
  printf("%u %u %u %u %u\n", index, cells[0], cells[1], pointed, target);
  printf("%u %u\n", pointer_alias(), volatile_then_local());
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct pair {
// CHECK-NEXT:     first: u32,
// CHECK-NEXT:     second: u32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union __SlateRecord_asm_output_conflicts_c_51 {
// CHECK-NEXT:     word: u32,
// CHECK-NEXT:     bytes: [u8; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut global: u32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn distinct_local(staged: &mut u32) -> u32 {
// CHECK-NEXT:     let mut later: u32 = 0;
// CHECK-NEXT:     let mut flag: bool = false;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movb $1, {0:l}; movl $2, {1:e}",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 lateout(reg) later,
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         flag = ([[T_0]] as u8) != 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     *staged = flag as u32;
// CHECK-NEXT:     later
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn field_then_local() -> u32 {
// CHECK-NEXT:     let mut pair: pair = pair { first: 0, second: 0 };
// CHECK-NEXT:     let mut later: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $5, {0:e}; movl $6, {1:e}",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 lateout(reg) later,
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         pair.second = [[T_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     pair.first
// CHECK-NEXT:         .wrapping_mul(100)
// CHECK-NEXT:         .wrapping_add(pair.second.wrapping_mul(10))
// CHECK-NEXT:         .wrapping_add(later)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn global_then_local() -> u32 {
// CHECK-NEXT:     let mut later: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $7, {0:e}; movl $8, {1:e}",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 lateout(reg) later,
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             global = [[T_0]];
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { global.wrapping_mul(10).wrapping_add(later) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn staged_then_flag() -> u32 {
// CHECK-NEXT:     let mut pair: pair = pair { first: 0, second: 0 };
// CHECK-NEXT:     let mut carry: u8 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $9, {0:e}; stc\nsetc {1}",
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 lateout(reg_byte) carry,
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         pair.first = [[T_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     pair.first.wrapping_mul(10).wrapping_add((carry as i32) as u32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn repeated_destination() -> u32 {
// CHECK-NEXT:     let mut value: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "xchg %rbx, {0:r}\nmovl $3, %ebx; movl $4, {1:e}\nxchg %rbx, {0:r}",
// CHECK-NEXT:                 out(reg) value,
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         value = [[T_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn repeated_after_staged(wide: u64) -> u32 {
// CHECK-NEXT:     let mut value: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u64;
// CHECK-NEXT:         let [[T_1:__t[0-9]+]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "xchg %rbx, {0:r}\nmovl $3, %ebx; movl $4, {1:e}\nxchg %rbx, {0:r}",
// CHECK-NEXT:                 inout(reg) wide as u64 => [[T_0]],
// CHECK-NEXT:                 lateout(reg) [[T_1]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         value = [[T_0]] as u32;
// CHECK-NEXT:         value = [[T_1]];
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn union_member_twice() -> u32 {
// CHECK-NEXT:     let mut value: __SlateRecord_asm_output_conflicts_c_51 = __SlateRecord_asm_output_conflicts_c_51 {
// CHECK-NEXT:         word: 0,
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut later: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $11, {0:e}; movl $12, {1:e}; movl $13, {2:e}",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 out(reg) later,
// CHECK-NEXT:                 lateout(reg) [[T_1]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         value.word = [[T_0]];
// CHECK-NEXT:         value.word = [[T_1]];
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { value.word.wrapping_mul(100).wrapping_add(later) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn index_uses_later(cells: &mut [u32]) -> u32 {
// CHECK-NEXT:     let mut index: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $7, {0:e}; movl $1, {1:e}",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 lateout(reg) [[T_1]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         cells[index as usize] = [[T_0]];
// CHECK-NEXT:         index = [[T_1]];
// CHECK-NEXT:     }
// CHECK-NEXT:     index
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pointer_then_local(target: &mut u32) -> u32 {
// CHECK-NEXT:     let mut later: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $14, {0:e}; movl $15, {1:e}",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 lateout(reg) [[T_1]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         *target = [[T_0]];
// CHECK-NEXT:         later = [[T_1]];
// CHECK-NEXT:     }
// CHECK-NEXT:     later
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pointer_alias() -> u32 {
// CHECK-NEXT:     let mut value: u32 = 0;
// CHECK-NEXT:     let alias: *mut u32 = core::ptr::addr_of_mut!(value);
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $16, {0:e}; movl $17, {1:e}",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 lateout(reg) [[T_1]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             *alias = [[T_0]];
// CHECK-NEXT:         }
// CHECK-NEXT:         value = [[T_1]];
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn volatile_then_local() -> u32 {
// CHECK-NEXT:     let mut first: u32 = 0;
// CHECK-NEXT:     let mut later: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $18, {0:e}; movl $19, {1:e}",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 lateout(reg) [[T_1]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         unsafe { core::ptr::write_volatile(core::ptr::addr_of_mut!(first), [[T_0]]) };
// CHECK-NEXT:         later = [[T_1]];
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(first))
// CHECK-NEXT:             .wrapping_mul(100)
// CHECK-NEXT:             .wrapping_add(later)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut staged: u32 = 0;
// CHECK-NEXT:     let mut cells: [u32; 2] = [0, 0];
// CHECK-NEXT:     let mut target: u32 = 0;
// CHECK-NEXT:     let distinct: u32 = distinct_local(&mut staged);
// CHECK-NEXT:     let index: u32 = index_uses_later(cells.as_mut_slice());
// CHECK-NEXT:     let pointed: u32 = pointer_then_local(&mut target);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %u %u %u %u\n".as_ptr(),
// CHECK-NEXT:             distinct,
// CHECK-NEXT:             staged,
// CHECK-NEXT:             field_then_local(),
// CHECK-NEXT:             global_then_local(),
// CHECK-NEXT:             staged_then_flag(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %u %u\n".as_ptr(),
// CHECK-NEXT:             repeated_destination(),
// CHECK-NEXT:             repeated_after_staged(1u64),
// CHECK-NEXT:             union_member_twice(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %u %u %u %u\n".as_ptr(),
// CHECK-NEXT:             index,
// CHECK-NEXT:             cells[0],
// CHECK-NEXT:             cells[1],
// CHECK-NEXT:             pointed,
// CHECK-NEXT:             target,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %u\n".as_ptr(),
// CHECK-NEXT:             pointer_alias(),
// CHECK-NEXT:             volatile_then_local(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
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
