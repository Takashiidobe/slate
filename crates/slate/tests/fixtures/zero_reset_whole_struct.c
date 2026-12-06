#include <stdio.h>
#include <string.h>

struct text {
  char *z;
  int n;
  unsigned char err;
};

struct check {
  void *owner;
  struct text msg;
  int pages;
  long counts[2];
};

struct pair {
  char tag;
  int value;
};

static void note(struct text *t, int n) {
  t->n += n;
  if (t->z == 0) t->err = 1;
}

static int total(struct check *c) {
  note(&c->msg, 2);
  return c->pages + c->msg.n + (int)c->counts[1] + (c->owner == 0) + c->msg.err;
}

static int nested(struct check *c, int depth) {
  if (depth > 0) return nested(c, depth - 1);
  return total(c);
}

static int same_bytes(struct pair *a, struct pair *b) {
  return memcmp(a, b, sizeof *a) == 0;
}

static int whole(int k) {
  struct check c;
  memset(&c, 0, sizeof(c));
  c.pages = k;
  return nested(&c, 2);
}

static int reset(int k) {
  struct check c;
  memset(&c, 0, sizeof c);
  c.pages = 9;
  c.counts[1] = 4;
  if (k) memset(&c, 0, sizeof c);
  return total(&c);
}

static int partial(void) {
  struct check c;
  memset(&c, 0, sizeof c);
  c.pages = 3;
  memset(&c, 0, 8);
  return total(&c);
}

static int compared(void) {
  struct pair a, b;
  memset(&a, 0, sizeof a);
  memset(&b, 0, sizeof b);
  a.tag = 1;
  a.value = 2;
  b.tag = 1;
  b.value = 2;
  return same_bytes(&a, &b);
}

static int copied(void) {
  struct pair a, b;
  memset(&a, 0, sizeof a);
  a.value = 7;
  b = a;
  return memcmp(&a, &b, sizeof a) == 0 ? b.value : -1;
}

static int bytes(void) {
  struct pair a;
  memset(&a, 0, sizeof(struct pair));
  a.tag = 5;
  unsigned char *raw = (unsigned char *)&a;
  return raw[0] + raw[1] + raw[2] + raw[3];
}

int main(void) {
  printf("%d %d %d %d %d %d %d\n", whole(5), reset(0), reset(1), partial(), compared(),
         copied(), bytes());
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct text {
// CHECK-NEXT:     z: *mut i8,
// CHECK-NEXT:     n: i32,
// CHECK-NEXT:     err: u8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl text {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         z: core::ptr::null_mut::<i8>(),
// CHECK-NEXT:         n: 0i32,
// CHECK-NEXT:         err: 0u8,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct check {
// CHECK-NEXT:     owner: *mut (),
// CHECK-NEXT:     msg: text,
// CHECK-NEXT:     pages: i32,
// CHECK-NEXT:     counts: [i64; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl check {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         owner: core::ptr::null_mut::<()>(),
// CHECK-NEXT:         msg: text::ZERO,
// CHECK-NEXT:         pages: 0i32,
// CHECK-NEXT:         counts: [0i64; 2],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct pair {
// CHECK-NEXT:     tag: i8,
// CHECK-NEXT:     value: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl pair {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         tag: 0i8,
// CHECK-NEXT:         value: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::memcmp;
// CHECK-EMPTY:
// CHECK-NEXT: fn note(t: &mut text, n: i32) {
// CHECK-NEXT:     (*t).n += n;
// CHECK-NEXT:     if (*t).z.is_null() {
// CHECK-NEXT:         (*t).err = 1;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn total(c: &mut check) -> i32 {
// CHECK-NEXT:     note(&mut (*c).msg, 2i32);
// CHECK-NEXT:     (*c).pages + (*c).msg.n + unsafe { *(*c).counts.as_mut_ptr().add(1) as i32 }
// CHECK-NEXT:         + ((*c).owner.is_null() as i32) + ((*c).msg.err as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nested(c: &mut check, depth: i32) -> i32 {
// CHECK-NEXT:     if depth > 0 {
// CHECK-NEXT:         return {
// CHECK-NEXT:             let [[T_0:__t[0-9]+]] = depth - 1;
// CHECK-NEXT:             nested(c, [[T_0]])
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     total(c)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn same_bytes(a: &pair, b: &pair) -> i32 {
// CHECK-NEXT:     ((unsafe {
// CHECK-NEXT:         memcmp(
// CHECK-NEXT:             ((a as *const pair) as *mut pair) as *const core::ffi::c_void,
// CHECK-NEXT:             ((b as *const pair) as *mut pair) as *const core::ffi::c_void,
// CHECK-NEXT:             (core::mem::size_of::<pair>() as u64) as usize,
// CHECK-NEXT:         ) as i32
// CHECK-NEXT:     }) == 0) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn whole(k: i32) -> i32 {
// CHECK-NEXT:     let mut c: check = check::ZERO;
// CHECK-NEXT:     c.pages = k;
// CHECK-NEXT:     nested(&mut c, 2i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn reset(k: i32) -> i32 {
// CHECK-NEXT:     let mut c: check = check::ZERO;
// CHECK-NEXT:     c.pages = 9;
// CHECK-NEXT:     c.counts[1] = 4;
// CHECK-NEXT:     if k != 0 {
// CHECK-NEXT:         c = check::ZERO;
// CHECK-NEXT:     }
// CHECK-NEXT:     total(&mut c)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn partial() -> i32 {
// CHECK-NEXT:     let mut c: check = check::ZERO;
// CHECK-NEXT:     c.pages = 3;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(core::ptr::addr_of_mut!(c) as *mut u8, 0u8, 8 as usize)
// CHECK-NEXT:     };
// CHECK-NEXT:     total(&mut c)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn compared() -> i32 {
// CHECK-NEXT:     let mut a: pair = pair::ZERO;
// CHECK-NEXT:     let mut b: pair = pair::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(a) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<pair>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(b) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<pair>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     a.tag = 1;
// CHECK-NEXT:     a.value = 2;
// CHECK-NEXT:     b.tag = 1;
// CHECK-NEXT:     b.value = 2;
// CHECK-NEXT:     same_bytes(&a, &b)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn copied() -> i32 {
// CHECK-NEXT:     let mut a: pair = pair::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(a) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<pair>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     a.value = 7;
// CHECK-NEXT:     let mut b: pair = a;
// CHECK-NEXT:     if (unsafe {
// CHECK-NEXT:         memcmp(
// CHECK-NEXT:             core::ptr::addr_of_mut!(a) as *const core::ffi::c_void,
// CHECK-NEXT:             core::ptr::addr_of_mut!(b) as *const core::ffi::c_void,
// CHECK-NEXT:             (core::mem::size_of::<pair>() as u64) as usize,
// CHECK-NEXT:         ) as i32
// CHECK-NEXT:     }) == 0 {
// CHECK-NEXT:         b.value
// CHECK-NEXT:     } else {
// CHECK-NEXT:         -1
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bytes() -> i32 {
// CHECK-NEXT:     let mut a: pair = pair::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(a) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<pair>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     a.tag = 5;
// CHECK-NEXT:     let raw: *mut u8 = core::ptr::addr_of_mut!(a) as *mut u8;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*raw.add(0) as i32) + (*raw.add(1) as i32) + (*raw.add(2) as i32)
// CHECK-NEXT:             + (*raw.add(3) as i32)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {} {} {} {}",
// CHECK-NEXT:         whole(5i32),
// CHECK-NEXT:         reset(0i32),
// CHECK-NEXT:         reset(1i32),
// CHECK-NEXT:         partial(),
// CHECK-NEXT:         compared(),
// CHECK-NEXT:         copied(),
// CHECK-NEXT:         bytes()
// CHECK-NEXT:     );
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
