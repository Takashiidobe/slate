#include <stdio.h>

struct cell {
  unsigned pad;
  unsigned value;
  unsigned low : 4;
  unsigned high : 12;
};
typedef unsigned vec __attribute__((vector_size(16)));
static unsigned slot;

static unsigned direct_index(unsigned *t) {
  unsigned i = 0;
  __asm__("movl $1, %0; movl $9, %1" : "=&r"(i), "=r"(t[i]));
  return i;
}
static unsigned staged_index(unsigned *t) {
  unsigned i = 0;
  __asm__("movl $1, %0; movl $9, %1" : "=b"(i), "=r"(t[i]));
  return i;
}
static unsigned global_index(unsigned *t) {
  slot = 0;
  __asm__("movl $1, %0; movl $9, %1" : "=&r"(slot), "=r"(t[slot]));
  return slot;
}
static unsigned later_index(unsigned *t) {
  unsigned i = 0;
  __asm__("movl $9, %0; movl $1, %1" : "=&r"(t[i]), "=r"(i));
  return i;
}
static unsigned memory_index(unsigned *t) {
  unsigned i = 0;
  __asm__("movl $1, %0; movl $9, %1" : "=m"(i), "=r"(t[i]));
  return i;
}
static unsigned pointer_moves(unsigned *t) {
  unsigned *p = t;
  __asm__("leaq 4(%0), %0; movl $9, %1" : "+&r"(p), "=r"(*p));
  return p - t;
}
static unsigned alias_index(unsigned *t) {
  unsigned i = 0;
  unsigned *q = &i;
  __asm__("movl $1, %0; movl $9, %1" : "=&r"(*q), "=r"(t[i]));
  return i;
}
static unsigned array_index(void) {
  unsigned t[2] = {0, 0}, i = 0;
  __asm__("movl $1, %0; movl $9, %1" : "=&r"(i), "=r"(t[i]));
  return t[0] * 100 + t[1] * 10 + i;
}
static unsigned field_index(struct cell *t) {
  unsigned i = 0;
  __asm__("movl $1, %0; movl $9, %1" : "=&r"(i), "=r"(t[i].value));
  return i;
}
static unsigned bit_field_index(struct cell *t) {
  unsigned i = 0;
  __asm__("movl $1, %0; movl $9, %k1" : "=&r"(i), "=r"(t[i].high));
  return i;
}
static unsigned lane_index(vec *v) {
  unsigned i = 0;
  vec l = {0, 0, 0, 0};
  __asm__("movl $1, %0; movl $9, %1" : "=&r"(i), "=r"(l[i]));
  *v = l;
  return i;
}
static unsigned spill_index(double *d) {
  unsigned i = 0;
  __asm__("movl $1, %0; fld1" : "=&r"(i), "=t"(d[i]));
  return i;
}
static unsigned pair_index(unsigned __int128 *d) {
  unsigned i = 0;
  __asm__("movl $1, %0; movl $9, %%eax; xorl %%edx, %%edx"
          : "=&r"(i), "=A"(d[i]));
  return i;
}
static unsigned flag_index(unsigned char *d) {
  unsigned i = 0;
  __asm__("movl $1, %0; stc" : "=&r"(i), "=@ccc"(d[i]));
  return i;
}
static unsigned volatile_index(volatile unsigned *t) {
  unsigned i = 0;
  __asm__("movl $1, %0; movl $9, %1" : "=&r"(i), "=r"(t[i]));
  return i;
}
static unsigned clobbered_index(unsigned *t) {
  unsigned i = 0;
  unsigned *p = &i;
  __asm__("movl $1, (%1); movl $9, %0" : "=r"(t[i]) : "r"(p) : "memory");
  return i;
}

static unsigned loaded_index(unsigned *t, unsigned *q) {
  __asm__("movl $1, %0; movl $9, %1" : "=&r"(*q), "=r"(t[*q]));
  return *q;
}
static unsigned read_write_place(unsigned *t) {
  unsigned i = 0;
  __asm__("movl $1, %0; addl $9, %1" : "=&r"(i), "+r"(t[i]));
  return i;
}
static unsigned statement_expression(unsigned *t) {
  unsigned i = 0;
  __asm__("movl $1, %0; movl $9, %1"
          : "=&r"(i), "=r"(t[({
              unsigned *q = &i;
              *q;
            })]));
  return i;
}
static unsigned unrelated_index(unsigned *t) {
  unsigned total = 0;
  for (unsigned n = 0; n < 2; n++) {
    unsigned seen;
    __asm__ volatile("movl $4, %0; movl $9, %1"
                     : "=&r"(seen), "=r"(t[n])
                     :
                     : "memory");
    total += seen;
  }
  return total;
}

int main(void) {
  unsigned a[2], q = 0;
  struct cell c[2] = {0};
  vec v;
  double d[2] = {0, 0};
  unsigned __int128 w[2] = {0, 0};
  unsigned char f[2] = {0, 0};
#define RUN(fn)                                                                \
  do {                                                                         \
    a[0] = a[1] = 0;                                                           \
    unsigned r = fn(a);                                                        \
    printf(#fn " %u %u %u\n", r, a[0], a[1]);                                  \
  } while (0)
  RUN(direct_index);
  RUN(staged_index);
  RUN(global_index);
  RUN(later_index);
  RUN(memory_index);
  RUN(pointer_moves);
  RUN(alias_index);
  RUN(volatile_index);
  RUN(clobbered_index);
  RUN(read_write_place);
  RUN(statement_expression);
  RUN(unrelated_index);
  a[0] = a[1] = 0;
  unsigned loaded = loaded_index(a, &q);
  printf("loaded %u %u %u\n", loaded, a[0], a[1]);
  printf("array %u\n", array_index());
  unsigned r = field_index(c);
  printf("field %u %u %u\n", r, c[0].value, c[1].value);
  r = bit_field_index(c);
  printf("bits %u %u %u\n", r, c[0].high, c[1].high);
  r = lane_index(&v);
  printf("lane %u %u %u\n", r, v[0], v[1]);
  r = spill_index(d);
  printf("spill %u %g %g\n", r, d[0], d[1]);
  r = pair_index(w);
  printf("pair %u %u %u\n", r, (unsigned)w[0], (unsigned)w[1]);
  r = flag_index(f);
  printf("flag %u %u %u\n", r, f[0], f[1]);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(portable_simd)]
// CHECK-NEXT: #![feature(simd_ffi)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RUN {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         $a[1] = 0;
// CHECK-NEXT:         $a[0] = 0;
// CHECK-NEXT:         let r: u32 = alias_index($a.as_mut_ptr());
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"alias_index %u %u %u\n".as_ptr(), r, $a[0], $a[1])
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RUN__2 {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         $a[1] = 0;
// CHECK-NEXT:         $a[0] = 0;
// CHECK-NEXT:         let r: u32 = staged_index($a.as_mut_ptr());
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"staged_index %u %u %u\n".as_ptr(), r, $a[0], $a[1])
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RUN__3 {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         $a[1] = 0;
// CHECK-NEXT:         $a[0] = 0;
// CHECK-NEXT:         let r: u32 = unrelated_index($a.as_mut_ptr());
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"unrelated_index %u %u %u\n".as_ptr(),
// CHECK-NEXT:                 r,
// CHECK-NEXT:                 $a[0],
// CHECK-NEXT:                 $a[1],
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RUN__4 {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         $a[1] = 0;
// CHECK-NEXT:         $a[0] = 0;
// CHECK-NEXT:         let r: u32 = read_write_place($a.as_mut_ptr());
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"read_write_place %u %u %u\n".as_ptr(),
// CHECK-NEXT:                 r,
// CHECK-NEXT:                 $a[0],
// CHECK-NEXT:                 $a[1],
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RUN__5 {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         $a[1] = 0;
// CHECK-NEXT:         $a[0] = 0;
// CHECK-NEXT:         let r: u32 = global_index($a.as_mut_ptr());
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"global_index %u %u %u\n".as_ptr(), r, $a[0], $a[1])
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RUN__6 {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         $a[1] = 0;
// CHECK-NEXT:         $a[0] = 0;
// CHECK-NEXT:         let r: u32 = memory_index($a.as_mut_ptr());
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"memory_index %u %u %u\n".as_ptr(), r, $a[0], $a[1])
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RUN__7 {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         $a[1] = 0;
// CHECK-NEXT:         $a[0] = 0;
// CHECK-NEXT:         let r: u32 = direct_index($a.as_mut_ptr());
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"direct_index %u %u %u\n".as_ptr(), r, $a[0], $a[1])
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RUN__8 {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         $a[1] = 0;
// CHECK-NEXT:         $a[0] = 0;
// CHECK-NEXT:         let r: u32 = volatile_index($a.as_mut_ptr() as *mut u32);
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"volatile_index %u %u %u\n".as_ptr(), r, $a[0], $a[1])
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RUN__9 {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         $a[1] = 0;
// CHECK-NEXT:         $a[0] = 0;
// CHECK-NEXT:         let r: u32 = pointer_moves($a.as_mut_ptr());
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"pointer_moves %u %u %u\n".as_ptr(), r, $a[0], $a[1])
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RUN__10 {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         $a[1] = 0;
// CHECK-NEXT:         $a[0] = 0;
// CHECK-NEXT:         let r: u32 = later_index($a.as_mut_ptr());
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"later_index %u %u %u\n".as_ptr(), r, $a[0], $a[1])
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RUN__11 {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         $a[1] = 0;
// CHECK-NEXT:         $a[0] = 0;
// CHECK-NEXT:         let r: u32 = clobbered_index($a.as_mut_ptr());
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"clobbered_index %u %u %u\n".as_ptr(),
// CHECK-NEXT:                 r,
// CHECK-NEXT:                 $a[0],
// CHECK-NEXT:                 $a[1],
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RUN__12 {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         $a[1] = 0;
// CHECK-NEXT:         $a[0] = 0;
// CHECK-NEXT:         let r: u32 = statement_expression($a.as_mut_ptr());
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"statement_expression %u %u %u\n".as_ptr(),
// CHECK-NEXT:                 r,
// CHECK-NEXT:                 $a[0],
// CHECK-NEXT:                 $a[1],
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct cell {
// CHECK-NEXT:     pad: u32,
// CHECK-NEXT:     value: u32,
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits0U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[bitfields::bitfield(u16, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits0U0 {
// CHECK-NEXT:         #[bits(4)]
// CHECK-NEXT:         pub low: u32,
// CHECK-NEXT:         #[bits(12)]
// CHECK-NEXT:         pub high: u32,
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut slot: u32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn direct_index(t: *mut u32) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: u32;
// CHECK-NEXT:         let [[T_1:__t[0-9]+]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; movl $9, {1:e}",
// CHECK-NEXT:                 out(reg) i,
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             *t.add([[T_1]] as usize) = [[T_0]];
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn staged_index(t: *mut u32) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "xchg %rbx, {0:r}\nmovl $1, %ebx; movl $9, {1:e}\nxchg %rbx, {0:r}",
// CHECK-NEXT:                 out(reg) i,
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             *t.add([[T_1]] as usize) = [[T_0]];
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn global_index(t: *mut u32) -> u32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slot = 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]]: u32;
// CHECK-NEXT:         let [[T_2:__t[0-9]+]] = unsafe { slot };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; movl $9, {1:e}",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 lateout(reg) [[T_1]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             slot = [[T_0]];
// CHECK-NEXT:             *t.add([[T_2]] as usize) = [[T_1]];
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { slot }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn later_index(t: *mut u32) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $9, {0:e}; movl $1, {1:e}",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 lateout(reg) [[T_1]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             *t.add(i as usize) = [[T_0]];
// CHECK-NEXT:         }
// CHECK-NEXT:         i = [[T_1]];
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn memory_index(t: *mut u32) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, ({0:r}); movl $9, {1:e}",
// CHECK-NEXT:                 in(reg) core::ptr::addr_of_mut!(i),
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 options(nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             *t.add([[T_1]] as usize) = [[T_0]];
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pointer_moves(t: *mut u32) -> u32 {
// CHECK-NEXT:     let mut p: *mut u32 = t;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]] = p;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "leaq 4({0:r}), {0:r}; movl $9, {1:e}",
// CHECK-NEXT:                 inout(reg) p => p,
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             *[[T_1]] = [[T_0]];
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { (p.offset_from(t as *mut u32) as i64) as u32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn alias_index(t: *mut u32) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     let q: *mut u32 = core::ptr::addr_of_mut!(i);
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]]: u32;
// CHECK-NEXT:         let [[T_2]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; movl $9, {1:e}",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 lateout(reg) [[T_1]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             *q = [[T_0]];
// CHECK-NEXT:             *t.add([[T_2]] as usize) = [[T_1]];
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn array_index() -> u32 {
// CHECK-NEXT:     let mut t: [u32; 2] = [0, 0];
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; movl $9, {1:e}",
// CHECK-NEXT:                 out(reg) i,
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         t[[[T_1]] as usize] = [[T_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     t[0].wrapping_mul(100).wrapping_add(t[1].wrapping_mul(10)).wrapping_add(i)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn field_index(t: &mut [cell]) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; movl $9, {1:e}",
// CHECK-NEXT:                 out(reg) i,
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         t[[[T_1]] as usize].value = [[T_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bit_field_index(t: &mut [cell]) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; movl $9, {1:e}",
// CHECK-NEXT:                 out(reg) i,
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         t[[[T_1]] as usize].__slate_bits_0.__set_high([[T_0]]);
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn lane_index(v: &mut core::simd::Simd<u32, 4>) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     let mut l: core::simd::Simd<u32, 4> = core::simd::Simd::from_array(
// CHECK-NEXT:         [0u32, 0u32, 0u32, 0u32],
// CHECK-NEXT:     );
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; movl $9, {1:e}",
// CHECK-NEXT:                 out(reg) i,
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         l[[[T_1]] as usize] = [[T_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     *v = l;
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn spill_index(d: &mut [f64]) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let mut [[T_0]]: f64 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         let [[T_1]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; fld1\nfstpl ({1:r})",
// CHECK-NEXT:                 out(reg) i,
// CHECK-NEXT:                 in(reg) core::ptr::addr_of_mut!([[T_0]]),
// CHECK-NEXT:                 lateout("st(0)") _,
// CHECK-NEXT:                 lateout("st(1)") _,
// CHECK-NEXT:                 lateout("st(2)") _,
// CHECK-NEXT:                 lateout("st(3)") _,
// CHECK-NEXT:                 lateout("st(4)") _,
// CHECK-NEXT:                 lateout("st(5)") _,
// CHECK-NEXT:                 lateout("st(6)") _,
// CHECK-NEXT:                 lateout("st(7)") _,
// CHECK-NEXT:                 options(nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         d[[[T_1]] as usize] = [[T_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pair_index(d: &mut [u128]) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u64;
// CHECK-NEXT:         let [[T_1]]: u64;
// CHECK-NEXT:         let [[T_2]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; movl $9, %eax; xorl %edx, %edx",
// CHECK-NEXT:                 out(reg) i,
// CHECK-NEXT:                 lateout("ax") [[T_0]],
// CHECK-NEXT:                 lateout("dx") [[T_1]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         d[[[T_2]] as usize] = (([[T_1]] as u128) << 64 | ([[T_0]] as u128)) as u128;
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn flag_index(d: &mut [u8]) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u8;
// CHECK-NEXT:         let [[T_1]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; stc\nsetc {1}",
// CHECK-NEXT:                 out(reg) i,
// CHECK-NEXT:                 lateout(reg_byte) [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         d[[[T_1]] as usize] = [[T_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn volatile_index(t: *mut u32) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; movl $9, {1:e}",
// CHECK-NEXT:                 out(reg) i,
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         unsafe { core::ptr::write_volatile(t.add([[T_1]] as usize), [[T_0]]) };
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn clobbered_index(t: *mut u32) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     let p: *mut u32 = core::ptr::addr_of_mut!(i);
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, ({1:r}); movl $9, {0:e}",
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 in(reg) p,
// CHECK-NEXT:                 options(nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             *t.add([[T_1]] as usize) = [[T_0]];
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn loaded_index(t: *mut u32, q: &mut u32) -> u32 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]]: u32;
// CHECK-NEXT:         let [[T_2]] = *q;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; movl $9, {1:e}",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 lateout(reg) [[T_1]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         *q = [[T_0]];
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *t.add([[T_2]] as usize) = [[T_1]];
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     *q
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn read_write_place(t: *mut u32) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         let [[T_1]] = i;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; addl $9, {1:e}",
// CHECK-NEXT:                 out(reg) i,
// CHECK-NEXT:                 inlateout(reg) *t.add(i as usize) as u32 => [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             *t.add([[T_1]] as usize) = [[T_0]];
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn statement_expression(t: *mut u32) -> u32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: u32;
// CHECK-NEXT:     let q: *mut u32 = core::ptr::addr_of_mut!(i);
// CHECK-NEXT:     [[V_0]] = unsafe { *q };
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u32;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movl $1, {0:e}; movl $9, {1:e}",
// CHECK-NEXT:                 out(reg) i,
// CHECK-NEXT:                 lateout(reg) [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             *t.add([[V_0]] as usize) = [[T_0]];
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     i
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn unrelated_index(t: *mut u32) -> u32 {
// CHECK-NEXT:     let mut total: u32 = 0;
// CHECK-NEXT:     let mut n: u32 = 0;
// CHECK-NEXT:     while n < 2 {
// CHECK-NEXT:         let mut seen: u32 = 0;
// CHECK-NEXT:         {
// CHECK-NEXT:             let [[T_0]]: u32;
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 core::arch::asm!(
// CHECK-NEXT:                     "movl $4, {0:e}; movl $9, {1:e}",
// CHECK-NEXT:                     out(reg) seen,
// CHECK-NEXT:                     lateout(reg) [[T_0]],
// CHECK-NEXT:                     options(nostack, att_syntax),
// CHECK-NEXT:                 );
// CHECK-NEXT:                 *t.add(n as usize) = [[T_0]];
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:         total = total.wrapping_add(seen);
// CHECK-NEXT:         n = n.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut a: [u32; 2] = [0u32; 2];
// CHECK-NEXT:     let mut q: u32 = 0;
// CHECK-NEXT:     let mut c: __SlateAlign16<[cell; 2]> = __SlateAlign16(
// CHECK-NEXT:         {
// CHECK-NEXT:             let mut [[T_0]]: [cell; 2] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:             [[T_0]][0] = {
// CHECK-NEXT:                 let mut [[T_1]]: cell = unsafe { core::mem::zeroed() };
// CHECK-NEXT:                 [[T_1]].pad = 0u32;
// CHECK-NEXT:                 [[T_1]]
// CHECK-NEXT:             };
// CHECK-NEXT:             [[T_0]]
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut v: core::simd::Simd<u32, 4> = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let mut d: __SlateAlign16<[f64; 2]> = __SlateAlign16([0i32 as f64, 0i32 as f64]);
// CHECK-NEXT:     let mut w: [u128; 2] = [0, 0];
// CHECK-NEXT:     let mut f: [u8; 2] = [0, 0];
// CHECK-NEXT:     RUN__7!(a);
// CHECK-NEXT:     RUN__2!(a);
// CHECK-NEXT:     RUN__5!(a);
// CHECK-NEXT:     RUN__10!(a);
// CHECK-NEXT:     RUN__6!(a);
// CHECK-NEXT:     RUN__9!(a);
// CHECK-NEXT:     RUN!(a);
// CHECK-NEXT:     RUN__8!(a);
// CHECK-NEXT:     RUN__11!(a);
// CHECK-NEXT:     RUN__4!(a);
// CHECK-NEXT:     RUN__12!(a);
// CHECK-NEXT:     RUN__3!(a);
// CHECK-NEXT:     a[1] = 0;
// CHECK-NEXT:     a[0] = 0;
// CHECK-NEXT:     let loaded: u32 = loaded_index(a.as_mut_ptr(), &mut q);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"loaded %u %u %u\n".as_ptr(), loaded, a[0], a[1]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"array %u\n".as_ptr(), array_index()) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut r: u32 = field_index(c.0.as_mut_slice());
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"field %u %u %u\n".as_ptr(),
// CHECK-NEXT:             r,
// CHECK-NEXT:             c.0[0].value,
// CHECK-NEXT:             c.0[1].value,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     r = bit_field_index(c.0.as_mut_slice());
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"bits %u %u %u\n".as_ptr(),
// CHECK-NEXT:             r,
// CHECK-NEXT:             c.0[0].__slate_bits_0.__get_high() as i32,
// CHECK-NEXT:             c.0[1].__slate_bits_0.__get_high() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     r = lane_index(&mut v);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"lane %u %u %u\n".as_ptr(), r, v[0], v[1]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     r = spill_index(d.0.as_mut_slice());
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"spill %u %g %g\n".as_ptr(), r, d.0[0], d.0[1]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     r = pair_index(w.as_mut_slice());
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"pair %u %u %u\n".as_ptr(), r, w[0] as u32, w[1] as u32)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     r = flag_index(f.as_mut_slice());
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"flag %u %u %u\n".as_ptr(), r, f[0] as i32, f[1] as i32)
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
