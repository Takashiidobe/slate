#include <stdio.h>
#include <string.h>

struct R {
  int n;
  int m;
};

#define ID(x) (x)
#define GET(p) ((p)->n)
#define SET(p, v) ((p)->n = (v))
#define CHECK(p) ((void)((p)->n))
#define BOTH(p) ((p)->n + (p)->m)
#define HAS(p) ((p) != 0)
#define AT(a, i) ((a)[i])
#define FIRST(a) (*(a))
#define OUTER(p) (GET(p) + 1)
#define PICK(a, b) ((a)->n > (b)->n ? (a) : (b))
#define ADDR(x) (&(x))
#define PICK_ADDR(c, a, b) ((c) ? &(a) : &(b))
#define SWAP(p)                                                                \
  do {                                                                         \
    int t = (p)->n;                                                            \
    (p)->n = (p)->m;                                                           \
    (p)->m = t;                                                                \
  } while (0)
#define ADD_LOCAL(out, p)                                                      \
  do {                                                                         \
    const struct R *q = (p);                                                   \
    (out) += q->n + q->m;                                                      \
  } while (0)
#define NEXT(p) ((p)++)
#define CLEAR(x) memset(&(x), 0, sizeof(x))
#define VIA(x) (((struct R *)&(x))->n)
#define RETURN(p)                                                              \
  do {                                                                         \
    return (p);                                                                \
  } while (0)

static int inside(const struct R *r) { return ID(r->n) + 1; }

static int get(const struct R *r) { return GET(r) + 1; }

static int check(const struct R *r) {
  CHECK(r);
  return r->m;
}

static void set(struct R *r) { SET(r, 3); }

static int both(const struct R *r) { return BOTH(r); }

static void swap(struct R *r) { SWAP(r); }

static int nested(const struct R *r) { return OUTER(r); }

static int wrapped(const struct R *r) { return ID(r)->m; }

static int tested(const struct R *r) { return ID(r) ? r->n : 0; }

static int maybe(const struct R *r) { return HAS(r) ? GET(r) : -1; }

static int maybe_branch(const struct R *r) {
  if (!r)
    return -2;
  return GET(r) + BOTH(r);
}

static int slice(const int *a, int n) {
  int s = 0;
  for (int i = 0; i < n; i++)
    s += AT(a, i);
  return s;
}

static int slice_offset(const int *a, int n) {
  int s = 0;
  for (int i = 0; i < n; i++)
    s += FIRST(a + i);
  return s;
}

static void fill(int *a, int n) {
  for (int i = 0; i < n; i++)
    AT(a, i) = i * 2;
}

static int plain(const struct R *r) { return r->n; }

static int other(const struct R *r) { return r->m; }

static int forward(const struct R *r) { return plain(ID(r)); }

static int larger(const struct R *a, const struct R *b) {
  return plain(PICK(a, b));
}

static int add_local(const struct R *r) {
  int out = 0;
  ADD_LOCAL(out, r);
  return out;
}

static int nested_pick(const struct R *a, const struct R *b) {
  return plain(PICK(ID(a), b));
}

static int maybe_pick(const struct R *a, const struct R *b) {
  return maybe(PICK(a, b)) + maybe(ID(a));
}

static int cast_test(const struct R *r) {
  return HAS((const void *)r) ? r->m : -3;
}

static const struct R *same(const struct R *r) { return r; }

static const struct R *same_macro(const struct R *r) { return ID(r); }

static const int *element_macro(const int *a) { return &ID(a)[1]; }

static const struct R *same_body(const struct R *r) { RETURN(r); }

static int raw_returns(const struct R *r) {
  return GET(same(r)) + ID(same(r))->m + same_body(r)->m;
}

static int pair_sum(const int *a, int n) {
  int s = 0;
  for (int i = 0; i < n; i++)
    s += a[i];
  return s;
}

static int local(const struct R *r) {
  const struct R *p = ID(r);
  return GET(p) + p->m;
}

static void bump(struct R *r) {
  r->n++;
  SET(r, GET(r) + r->m);
  set(ID(r));
}

static int one_past(const int *a, int n) {
  int s = 0;
  for (const int *p = a, *e = ADDR(a[n]); p != e; p++)
    s += *p;
  return s;
}

static int via(struct R *r) { return VIA(*r); }

static int maybe_via(struct R *r) { return r ? VIA(*r) : -4; }

static void clear(struct R *r) {
  CLEAR(*r);
  r->m = 6;
}

static const struct R *saved;

static int shared_raw(const struct R *r) {
  saved = r;
  return GET(r) + BOTH(r);
}

static int moved(const struct R *r) {
  NEXT(r);
  return r->n;
}

int main(void) {
  struct R a = {1, 2};
  struct R b = {5, 7};
  struct R kept = {11, 13};
  int zs[3] = {7, 8, 9};
  struct R returned = {31, 37};
  struct R lent = {41, 43};
  struct R pair[2] = {{17, 19}, {23, 29}};
  int xs[4] = {1, 2, 3, 4};
  int ys[3] = {0};

  printf("%d %d %d\n", inside(&a), get(&a), check(&a));
  set(&a);
  swap(&a);
  printf("%d %d %d %d\n", both(&a), nested(&a), wrapped(&a), tested(&a));
  printf("%d %d %d %d\n", maybe(&a), maybe(0), maybe_branch(&a),
         maybe_branch(0));
  fill(ys, 3);
  printf("%d %d %d\n", slice(xs, 4), slice_offset(xs, 4), slice(ys, 3));
  printf("%d %d %d\n", forward(&a), larger(&a, &b), add_local(&b));
  printf("%d %d\n", other(ADDR(a)), other(PICK_ADDR(xs[0] > 1, a, b)));
  printf("%d %d %d\n", nested_pick(&a, &b), maybe_pick(&a, &b),
         cast_test(&a) + cast_test(0));
  printf("%d %d %d\n", raw_returns(&returned), same_macro(&lent)->n,
         *element_macro(xs));
  printf("%d %d %d\n", pair_sum(ID(xs), 2), pair_sum(ID(xs), 4), local(&b));
  bump(&b);
  printf("%d %d\n", b.n, b.m);
  printf("%d %d %d %d\n", one_past(zs, 3), via(&a), maybe_via(&a),
         maybe_via(0));
  clear(&b);
  printf("%d %d\n", b.n, b.m);
  printf("%d %d %d\n", shared_raw(&kept), saved->m, moved(pair));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! ADDR {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         core::ptr::addr_of!($x)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! ADD_LOCAL {
// CHECK-NEXT:     ($out:expr, $p:expr) => {
// CHECK-NEXT:         let q: *const R = $p;
// CHECK-NEXT:         $out += unsafe { (*q).n + (*q).m };
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! AT {
// CHECK-NEXT:     ($a:expr, $i:expr) => {
// CHECK-NEXT:         unsafe { *$a.offset(($i) as isize) }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! BOTH {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         unsafe { (*$p).n + (*$p).m }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CHECK {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         unsafe { (*$p).n };
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CLEAR {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::ptr::write_bytes(
// CHECK-NEXT:                 ((core::ptr::addr_of_mut!($x) as *mut ()) as *mut core::ffi::c_void)
// CHECK-NEXT:                     as *mut u8,
// CHECK-NEXT:                 (0i32 as i32) as u8,
// CHECK-NEXT:                 ((core::mem::size_of::<R>() as u64) as usize) as usize,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! FIRST {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         unsafe { *$a }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! GET {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         unsafe { (*$p).n }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! HAS {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         !$p.is_null()
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! ID {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         $x
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! NEXT {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         $p = unsafe { $p.add(1) };
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OUTER {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         GET!($p) + 1
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RETURN {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         {
// CHECK-NEXT:             return $p;
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SET {
// CHECK-NEXT:     ($p:expr, $v:expr) => {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             (*$p).n = $v;
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SWAP {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         let t: i32 = unsafe { (*$p).n };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             (*$p).n = (*$p).m;
// CHECK-NEXT:             (*$p).m = t;
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! VIA {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         unsafe { (*core::ptr::addr_of_mut!($x)).n }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct R {
// CHECK-NEXT:     n: i32,
// CHECK-NEXT:     m: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: fn inside(r: &R) -> i32 {
// CHECK-NEXT:     ID!((*r).n) + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn get(r: &R) -> i32 {
// CHECK-NEXT:     GET!(r as *const R) + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn check(r: &R) -> i32 {
// CHECK-NEXT:     CHECK!(r as *const R);
// CHECK-NEXT:     (*r).m
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn set(r: &mut R) {
// CHECK-NEXT:     SET!(r as *mut R, 3i32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn both(r: &R) -> i32 {
// CHECK-NEXT:     BOTH!(r as *const R)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn swap(r: &mut R) {
// CHECK-NEXT:     SWAP!(r as *mut R);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nested(r: &R) -> i32 {
// CHECK-NEXT:     OUTER!(r as *const R)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn wrapped(r: &R) -> i32 {
// CHECK-NEXT:     unsafe { (*ID!(r as *const R)).m }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn tested(r: &R) -> i32 {
// CHECK-NEXT:     if !ID!(r as *const R).is_null() { (*r).n } else { 0 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn maybe(r: Option<&R>) -> i32 {
// CHECK-NEXT:     if HAS!(r.map_or(core::ptr::null::<R>(), |r| r as *const R)) {
// CHECK-NEXT:         GET!(r.map_or(core::ptr::null::<R>(), |r| r as *const R))
// CHECK-NEXT:     } else {
// CHECK-NEXT:         -1
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn maybe_branch(r: Option<&R>) -> i32 {
// CHECK-NEXT:     let Some(r) = r else {
// CHECK-NEXT:         return -2;
// CHECK-NEXT:     };
// CHECK-NEXT:     GET!(r as *const R) + BOTH!(r as *const R)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn slice(a: *const i32, n: i32) -> i32 {
// CHECK-NEXT:     let mut s: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         s += AT!(a, i);
// CHECK-NEXT:     }
// CHECK-NEXT:     s
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn slice_offset(a: &[i32]) -> i32 {
// CHECK-NEXT:     let n: i32 = a.len() as i32;
// CHECK-NEXT:     let mut s: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         s += unsafe { FIRST!(a.as_ptr().offset(i as isize)) };
// CHECK-NEXT:     }
// CHECK-NEXT:     s
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn fill(a: &mut [i32]) {
// CHECK-NEXT:     let n: i32 = a.len() as i32;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         a[i as usize] = i * 2;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn plain(r: &R) -> i32 {
// CHECK-NEXT:     (*r).n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn other(r: &R) -> i32 {
// CHECK-NEXT:     (*r).m
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn forward(r: &R) -> i32 {
// CHECK-NEXT:     plain(r)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn larger(a: &R, b: &R) -> i32 {
// CHECK-NEXT:     plain(if (*a).n > (*b).n { a } else { b })
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn add_local(r: &R) -> i32 {
// CHECK-NEXT:     let mut out: i32 = 0;
// CHECK-NEXT:     ADD_LOCAL!(out, r as *const R);
// CHECK-NEXT:     out
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nested_pick(a: &R, b: &R) -> i32 {
// CHECK-NEXT:     plain(if (*a).n > (*b).n { a } else { b })
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn maybe_pick(a: &R, b: &R) -> i32 {
// CHECK-NEXT:     maybe(if (*a).n > (*b).n { Some(a) } else { Some(b) }) + maybe(Some(a))
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn cast_test(r: Option<&R>) -> i32 {
// CHECK-NEXT:     if HAS!(r.map_or(core::ptr::null::<R>(), |r| r as *const R) as *const ()) {
// CHECK-NEXT:         (*r.unwrap()).m
// CHECK-NEXT:     } else {
// CHECK-NEXT:         -3
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn same(r: *const R) -> *const R {
// CHECK-NEXT:     r
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn same_macro(r: &R) -> &R {
// CHECK-NEXT:     r
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn element_macro(a: &[i32]) -> &i32 {
// CHECK-NEXT:     &a[1]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn same_body(r: *const R) -> *const R {
// CHECK-NEXT:     RETURN!(r)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn raw_returns(r: *const R) -> i32 {
// CHECK-NEXT:     GET!(same(r)) + unsafe { (*ID!(same(r))).m } + unsafe { (*same_body(r)).m }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pair_sum(a: &[i32]) -> i32 {
// CHECK-NEXT:     let n: i32 = a.len() as i32;
// CHECK-NEXT:     let mut s: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         s += a[i as usize];
// CHECK-NEXT:     }
// CHECK-NEXT:     s
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn local(r: &R) -> i32 {
// CHECK-NEXT:     let p: &R = r;
// CHECK-NEXT:     GET!(p as *const R) + (*p).m
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bump(r: &mut R) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*r).n += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     SET!(r as *mut R, GET!(r as *mut R) + (*r).m);
// CHECK-NEXT:     set(r);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn one_past(a: &[i32]) -> i32 {
// CHECK-NEXT:     let n: i32 = a.len() as i32;
// CHECK-NEXT:     let mut s: i32 = 0;
// CHECK-NEXT:     let mut p: *const i32 = a.as_ptr();
// CHECK-NEXT:     let e: *const i32 = unsafe { ADDR!(*a.as_ptr().offset(n as isize)) };
// CHECK-NEXT:     while p != e {
// CHECK-NEXT:         s += unsafe { *p };
// CHECK-NEXT:         p = unsafe { p.add(1) };
// CHECK-NEXT:     }
// CHECK-NEXT:     s
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn via(r: &R) -> i32 {
// CHECK-NEXT:     unsafe { VIA!(*((r as *const R) as *mut R)) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn maybe_via(r: Option<&R>) -> i32 {
// CHECK-NEXT:     if let Some(r) = r { unsafe { VIA!(*((r as *const R) as *mut R)) } } else { -4 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn clear(r: &mut R) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         CLEAR!(*(r as *mut R));
// CHECK-NEXT:     }
// CHECK-NEXT:     (*r).m = 6;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut saved: *const R = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn shared_raw(r: *const R) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         saved = r;
// CHECK-NEXT:     }
// CHECK-NEXT:     GET!(r) + BOTH!(r)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn moved(mut r: *const R) -> i32 {
// CHECK-NEXT:     NEXT!(r);
// CHECK-NEXT:     unsafe { (*r).n }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut a: R = R { n: 1, m: 2 };
// CHECK-NEXT:     let mut b: R = R { n: 5, m: 7 };
// CHECK-NEXT:     let mut kept: R = R { n: 11, m: 13 };
// CHECK-NEXT:     let zs: [i32; 3] = [7, 8, 9];
// CHECK-NEXT:     let mut returned: R = R { n: 31, m: 37 };
// CHECK-NEXT:     let lent: R = R { n: 41, m: 43 };
// CHECK-NEXT:     let mut pair: __SlateAlign16<[R; 2]> = __SlateAlign16(
// CHECK-NEXT:         [R { n: 17, m: 19 }, R { n: 23, m: 29 }],
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut xs: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-NEXT:     let mut ys: [i32; 3] = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: [i32; 3] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]][0] = 0i32;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     println!("{} {} {}", inside(&a), get(&a), check(&a));
// CHECK-NEXT:     set(&mut a);
// CHECK-NEXT:     swap(&mut a);
// CHECK-NEXT:     println!("{} {} {} {}", both(&a), nested(&a), wrapped(&a), tested(&a));
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         maybe(Some(&a)),
// CHECK-NEXT:         maybe(None),
// CHECK-NEXT:         maybe_branch(Some(&a)),
// CHECK-NEXT:         maybe_branch(None)
// CHECK-NEXT:     );
// CHECK-NEXT:     fill(ys.as_mut_slice());
// CHECK-NEXT:     let __slate_printf_arg0 = slice(xs.0.as_mut_ptr() as *const i32, 4i32);
// CHECK-NEXT:     let __slate_printf_arg2 = slice(ys.as_mut_ptr() as *const i32, 3i32);
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         __slate_printf_arg0,
// CHECK-NEXT:         slice_offset(xs.0.as_slice()),
// CHECK-NEXT:         __slate_printf_arg2
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{} {} {}", forward(&a), larger(&a, &b), add_local(&b));
// CHECK-NEXT:     println!("{} {}", other(&a), other(if xs.0[0] > 1 { &a } else { &b }));
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         nested_pick(&a, &b),
// CHECK-NEXT:         maybe_pick(&a, &b),
// CHECK-NEXT:         cast_test(Some(&a)) + cast_test(None)
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         raw_returns(core::ptr::addr_of_mut!(returned) as *const R),
// CHECK-NEXT:         (*same_macro(&lent)).n,
// CHECK-NEXT:         *element_macro(xs.0.as_slice())
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         pair_sum(&xs.0[0usize..2usize]),
// CHECK-NEXT:         pair_sum(xs.0.as_slice()),
// CHECK-NEXT:         local(&b)
// CHECK-NEXT:     );
// CHECK-NEXT:     bump(&mut b);
// CHECK-NEXT:     println!("{} {}", b.n, b.m);
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         one_past(zs.as_slice()),
// CHECK-NEXT:         via(&a),
// CHECK-NEXT:         maybe_via(Some(&a)),
// CHECK-NEXT:         maybe_via(None)
// CHECK-NEXT:     );
// CHECK-NEXT:     clear(&mut b);
// CHECK-NEXT:     println!("{} {}", b.n, b.m);
// CHECK-NEXT:     let __slate_printf_arg2 = moved(pair.0.as_mut_ptr() as *const R);
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         shared_raw(core::ptr::addr_of_mut!(kept) as *const R),
// CHECK-NEXT:         unsafe { (*saved).m },
// CHECK-NEXT:         __slate_printf_arg2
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
