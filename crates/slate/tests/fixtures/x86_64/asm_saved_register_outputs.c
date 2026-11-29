#include <stdio.h>

static unsigned merged_same_width(unsigned in) {
  unsigned out = 0;
  __asm__("addl $1, %%ebx" : "=b"(out) : "b"(in));
  return out;
}

static int merged_signed(int in) {
  int out = 0;
  __asm__("negl %%ebx" : "=b"(out) : "b"(in));
  return out;
}

static unsigned merged_narrow_local(unsigned long in) {
  unsigned out = 0;
  __asm__("addl $1, %%ebx" : "=b"(out) : "b"(in));
  return out;
}

static unsigned long merged_wide_local(unsigned in) {
  unsigned long out = 0;
  __asm__("movl %%ebx, %%ebx\n\taddq $1, %%rbx" : "=b"(out) : "b"(in));
  return out;
}

static unsigned merged_same_local(unsigned value) {
  __asm__("addl $3, %%ebx" : "=b"(value) : "b"(value));
  return value;
}

static long read_write(long value) {
  __asm__("addq $2, %0" : "+b"(value));
  return value;
}

static int *pointer(int *base) {
  int *out = 0;
  __asm__("leaq 4(%1), %0" : "=b"(out) : "r"(base));
  return out;
}

static unsigned char byte(unsigned char value) {
  __asm__("addb $1, %0" : "+b"(value));
  return value;
}

static unsigned rbx_then_other(void) {
  unsigned first = 0;
  unsigned second = 0;
  __asm__("movl $4, %0; movl $5, %1" : "=&b"(first), "=r"(second));
  return first * 10 + second;
}

static unsigned rbx_after_pointer(unsigned *target) {
  unsigned value = 0;
  __asm__("movl $6, %0; movl $7, %1" : "=&r"(*target), "=b"(value));
  return value;
}

static int rbp_write(void) {
  register int value __asm__("ebp");
  __asm__("movl $8, %0" : "=r"(value));
  return value;
}

static int rbp_read_write(int input) {
  register int value __asm__("ebp") = input;
  __asm__("addl $9, %0" : "+r"(value));
  return value;
}

static long rbx_and_rbp(long left, long right) {
  register long low __asm__("rbp") = left;
  __asm__("addq $1, %0; addq $2, %1" : "+r"(low), "+b"(right));
  return low * 100 + right;
}

int main(void) {
  int array[2] = {10, 20};
  unsigned target = 0;
  unsigned after = rbx_after_pointer(&target);
  printf("%u %d %u %lx %u\n", merged_same_width(1), merged_signed(5),
         merged_narrow_local(0x100000005ul), merged_wide_local(0xffffffffu),
         merged_same_local(4));
  printf("%ld %d %u\n", read_write(40), *pointer(array), byte(255));
  printf("%u %u %u\n", rbx_then_other(), after, target);
  printf("%d %d %ld\n", rbp_write(), rbp_read_write(1), rbx_and_rbp(3, 4));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: fn merged_same_width(r#in: u32) -> u32 {
// CHECK-NEXT:     let mut out: u32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "xchg %rbx, {0:r}\naddl $1, %ebx\nxchg %rbx, {0:r}",
// CHECK-NEXT:             inout(reg) r#in as u32 => out,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn merged_signed(r#in: i32) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "xchg %rbx, {0:r}\nnegl %ebx\nxchg %rbx, {0:r}",
// CHECK-NEXT:             inout(reg) r#in as u32 => out,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn merged_narrow_local(r#in: u64) -> u32 {
// CHECK-NEXT:     let mut out: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: u64;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "xchg %rbx, {0:r}\naddl $1, %ebx\nxchg %rbx, {0:r}",
// CHECK-NEXT:                 inout(reg) r#in as u64 => [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         out = [[T_0]] as u32;
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn merged_wide_local(r#in: u32) -> u64 {
// CHECK-NEXT:     let mut out: u64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "xchg %rbx, {0:r}\nmovl %ebx, %ebx\n\taddq $1, %rbx\nxchg %rbx, {0:r}",
// CHECK-NEXT:             inout(reg) (r#in as u32) as u64 => out,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn merged_same_local(mut value: u32) -> u32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "xchg %rbx, {0:r}\naddl $3, %ebx\nxchg %rbx, {0:r}",
// CHECK-NEXT:             inout(reg) value => value,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn read_write(mut value: i64) -> i64 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "xchg %rbx, {0:r}\naddq $2, %rbx\nxchg %rbx, {0:r}",
// CHECK-NEXT:             inout(reg) value => value,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pointer(base: *mut i32) -> *mut i32 {
// CHECK-NEXT:     let mut out: *mut i32 = core::ptr::null_mut::<i32>();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "xchg %rbx, {0:r}\nleaq 4({1:r}), %rbx\nxchg %rbx, {0:r}",
// CHECK-NEXT:             out(reg) out,
// CHECK-NEXT:             in(reg) base as u64,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn byte(mut value: u8) -> u8 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "xchg %rbx, {0:r}\naddb $1, %bl\nxchg %rbx, {0:r}",
// CHECK-NEXT:                 inout(reg) (value as u8) as u32 => [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         value = [[T_0]] as u8;
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn rbx_then_other() -> u32 {
// CHECK-NEXT:     let mut first: u32 = 0;
// CHECK-NEXT:     let mut second: u32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "xchg %rbx, {0:r}\nmovl $4, %ebx; movl $5, {1:e}\nxchg %rbx, {0:r}",
// CHECK-NEXT:             out(reg) first,
// CHECK-NEXT:             lateout(reg) second,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     first.wrapping_mul(10).wrapping_add(second)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn rbx_after_pointer(target: &mut u32) -> u32 {
// CHECK-NEXT:     let mut value: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1:__t[0-9]+]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "xchg %rbx, {1:r}\nmovl $6, {0:e}; movl $7, %ebx\nxchg %rbx, {1:r}",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 out(reg) [[T_1]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         *target = [[T_0]];
// CHECK-NEXT:         value = [[T_1]];
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn rbp_write() -> i32 {
// CHECK-NEXT:     let mut value: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov %rbp, {1:r}\nmovl $8, %ebp\nmov %rbp, {0:r}\nmov {1:r}, %rbp",
// CHECK-NEXT:             out(reg) value,
// CHECK-NEXT:             out(reg) _,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn rbp_read_write(input: i32) -> i32 {
// CHECK-NEXT:     let mut value: i32 = input;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov %rbp, {1:r}\nmov {0:r}, %rbp\naddl $9, %ebp\nmov %rbp, {0:r}\nmov {1:r}, %rbp",
// CHECK-NEXT:             inout(reg) value => value,
// CHECK-NEXT:             out(reg) _,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn rbx_and_rbp(left: i64, mut right: i64) -> i64 {
// CHECK-NEXT:     let mut low: i64 = left;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "mov %rbp, {2:r}\nmov {0:r}, %rbp\nxchg %rbx, {1:r}\naddq $1, %rbp; addq $2, %rbx\nxchg %rbx, {1:r}\nmov %rbp, {0:r}\nmov {2:r}, %rbp",
// CHECK-NEXT:             inout(reg) low => low,
// CHECK-NEXT:             inout(reg) right => right,
// CHECK-NEXT:             out(reg) _,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     low * 100 + right
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut array: [i32; 2] = [10, 20];
// CHECK-NEXT:     let mut target: u32 = 0;
// CHECK-NEXT:     let after: u32 = rbx_after_pointer(&mut target);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %d %u %lx %u\n".as_ptr(),
// CHECK-NEXT:             merged_same_width(1u32),
// CHECK-NEXT:             merged_signed(5i32),
// CHECK-NEXT:             merged_narrow_local(0x100000005u64),
// CHECK-NEXT:             merged_wide_local(0xffffffffu32),
// CHECK-NEXT:             merged_same_local(4u32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%ld %d %u\n".as_ptr(),
// CHECK-NEXT:             read_write(40i64),
// CHECK-NEXT:             *pointer(array.as_mut_ptr()),
// CHECK-NEXT:             byte(255u8) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%u %u %u\n".as_ptr(), rbx_then_other(), after, target)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %ld\n".as_ptr(),
// CHECK-NEXT:             rbp_write(),
// CHECK-NEXT:             rbp_read_write(1i32),
// CHECK-NEXT:             rbx_and_rbp(3i64, 4i64),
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
