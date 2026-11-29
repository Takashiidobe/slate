#include <stdio.h>

struct node {
  int val;
  struct node *prev;
  unsigned bits : 3;
  int items[4];
};

static int global = 1;
static int calls;
static int storage[4];

static int bump(void) { return ++global; }

static int *where(int index) {
  calls = calls * 10 + index;
  return &storage[index];
}

static void address(struct node *cur) { cur->prev->val += 10; }

static void element(struct node *cur, int i) { cur->prev->items[i] -= 4; }

static void promoted(signed char *c) { *c += 1; }

static void bit_field(struct node *n) {
  n->bits += 3;
  ++n->bits;
}

static void volatile_place(volatile int *p) {
  *p += 2;
  ++*p;
}

static void volatile_address(int *volatile *p) { **p += 2; }

static void written_out(int *p) { *p = *p + 2; }

static void captured(void) { global += bump(); }

static void captured_address(struct node *cur) { cur->prev->val += bump(); }

static void effectful_place(void) { *where(1) += 5; }

static void index_effect(int *a, int *at) { a[(*at)++] += 10; }

static void wrapping(unsigned *u) { *u *= 3u; }

static void floating(float *f) { *f *= 1.5; }

static void shifted(int *p) {
  *p <<= 2;
  *p |= 1;
}

static void moved(const char **p) {
  ++*p;
  *p += 2;
  (*p)--;
}

static void self_address(struct node **p) { (*p)->prev->val += (*p)->val; }

static void comma(int *a, int *b) { ++*a, --*b; }

static void comma_volatile(int *a, volatile int *p) { (*a)++, *p; }

static void conditional(int c, int *a, int *b) { c ? ++*a : --*b; }

static int used(int *p) { return *p += 2; }

static int postfix(int *p) { return (*p)--; }

static int prefix(int *p) { return ++*p; }

static int counted(int *a, int n) {
  int sum = 0;
  for (int i = 0; i < n; i++)
    sum += a[i];
  for (int i = 0; i < n; ++i)
    sum -= i;
  for (int i = 0; i < n; i += 1)
    sum ^= a[i];
  return sum;
}

int main(void) {
  struct node a = {1, 0, 6, {1, 2, 3, 4}}, b = {2, &a, 0, {0}};
  struct node *cur = &b;
  address(&b);
  element(&b, 2);
  bit_field(&a);
  captured_address(&b);
  self_address(&cur);
  printf("%d %d %u\n", a.val, a.items[2], a.bits);

  signed char c = 127;
  volatile int v = 1;
  int w = 1;
  int *volatile at_w = &w;
  promoted(&c);
  volatile_place(&v);
  volatile_address(&at_w);
  written_out(&w);
  captured();
  effectful_place();
  printf("%d %d %d %d %d %d\n", c, v, w, global, storage[1], calls);

  int at = 1;
  unsigned u = 4000000000u;
  float f = 3.0f;
  int s = 5;
  const char *text = "abcdef";
  index_effect(storage, &at);
  wrapping(&u);
  floating(&f);
  shifted(&s);
  moved(&text);
  printf("%d %d %u %.2f %d %s\n", storage[1], at, u, f, s, text);

  int x = 3, y = 9;
  comma(&x, &y);
  comma_volatile(&x, &v);
  conditional(1, &x, &y);
  conditional(0, &x, &y);
  int z = prefix(&x);
  printf("%d %d %d %d\n", x, y, z, counted(storage, 4));
  x = 1;
  z = used(&x);
  y = postfix(&x);
  printf("%d %d %d\n", x, y, z);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct node {
// CHECK-NEXT:     val: i32,
// CHECK-NEXT:     prev: *mut node,
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits0U0,
// CHECK-NEXT:     items: [i32; 4],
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
// CHECK-NEXT:         pub bits: u32,
// CHECK-NEXT:         #[bits(5, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut global: i32 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static mut storage: __SlateAlign16<[i32; 4]> = __SlateAlign16(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn bump() -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = (unsafe { global }) + 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         global = [[V_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn r#where(index: i32) -> *mut i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls = calls * 10 + index;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { (core::ptr::addr_of_mut!(storage.0) as *mut i32).offset(index as isize) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn address(cur: *mut node) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*(*cur).prev).val += 10;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn element(cur: *mut node, i: i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *(*(*cur).prev).items.as_mut_ptr().offset(i as isize) -= 4;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn promoted(c: &mut i8) {
// CHECK-NEXT:     *c = ((*c as i32) + 1) as i8;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bit_field(n: *mut node) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*n).__slate_bits_0
// CHECK-NEXT:             .__set_bits((((*n).__slate_bits_0.__get_bits() as i32) + 3) as u32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*n).__slate_bits_0
// CHECK-NEXT:             .__set_bits((((*n).__slate_bits_0.__get_bits() as i32) + 1) as u32)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn volatile_place(p: &mut i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(
// CHECK-NEXT:             p as *mut i32,
// CHECK-NEXT:             core::ptr::read_volatile(p as *mut i32) + 2,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(
// CHECK-NEXT:             p as *mut i32,
// CHECK-NEXT:             core::ptr::read_volatile(p as *mut i32) + 1,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn volatile_address(p: &*mut i32) {
// CHECK-NEXT:     let [[V_0]]: *mut i32 = unsafe {
// CHECK-NEXT:         core::ptr::read_volatile((p as *const *mut i32) as *mut *mut i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_0]] += 2;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn written_out(p: *mut i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *p = *p + 2;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn captured() {
// CHECK-NEXT:     let [[V_0]]: i32 = bump();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         global += [[V_0]];
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn captured_address(cur: *mut node) {
// CHECK-NEXT:     let [[V_0]]: i32 = bump();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*(*cur).prev).val += [[V_0]];
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn effectful_place() {
// CHECK-NEXT:     let [[V_0]]: *mut i32 = r#where(1i32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_0]] += 5;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn index_effect(a: *mut i32, at: &mut i32) {
// CHECK-NEXT:     let [[V_0]]: i32 = *at;
// CHECK-NEXT:     *at = [[V_0]] + 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *a.offset([[V_0]] as isize) += 10;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn wrapping(u: &mut u32) {
// CHECK-NEXT:     *u = (*u).wrapping_mul(3);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn floating(f: &mut f32) {
// CHECK-NEXT:     *f = ((*f as f64) * 1.5f64) as f32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn shifted(p: &mut i32) {
// CHECK-NEXT:     *p <<= 2i32;
// CHECK-NEXT:     *p |= 1;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn moved(p: &mut *const i8) {
// CHECK-NEXT:     *p = unsafe { (*p).add(1) };
// CHECK-NEXT:     *p = unsafe { (*p).add(2) };
// CHECK-NEXT:     *p = unsafe { (*p).sub(1) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn self_address(p: &*mut node) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*(*(*p)).prev).val += (*(*p)).val;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn comma(a: &mut i32, b: &mut i32) {
// CHECK-NEXT:     *a += 1;
// CHECK-NEXT:     *b -= 1;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn comma_volatile(a: &mut i32, p: &i32) {
// CHECK-NEXT:     *a += 1;
// CHECK-NEXT:     unsafe { core::ptr::read_volatile((p as *const i32) as *mut i32) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn conditional(c: i32, a: &mut i32, b: &mut i32) {
// CHECK-NEXT:     if c != 0 {
// CHECK-NEXT:         *a += 1;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         *b -= 1;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn used(p: &mut i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: i32 = *p + 2;
// CHECK-NEXT:     *p = [[V_0]];
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn postfix(p: &mut i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: i32 = *p;
// CHECK-NEXT:     *p = [[V_0]] - 1;
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn prefix(p: &mut i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: i32 = *p + 1;
// CHECK-NEXT:     *p = [[V_0]];
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn counted(a: *mut i32, n: i32) -> i32 {
// CHECK-NEXT:     let mut sum: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         sum += unsafe { *a.offset(i as isize) };
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         sum -= i;
// CHECK-NEXT:     }
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         sum ^= unsafe { *a.offset(i as isize) };
// CHECK-NEXT:     }
// CHECK-NEXT:     sum
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut a: node = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: node = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].val = 1i32;
// CHECK-NEXT:         [[T_0]].prev = core::ptr::null_mut::<node>();
// CHECK-NEXT:         [[T_0]].__slate_bits_0.__set_bits(6u32);
// CHECK-NEXT:         [[T_0]].items = [1i32, 2i32, 3i32, 4i32];
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut b: node = {
// CHECK-NEXT:         let mut [[T_1:__t[0-9]+]]: node = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_1]].val = 2i32;
// CHECK-NEXT:         [[T_1]].prev = core::ptr::addr_of_mut!(a);
// CHECK-NEXT:         [[T_1]].__slate_bits_0.__set_bits(0u32);
// CHECK-NEXT:         [[T_1]].items = [0i32; 4];
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let cur: *mut node = core::ptr::addr_of_mut!(b);
// CHECK-NEXT:     address(core::ptr::addr_of_mut!(b));
// CHECK-NEXT:     element(core::ptr::addr_of_mut!(b), 2i32);
// CHECK-NEXT:     bit_field(core::ptr::addr_of_mut!(a));
// CHECK-NEXT:     captured_address(core::ptr::addr_of_mut!(b));
// CHECK-NEXT:     self_address(&cur);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %u\n".as_ptr(),
// CHECK-NEXT:             a.val,
// CHECK-NEXT:             a.items[2],
// CHECK-NEXT:             a.__slate_bits_0.__get_bits() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut c: i8 = 127;
// CHECK-NEXT:     let mut v: i32 = 1;
// CHECK-NEXT:     let mut w: i32 = 1;
// CHECK-NEXT:     let at_w: *mut i32 = core::ptr::addr_of_mut!(w);
// CHECK-NEXT:     promoted(&mut c);
// CHECK-NEXT:     volatile_place(&mut v);
// CHECK-NEXT:     volatile_address(&at_w);
// CHECK-NEXT:     written_out(core::ptr::addr_of_mut!(w));
// CHECK-NEXT:     captured();
// CHECK-NEXT:     effectful_place();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {} {} {}",
// CHECK-NEXT:         c as i32,
// CHECK-NEXT:         unsafe { core::ptr::read_volatile(core::ptr::addr_of!(v)) },
// CHECK-NEXT:         w,
// CHECK-NEXT:         unsafe { global },
// CHECK-NEXT:         unsafe { storage.0[1] },
// CHECK-NEXT:         unsafe { calls }
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut at: i32 = 1;
// CHECK-NEXT:     let mut u: u32 = 4000000000;
// CHECK-NEXT:     let mut f: f32 = 3.0f32;
// CHECK-NEXT:     let mut s: i32 = 5;
// CHECK-NEXT:     let mut text: *const i8 = c"abcdef".as_ptr();
// CHECK-NEXT:     index_effect(unsafe { core::ptr::addr_of_mut!(storage.0) as *mut i32 }, &mut at);
// CHECK-NEXT:     wrapping(&mut u);
// CHECK-NEXT:     floating(&mut f);
// CHECK-NEXT:     shifted(&mut s);
// CHECK-NEXT:     moved(&mut text);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %u %.2f %d %s\n".as_ptr(),
// CHECK-NEXT:             storage.0[1],
// CHECK-NEXT:             at,
// CHECK-NEXT:             u,
// CHECK-NEXT:             f as f64,
// CHECK-NEXT:             s,
// CHECK-NEXT:             text,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut x: i32 = 3;
// CHECK-NEXT:     let mut y: i32 = 9;
// CHECK-NEXT:     comma(&mut x, &mut y);
// CHECK-NEXT:     comma_volatile(&mut x, &v);
// CHECK-NEXT:     conditional(1i32, &mut x, &mut y);
// CHECK-NEXT:     conditional(0i32, &mut x, &mut y);
// CHECK-NEXT:     let mut z: i32 = prefix(&mut x);
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         x,
// CHECK-NEXT:         y,
// CHECK-NEXT:         z,
// CHECK-NEXT:         counted(unsafe { core::ptr::addr_of_mut!(storage.0) as *mut i32 }, 4i32)
// CHECK-NEXT:     );
// CHECK-NEXT:     x = 1;
// CHECK-NEXT:     z = used(&mut x);
// CHECK-NEXT:     y = postfix(&mut x);
// CHECK-NEXT:     println!("{} {} {}", x, y, z);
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
