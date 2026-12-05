#include <stdio.h>

typedef enum { HEAD = 16180, FLAGS, BAD = 16209, DONE } inflate_mode;

struct state {
  inflate_mode mode;
  int have;
};

enum sign { NEGATIVE = -2, ZERO = 0, POSITIVE = 2 };
enum __attribute__((packed)) small { TINY = 1, LARGE = 200 };
enum { SLOTS = 4 };

static int table[SLOTS] = {HEAD, BAD, NEGATIVE, LARGE};
static struct state initial = {FLAGS, SLOTS};

static int step(struct state *s) {
  switch (s->mode) {
  case HEAD:
    s->mode = FLAGS;
    return 1;
  case FLAGS:
    s->mode = s->have > 2 ? DONE : BAD;
    return 2;
  case BAD:
  case DONE:
    return 0;
  }
  return -1;
}

static int classify(int value) {
  switch (value) {
  case NEGATIVE:
    return 10;
  case -POSITIVE + 1:
    return 11;
  case POSITIVE:
    return 12;
  case LARGE:
    return 13;
  default:
    return 14;
  }
}

static int shadowed(int HEAD) {
  int DONE = HEAD + 1;
  return DONE + BAD;
}

static int local_kinds(void) {
  enum { MARK = 3 } first = MARK;
  int sum = first;
  {
    enum { OTHER = 5 } second = OTHER;
    sum += second;
  }
  return sum;
}

static int conflicting_a(void) {
  enum { COLOR = 1 } a = COLOR;
  return a;
}

static int conflicting_b(void) {
  enum { COLOR = 2 } b = COLOR;
  return b;
}

static double scaled(enum sign s) { return s == NEGATIVE ? POSITIVE * 1.5 : ZERO; }

int main(void) {
  struct state s = initial;
  int steps = 0;
  unsigned long wide = BAD;
  enum small packed = LARGE;
  unsigned char byte = TINY;
  while (step(&s) != 0)
    steps++;
  printf("%d %d %lu %d %d\n", steps, s.mode == BAD || s.mode == DONE, wide, packed, byte);
  printf("%d %d %d %d\n", classify(-2), classify(-1), classify(2), classify(200));
  printf("%d %d %d %d\n", shadowed(1), local_kinds(), conflicting_a(), conflicting_b());
  printf("%d %d %d %d %.1f\n", table[0], table[1], table[2], table[3], scaled(NEGATIVE));
  printf("%d\n", -NEGATIVE + (int)sizeof(table) / SLOTS);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct state {
// CHECK-NEXT:     mode: u32,
// CHECK-NEXT:     have: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: const HEAD: u32 = 16180;
// CHECK-EMPTY:
// CHECK-NEXT: const FLAGS: u32 = 16181;
// CHECK-EMPTY:
// CHECK-NEXT: const BAD: u32 = 16209;
// CHECK-EMPTY:
// CHECK-NEXT: const DONE: u32 = 16210;
// CHECK-EMPTY:
// CHECK-NEXT: const NEGATIVE: i32 = -2;
// CHECK-EMPTY:
// CHECK-NEXT: const ZERO: i32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: const POSITIVE: i32 = 2;
// CHECK-EMPTY:
// CHECK-NEXT: const TINY: u8 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: const LARGE: u8 = 200;
// CHECK-EMPTY:
// CHECK-NEXT: const SLOTS: u32 = 4;
// CHECK-EMPTY:
// CHECK-NEXT: const MARK: u32 = 3;
// CHECK-EMPTY:
// CHECK-NEXT: const OTHER: u32 = 5;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut table: __SlateAlign16<[i32; 4]> = __SlateAlign16(
// CHECK-NEXT:     [HEAD as i32, BAD as i32, NEGATIVE, LARGE as i32],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut initial: state = state {
// CHECK-NEXT:     mode: FLAGS,
// CHECK-NEXT:     have: SLOTS as i32,
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: fn step(s: &mut state) -> i32 {
// CHECK-NEXT:     match (*s).mode {
// CHECK-NEXT:         HEAD => {
// CHECK-NEXT:             (*s).mode = FLAGS;
// CHECK-NEXT:             return 1;
// CHECK-NEXT:         }
// CHECK-NEXT:         FLAGS => {
// CHECK-NEXT:             (*s).mode = (if (*s).have > 2 { DONE as i32 } else { BAD as i32 }) as u32;
// CHECK-NEXT:             return 2;
// CHECK-NEXT:         }
// CHECK-NEXT:         BAD | DONE => {
// CHECK-NEXT:             return 0;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {}
// CHECK-NEXT:     }
// CHECK-NEXT:     -1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn classify(value: i32) -> i32 {
// CHECK-NEXT:     match value {
// CHECK-NEXT:         NEGATIVE => {
// CHECK-NEXT:             return 10;
// CHECK-NEXT:         }
// CHECK-NEXT:         -1 => {
// CHECK-NEXT:             return 11;
// CHECK-NEXT:         }
// CHECK-NEXT:         POSITIVE => {
// CHECK-NEXT:             return 12;
// CHECK-NEXT:         }
// CHECK-NEXT:         200 => {
// CHECK-NEXT:             return 13;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {
// CHECK-NEXT:             return 14;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { core::mem::zeroed() }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn shadowed(HEAD__0: i32) -> i32 {
// CHECK-NEXT:     let DONE__1: i32 = HEAD__0 + 1;
// CHECK-NEXT:     DONE__1 + (BAD as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn local_kinds() -> i32 {
// CHECK-NEXT:     let first: u32 = MARK;
// CHECK-NEXT:     let mut sum: i32 = first as i32;
// CHECK-NEXT:     let second: u32 = OTHER;
// CHECK-NEXT:     sum = (sum as u32).wrapping_add(second) as i32;
// CHECK-NEXT:     sum
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn conflicting_a() -> i32 {
// CHECK-NEXT:     let a: u32 = 1;
// CHECK-NEXT:     a as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn conflicting_b() -> i32 {
// CHECK-NEXT:     let b: u32 = 2;
// CHECK-NEXT:     b as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn scaled(s: i32) -> f64 {
// CHECK-NEXT:     if s == NEGATIVE { (POSITIVE as f64) * 1.5f64 } else { ZERO as f64 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut s: state = unsafe { initial };
// CHECK-NEXT:     let mut steps: i32 = 0;
// CHECK-NEXT:     let wide: u64 = BAD as u64;
// CHECK-NEXT:     let packed: u8 = LARGE;
// CHECK-NEXT:     let byte: u8 = TINY;
// CHECK-NEXT:     while step(&mut s) != 0 {
// CHECK-NEXT:         steps += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %lu %d %d\n".as_ptr(),
// CHECK-NEXT:             steps,
// CHECK-NEXT:             (s.mode == BAD || s.mode == DONE) as i32,
// CHECK-NEXT:             wide,
// CHECK-NEXT:             packed as i32,
// CHECK-NEXT:             byte as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         classify(-2i32),
// CHECK-NEXT:         classify(-1i32),
// CHECK-NEXT:         classify(2i32),
// CHECK-NEXT:         classify(200i32)
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         shadowed(1i32),
// CHECK-NEXT:         local_kinds(),
// CHECK-NEXT:         conflicting_a(),
// CHECK-NEXT:         conflicting_b()
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %d %d %.1f\n".as_ptr(),
// CHECK-NEXT:             table.0[0],
// CHECK-NEXT:             table.0[1],
// CHECK-NEXT:             table.0[2],
// CHECK-NEXT:             table.0[3],
// CHECK-NEXT:             scaled(NEGATIVE),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("{}", 2 + (core::mem::size_of::<[i32; 4]>() as i32) / (SLOTS as i32));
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
