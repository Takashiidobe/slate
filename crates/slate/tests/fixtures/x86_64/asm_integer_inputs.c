#include <stddef.h>
#include <stdio.h>

enum color { RED = 3, BLUE = -4 };
typedef long word;

#define MOVE32(out, in) __asm__("movl %1, %0" : "=r"(out) : "r"(in))
#define MOVE64(out, in) __asm__("movq %1, %0" : "=r"(out) : "r"(in))

static long sink;

static int same_int(int v) {
  int out;
  __asm__("movl %1, %0" : "=r"(out) : "r"(v));
  return out;
}

static word same_typedef(word v) {
  word out;
  __asm__("movq %1, %0" : "=r"(out) : "r"(v));
  return out;
}

static short same_short(short v) {
  short out;
  __asm__("movw %1, %0" : "=r"(out) : "r"(v));
  return out;
}

static int widened(signed char v, _Bool b) {
  int out;
  __asm__("movsbl %b1, %0; addl %k2, %0" : "=&r"(out) : "r"(v), "r"((int)b));
  return out;
}

static int byte_register(signed char v) {
  int out;
  __asm__("movsbl %1, %0" : "=r"(out) : "q"(v));
  return out;
}

static int from_enum(enum color c) {
  int out;
  __asm__("movl %1, %0" : "=r"(out) : "r"(c));
  return out;
}

static int through_pointer(const int *p) {
  int out;
  __asm__("movl (%1), %0" : "=r"(out) : "r"(p) : "memory");
  return out;
}

static int array_decay(void) {
  int values[2] = {5, 6};
  int out;
  __asm__("movl 4(%1), %0" : "=r"(out) : "r"(values) : "memory");
  return out;
}

static char string_literal(void) {
  int out;
  __asm__("movzbl 1(%1), %0" : "=r"(out) : "r"("xyz") : "memory");
  return (char)out;
}

static long null_pointer(void) {
  long out;
  __asm__("movq %1, %0" : "=r"(out) : "r"((void *)0));
  return out;
}

static long function_pointer(int (*f)(int)) {
  long out;
  __asm__("movq %1, %0" : "=r"(out) : "r"(f));
  return out == (long)f;
}

static long literals(void) {
  long a, b, c, d;
  int e, f;
  __asm__("movq %1, %0" : "=r"(a) : "r"(7L));
  __asm__("movq %1, %0" : "=r"(b) : "r"(-7L));
  __asm__("movq %1, %0" : "=r"(c) : "r"(sizeof(int)));
  __asm__("movq %1, %0" : "=r"(d) : "r"(1L << 40));
  __asm__("movl %1, %0" : "=r"(e) : "r"(-9));
  __asm__("movl %1, %0" : "=r"(f) : "r"('a'));
  printf("%ld %ld %ld %ld %d %d\n", a, b, c, d, e, f);
  return a + b;
}

static long chosen(int which) {
  long out;
  __asm__("movq %1, %0" : "=r"(out) : "r"(which ? -1L : 2L));
  return out;
}

static long negated(long v) {
  long out;
  __asm__("movq %1, %0" : "=r"(out) : "r"(-v));
  return out;
}

static int truth(int a, int b) {
  int equal, not, both;
  __asm__("movl %k1, %0" : "=r"(equal) : "r"(a == b));
  __asm__("movl %k1, %0" : "=r"(not) : "r"(!a));
  __asm__("movl %k1, %0" : "=r"(both) : "r"(a && b));
  return equal * 100 + not * 10 + both;
}

static int statement_expression(int v) {
  int out;
  __asm__("movl %1, %0" : "=r"(out) : "r"(({ int t = v * 2; t + 1; })));
  return out;
}

static int from_macro(int v) {
  int out;
  long wide;
  MOVE32(out, v + 1);
  MOVE64(wide, -5L);
  return out + (int)wide;
}

static long difference(const int *a, const int *b) {
  ptrdiff_t out;
  __asm__("movq %1, %0" : "=r"(out) : "r"(b - a));
  return out;
}

static int tied_same(int v) {
  int out;
  __asm__("addl $1, %0" : "=r"(out) : "0"(v));
  return out;
}

static unsigned tied_sign(int v) {
  unsigned out;
  __asm__("addl $1, %0" : "=r"(out) : "0"(v));
  return out;
}

static long tied_pointer(const char *p) {
  long out;
  __asm__("addq $1, %0" : "=r"(out) : "0"(p));
  return out - (long)p;
}

static long tied_literal(void) {
  long out;
  __asm__("addq $1, %0" : "=r"(out) : "0"(-3L));
  return out;
}

static long tied_static(long v) {
  __asm__("addq $1, %0" : "=r"(sink) : "0"(v));
  return sink;
}

static int read_write(int v) {
  __asm__("addl $2, %0" : "+r"(v));
  return v;
}

static long pinned_staged_twice(long *p, long x) {
  register long t __asm__("r11") = x;
  __asm__("movq $4, %0; addq %[t], %1" : "=&r"(*p), "+r"(t) : [t] "r"(t));
  return t + *p;
}

static long rbx_input(long v) {
  long out;
  __asm__("movq %1, %0" : "=r"(out) : "b"(v));
  return out;
}

static long rbx_tied(long v) {
  __asm__("addq $3, %0" : "=b"(sink) : "0"(v));
  return sink;
}

int main(void) {
  int pair[2] = {8, 9};
  long slot = 0;
  printf("%d %ld %d %d %d\n", same_int(-1), same_typedef(-2), same_short(-3),
         widened(-4, 1), byte_register(-5));
  printf("%d %d %d %c %ld %ld\n", from_enum(BLUE), through_pointer(pair),
         array_decay(), string_literal(), null_pointer(),
         function_pointer(same_int));
  printf("%ld\n", literals());
  printf("%ld %ld %ld\n", chosen(0), chosen(1), negated(1L << 33));
  printf("%d %d %d\n", truth(2, 2), truth(0, 1), truth(3, 4));
  printf("%d %d %ld\n", statement_expression(4), from_macro(10),
         difference(pair, pair + 2));
  printf("%d %u %ld %ld %ld\n", tied_same(1), tied_sign(-3), tied_pointer("a"),
         tied_literal(), tied_static(-6));
  printf("%d %ld %ld %ld\n", read_write(1), pinned_staged_twice(&slot, 21),
         rbx_input(-11), rbx_tied(-12));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: const BLUE: i32 = -4;
// CHECK-EMPTY:
// CHECK-NEXT: static mut sink: i64 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.same_int")]
// CHECK-NEXT: extern "C-unwind" fn same_int(v: i32) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movl {1:e}, {0:e}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) v,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn same_typedef(v: i64) -> i64 {
// CHECK-NEXT:     let mut out: i64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movq {1:r}, {0:r}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) v,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn same_short(v: i16) -> i16 {
// CHECK-NEXT:     let mut out: i16 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movw {1:x}, {0:x}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) v,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn widened(v: i8, b: bool) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movsbl {1:l}, {0:e}; addl {2:e}, {0:e}",
// CHECK-NEXT:             out(reg) out,
// CHECK-NEXT:             in(reg) (v as u8) as u32,
// CHECK-NEXT:             in(reg) b as i32,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn byte_register(v: i8) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movsbl {1:l}, {0:e}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) (v as u8) as u32,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn from_enum(c: i32) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movl {1:e}, {0:e}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) c,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn through_pointer(p: *const i32) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movl ({1:r}), {0:e}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) p,
// CHECK-NEXT:             options(nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn array_decay() -> i32 {
// CHECK-NEXT:     let mut values: [i32; 2] = [5, 6];
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movl 4({1:r}), {0:e}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) values.as_mut_ptr(),
// CHECK-NEXT:             options(nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn string_literal() -> i8 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movzbl 1({1:r}), {0:e}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) c"xyz".as_ptr() as *mut i8,
// CHECK-NEXT:             options(nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out as i8
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn null_pointer() -> i64 {
// CHECK-NEXT:     let mut out: i64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movq {1:r}, {0:r}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) core::ptr::null_mut::<()>(),
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn function_pointer(f: Option<unsafe extern "C-unwind" fn(i32) -> i32>) -> i64 {
// CHECK-NEXT:     let mut out: i64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movq {1:r}, {0:r}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) core::mem::transmute::<Option<unsafe extern "C-unwind" fn(i32) -> i32>, u64>(
// CHECK-NEXT:                 f,
// CHECK-NEXT:             ),
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     (out
// CHECK-NEXT:         == unsafe {
// CHECK-NEXT:             core::mem::transmute::<Option<unsafe extern "C-unwind" fn(i32) -> i32>, usize>(
// CHECK-NEXT:                 f,
// CHECK-NEXT:             ) as i64
// CHECK-NEXT:         }) as i64
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn literals() -> i64 {
// CHECK-NEXT:     let mut a: i64 = 0;
// CHECK-NEXT:     let mut b: i64 = 0;
// CHECK-NEXT:     let mut c: i64 = 0;
// CHECK-NEXT:     let mut d: i64 = 0;
// CHECK-NEXT:     let mut e: i32 = 0;
// CHECK-NEXT:     let mut f: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movq {1:r}, {0:r}",
// CHECK-NEXT:             lateout(reg) a,
// CHECK-NEXT:             in(reg) 7i64,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movq {1:r}, {0:r}",
// CHECK-NEXT:             lateout(reg) b,
// CHECK-NEXT:             in(reg) -7i64,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movq {1:r}, {0:r}",
// CHECK-NEXT:             lateout(reg) c,
// CHECK-NEXT:             in(reg) core::mem::size_of::<i32>() as u64,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movq {1:r}, {0:r}",
// CHECK-NEXT:             lateout(reg) d,
// CHECK-NEXT:             in(reg) 1i64 << 40i32,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movl {1:e}, {0:e}",
// CHECK-NEXT:             lateout(reg) e,
// CHECK-NEXT:             in(reg) -9i32,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movl {1:e}, {0:e}",
// CHECK-NEXT:             lateout(reg) f,
// CHECK-NEXT:             in(reg) b'a' as i32,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%ld %ld %ld %ld %d %d\n".as_ptr(), a, b, c, d, e, f)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     a + b
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn chosen(which: i32) -> i64 {
// CHECK-NEXT:     let mut out: i64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movq {1:r}, {0:r}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) if which != 0i32 { -1i64 } else { 2i64 },
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn negated(v: i64) -> i64 {
// CHECK-NEXT:     let mut out: i64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movq {1:r}, {0:r}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) -v,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn truth(a: i32, b: i32) -> i32 {
// CHECK-NEXT:     let mut equal: i32 = 0;
// CHECK-NEXT:     let mut not: i32 = 0;
// CHECK-NEXT:     let mut both: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movl {1:e}, {0:e}",
// CHECK-NEXT:             lateout(reg) equal,
// CHECK-NEXT:             in(reg) ((a == b) as u8) as u32,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movl {1:e}, {0:e}",
// CHECK-NEXT:             lateout(reg) not,
// CHECK-NEXT:             in(reg) ((a == 0i32) as u8) as u32,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movl {1:e}, {0:e}",
// CHECK-NEXT:             lateout(reg) both,
// CHECK-NEXT:             in(reg) ((a != 0i32 && b != 0i32) as u8) as u32,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     equal * 100 + not * 10 + both
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn statement_expression(v: i32) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     let mut [[V_0:__v[0-9]+]]: i32;
// CHECK-NEXT:     let t: i32 = v * 2;
// CHECK-NEXT:     [[V_0]] = t + 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movl {1:e}, {0:e}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) [[V_0]],
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn from_macro(v: i32) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     let mut wide: i64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movl {1:e}, {0:e}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) v + 1i32,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movq {1:r}, {0:r}",
// CHECK-NEXT:             lateout(reg) wide,
// CHECK-NEXT:             in(reg) -5i64,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out + (wide as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn difference(a: *const i32, b: *const i32) -> i64 {
// CHECK-NEXT:     let mut out: i64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "movq {1:r}, {0:r}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             in(reg) b.offset_from(a as *const i32) as i64,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn tied_same(v: i32) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "addl $1, {0:e}",
// CHECK-NEXT:             inlateout(reg) v => out,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn tied_sign(v: i32) -> u32 {
// CHECK-NEXT:     let mut out: u32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "addl $1, {0:e}",
// CHECK-NEXT:             inlateout(reg) v => out,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn tied_pointer(p: *const i8) -> i64 {
// CHECK-NEXT:     let mut out: i64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "addq $1, {0:r}",
// CHECK-NEXT:             inlateout(reg) p => out,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out - (p as i64)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn tied_literal() -> i64 {
// CHECK-NEXT:     let mut out: i64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "addq $1, {0:r}",
// CHECK-NEXT:             inlateout(reg) -3i64 => out,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn tied_static(v: i64) -> i64 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: u64;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "addq $1, {0:r}",
// CHECK-NEXT:                 inlateout(reg) v as u64 => [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             sink = [[T_0]] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { sink }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn read_write(mut v: i32) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "addl $2, {0:e}",
// CHECK-NEXT:             inlateout(reg) v => v,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     v
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pinned_staged_twice(p: &mut i64, x: i64) -> i64 {
// CHECK-NEXT:     let mut t: i64 = x;
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u64;
// CHECK-NEXT:         let [[T_1:__t[0-9]+]]: u64;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "movq $4, {0:r}; addq %r11, %r11",
// CHECK-NEXT:                 out(reg) [[T_0]],
// CHECK-NEXT:                 inlateout("r11") t as u64 => [[T_1]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:         }
// CHECK-NEXT:         *p = [[T_0]] as i64;
// CHECK-NEXT:         t = [[T_1]] as i64;
// CHECK-NEXT:     }
// CHECK-NEXT:     t + *p
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn rbx_input(v: i64) -> i64 {
// CHECK-NEXT:     let mut out: i64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "xchg %rbx, {1:r}\nmovq %rbx, {0:r}\nxchg %rbx, {1:r}",
// CHECK-NEXT:             lateout(reg) out,
// CHECK-NEXT:             inout(reg) v => _,
// CHECK-NEXT:             options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn rbx_tied(v: i64) -> i64 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]]: u64;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::arch::asm!(
// CHECK-NEXT:                 "xchg %rbx, {0:r}\naddq $3, %rbx\nxchg %rbx, {0:r}",
// CHECK-NEXT:                 inout(reg) v as u64 => [[T_0]],
// CHECK-NEXT:                 options(pure, nomem, nostack, att_syntax),
// CHECK-NEXT:             );
// CHECK-NEXT:             sink = [[T_0]] as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { sink }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut pair: [i32; 2] = [8, 9];
// CHECK-NEXT:     let mut slot: i64 = 0;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %ld %d %d %d\n".as_ptr(),
// CHECK-NEXT:             same_int(-1i32),
// CHECK-NEXT:             same_typedef(-2i64),
// CHECK-NEXT:             same_short(-3i16) as i32,
// CHECK-NEXT:             widened(-4i8, true),
// CHECK-NEXT:             byte_register(-5i8),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %d %c %ld %ld\n".as_ptr(),
// CHECK-NEXT:             from_enum(BLUE),
// CHECK-NEXT:             through_pointer(pair.as_mut_ptr() as *const i32),
// CHECK-NEXT:             array_decay(),
// CHECK-NEXT:             string_literal() as i32,
// CHECK-NEXT:             null_pointer(),
// CHECK-NEXT:             function_pointer(Some(same_int)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%ld\n".as_ptr(), literals()) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%ld %ld %ld\n".as_ptr(),
// CHECK-NEXT:             chosen(0i32),
// CHECK-NEXT:             chosen(1i32),
// CHECK-NEXT:             negated(1i64 << 33i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("{} {} {}", truth(2i32, 2i32), truth(0i32, 1i32), truth(3i32, 4i32));
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %ld\n".as_ptr(),
// CHECK-NEXT:             statement_expression(4i32),
// CHECK-NEXT:             from_macro(10i32),
// CHECK-NEXT:             difference(
// CHECK-NEXT:                 pair.as_mut_ptr() as *const i32,
// CHECK-NEXT:                 pair.as_mut_ptr().add(2) as *const i32,
// CHECK-NEXT:             ),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %u %ld %ld %ld\n".as_ptr(),
// CHECK-NEXT:             tied_same(1i32),
// CHECK-NEXT:             tied_sign(-3i32),
// CHECK-NEXT:             tied_pointer(c"a".as_ptr()),
// CHECK-NEXT:             tied_literal(),
// CHECK-NEXT:             tied_static(-6i64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %ld %ld %ld\n".as_ptr(),
// CHECK-NEXT:             read_write(1i32),
// CHECK-NEXT:             pinned_staged_twice(&mut slot, 21i64),
// CHECK-NEXT:             rbx_input(-11i64),
// CHECK-NEXT:             rbx_tied(-12i64),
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
