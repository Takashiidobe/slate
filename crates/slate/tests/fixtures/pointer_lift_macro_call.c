#include <stdio.h>

struct R {
  int n;
  int k;
};

struct G {
  long a;
  struct R r;
};

#define ID(x) (x)
#define CALL(p) read((p))
#define SET(p, v) set((p), (v))
#define ADD(p, v)                                                              \
  do {                                                                         \
    int t = (v);                                                               \
    set((p), read(p) + t);                                                     \
  } while (0)
#define FIELD(g) set(&(g)->r, 3)
#define PART(g) read(&(g)->r)
#define OBJECT(x) set(&(x), 9)
#define ELEMENT(a) element(&(a)[1])
#define MAYBE(p) maybe(p)
#define MAYBE_SET(p) maybe_set(p)
#define INNER(p) read(ID(p))
#define OUTER(p) (CALL(p) + 1)
#define SAME(p) (same(p)->k)
#define COPY(to, from) copy((to), (from))
#define EITHER(c, a, b) read((c) ? (a) : (b))
#define SUM(a, n) sum((a), (n))
#define CAST(p) write_cast((struct R *)(p), 12)
#define VARIADIC(...) set(__VA_ARGS__)
#define CAPTURE() captured(r)
#define RAW(p) shared(p)
#define FIRST(p) first(p)

static int read(const struct R *r) { return r->n; }

static void set(struct R *r, int v) { r->n = v; }

static int element(const struct R *r) { return r->n; }

static int maybe(const struct R *r) { return r ? r->n : -1; }

static int maybe_set(struct R *r) {
  if (!r)
    return -2;
  r->n++;
  return r->n;
}

static const struct R *same(const struct R *r) { return r; }

static void copy(struct R *to, const struct R *from) {
  to->n = from->n;
  to->k = from->k + 1;
}

static int sum(const int *a, int n) {
  int s = 0;
  for (int i = 0; i < n; i++)
    s += a[i];
  return s;
}

static void write_cast(struct R *r, int v) { r->n = v; }

static int captured(const struct R *r) { return r->n; }

static int first(const int *p) { return *p; }

static const struct R *saved;

static int shared(const struct R *r) { return r->k; }

static int local(void) {
  struct R a = {1, 2};
  SET(&a, 4);
  return CALL(&a);
}

static int lifted(struct R *p) {
  SET(p, 5);
  SET(p, p->n + CALL(p));
  ADD(p, p->k);
  return CALL(p) + INNER(p) + OUTER(p) + read(p);
}

static int returned(const struct R *p) { return SAME(p); }

static int fields(struct G *g) {
  FIELD(g);
  return PART(g) + CALL(&g->r);
}

static int objects(void) {
  struct R x = {1, 2};
  OBJECT(x);
  return x.n + CALL(ID(&x));
}

static int elements(void) {
  struct R xs[2] = {{3, 4}, {5, 6}};
  return ELEMENT(xs);
}

static int nullable(struct R *p) {
  return MAYBE(p) + MAYBE_SET(p) + MAYBE(0) + MAYBE_SET((struct R *)0);
}

static int copies(void) {
  struct R a = {1, 2};
  struct R b = {3, 4};
  COPY(&a, &b);
  return a.n * 10 + a.k + EITHER(a.n > 2, &a, &b);
}

static int cast(const struct R *p) {
  CAST(p);
  return p->n;
}

static int capture(const struct R *r) { return CAPTURE(); }

static int unwritten(void) {
  struct R a = {1, 2};
  struct R b = {3, 4};
  struct R c = {5, 6};
  int xs[2] = {7, 8};
  return CALL(&a) + CALL(ID(&b)) + read(ID(&c)) + FIRST((const int *)xs);
}

static int raw(const struct R *r) {
  saved = r;
  return RAW(r);
}

static int variadic(void) {
  struct R a = {1, 2};
  VARIADIC(&a, CALL(&a) + 6);
  return CALL(&a);
}

int main(void) {
  struct R b = {3, 4};
  struct R d = {5, 6};
  struct R e = {7, 8};
  struct R f = {9, 10};
  struct R h = {11, 12};
  struct R kept = {13, 14};
  struct G c = {1, {2, 3}};
  int xs[3] = {1, 2, 3};
  printf("%d %d %d\n", local(), lifted(&b), fields(&c));
  printf("%d %d\n", objects(), elements());
  printf("%d\n", nullable(&e));
  printf("%d\n", nullable(0));
  printf("%d %d %d\n", copies(), cast(&d), capture(&f));
  printf("%d %d %d\n", returned(&h), raw(&kept), saved->n);
  printf("%d %d %d\n", variadic(), SUM(xs, 3), unwritten());
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! ADD {
// CHECK-NEXT:     ($p:expr, $v:expr) => {
// CHECK-NEXT:         let t: i32 = $v;
// CHECK-NEXT:         {
// CHECK-NEXT:             let __t = read(unsafe { &(*$p) }) + t;
// CHECK-NEXT:             set(unsafe { &mut (*$p) }, __t)
// CHECK-NEXT:         };
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CALL {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         read(unsafe { &(*$p) })
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CAPTURE {
// CHECK-NEXT:     ($r:expr) => {
// CHECK-NEXT:         captured($r)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CAST {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         write_cast(unsafe { &mut (*(($p) as *mut R)) }, 12i32);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! COPY {
// CHECK-NEXT:     ($to:expr, $from:expr) => {
// CHECK-NEXT:         unsafe { copy(&mut (*$to), &(*$from)) };
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! EITHER {
// CHECK-NEXT:     ($c:expr, $a:expr, $b:expr) => {
// CHECK-NEXT:         read(unsafe { if $c { &(*$a) } else { &(*$b) } })
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! ELEMENT {
// CHECK-NEXT:     ($a:expr) => {
// CHECK-NEXT:         element(&$a[1usize])
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! FIELD {
// CHECK-NEXT:     ($g:expr) => {
// CHECK-NEXT:         set(unsafe { &mut (*$g).r }, 3i32);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! FIRST {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         first(unsafe { &(*$p) })
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! ID {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         $x
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! INNER {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         read(unsafe { &(*$p) })
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! MAYBE_SET {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         maybe_set(unsafe { (($p) as *mut R).as_mut() })
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! MAYBE {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         maybe(unsafe { (($p) as *const R).as_ref() })
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! MAYBE__2 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         maybe(None)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OBJECT {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         set(&mut $x, 9i32);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! OUTER {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         CALL!($p) + 1
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! PART {
// CHECK-NEXT:     ($g:expr) => {
// CHECK-NEXT:         read(unsafe { &(*$g).r })
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! RAW {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         shared($p)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SAME {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         (*same(unsafe { &(*$p) })).k
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SET {
// CHECK-NEXT:     ($p:expr, $v:expr) => {
// CHECK-NEXT:         {
// CHECK-NEXT:             let __t = $v;
// CHECK-NEXT:             set(unsafe { &mut (*$p) }, __t)
// CHECK-NEXT:         };
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SUM {
// CHECK-NEXT:     ($a:expr, $n:expr) => {
// CHECK-NEXT:         sum(($a) as *const i32, $n)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! VARIADIC {
// CHECK-NEXT:     ($__VA_ARGS____0:expr, $__VA_ARGS____1:expr) => {
// CHECK-NEXT:         {
// CHECK-NEXT:             let __t = $__VA_ARGS____1;
// CHECK-NEXT:             set(unsafe { &mut (*$__VA_ARGS____0) }, __t)
// CHECK-NEXT:         };
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct R {
// CHECK-NEXT:     n: i32,
// CHECK-NEXT:     k: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct G {
// CHECK-NEXT:     a: i64,
// CHECK-NEXT:     r: R,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: fn read(r: &R) -> i32 {
// CHECK-NEXT:     (*r).n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn set(r: &mut R, v: i32) {
// CHECK-NEXT:     (*r).n = v;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn element(r: &R) -> i32 {
// CHECK-NEXT:     (*r).n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn maybe(r: Option<&R>) -> i32 {
// CHECK-NEXT:     if let Some(r) = r { (*r).n } else { -1 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn maybe_set(r: Option<&mut R>) -> i32 {
// CHECK-NEXT:     let mut r = r;
// CHECK-NEXT:     let Some(r) = r.as_deref_mut() else {
// CHECK-NEXT:         return -2;
// CHECK-NEXT:     };
// CHECK-NEXT:     (*r).n += 1;
// CHECK-NEXT:     (*r).n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn same(r: &R) -> &R {
// CHECK-NEXT:     r
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn copy(to: &mut R, from: &R) {
// CHECK-NEXT:     (*to).n = (*from).n;
// CHECK-NEXT:     (*to).k = (*from).k + 1;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn sum(a: *const i32, n: i32) -> i32 {
// CHECK-NEXT:     let mut s: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         s += unsafe { *a.offset(i as isize) };
// CHECK-NEXT:     }
// CHECK-NEXT:     s
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn write_cast(r: &mut R, v: i32) {
// CHECK-NEXT:     (*r).n = v;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn captured(r: *const R) -> i32 {
// CHECK-NEXT:     unsafe { (*r).n }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn first(p: &i32) -> i32 {
// CHECK-NEXT:     *p
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut saved: *const R = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn shared(r: *const R) -> i32 {
// CHECK-NEXT:     unsafe { (*r).k }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn local() -> i32 {
// CHECK-NEXT:     let mut a: R = R { n: 1, k: 2 };
// CHECK-NEXT:     SET!(core::ptr::addr_of_mut!(a), 4i32);
// CHECK-NEXT:     CALL!(core::ptr::addr_of_mut!(a))
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn lifted(p: &mut R) -> i32 {
// CHECK-NEXT:     SET!(p as *mut R, 5i32);
// CHECK-NEXT:     SET!(p as *mut R, (*p).n + CALL!(p as *mut R));
// CHECK-NEXT:     ADD!(p as *mut R, (*p).k);
// CHECK-NEXT:     CALL!(p as *mut R) + INNER!(p as *mut R) + OUTER!(p as *mut R) + read(p)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn returned(p: &R) -> i32 {
// CHECK-NEXT:     SAME!(p as *const R)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn fields(g: &mut G) -> i32 {
// CHECK-NEXT:     FIELD!(g as *mut G);
// CHECK-NEXT:     PART!(g as *mut G) + CALL!(core::ptr::addr_of_mut!((*g).r))
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn objects() -> i32 {
// CHECK-NEXT:     let mut x: R = R { n: 1, k: 2 };
// CHECK-NEXT:     OBJECT!(x);
// CHECK-NEXT:     x.n + CALL!(ID!(core::ptr::addr_of_mut!(x)))
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn elements() -> i32 {
// CHECK-NEXT:     let mut xs: __SlateAlign16<[R; 2]> = __SlateAlign16(
// CHECK-NEXT:         [R { n: 3, k: 4 }, R { n: 5, k: 6 }],
// CHECK-NEXT:     );
// CHECK-NEXT:     ELEMENT!(xs.0)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nullable(p: Option<&mut R>) -> i32 {
// CHECK-NEXT:     let mut p = p;
// CHECK-NEXT:     MAYBE!(p.as_deref_mut().map_or(core::ptr::null_mut::<R>(), |p| p as *mut R))
// CHECK-NEXT:         + MAYBE_SET!(
// CHECK-NEXT:             p.as_deref_mut().map_or(core::ptr::null_mut::<R>(), |p| p as *mut R)
// CHECK-NEXT:         ) + MAYBE__2!() + MAYBE_SET!(core::ptr::null_mut::<R>())
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn copies() -> i32 {
// CHECK-NEXT:     let mut a: R = R { n: 1, k: 2 };
// CHECK-NEXT:     let mut b: R = R { n: 3, k: 4 };
// CHECK-NEXT:     COPY!(core::ptr::addr_of_mut!(a), core::ptr::addr_of_mut!(b));
// CHECK-NEXT:     a.n * 10 + a.k
// CHECK-NEXT:         + EITHER!(a.n > 2, core::ptr::addr_of_mut!(a), core::ptr::addr_of_mut!(b))
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn cast(p: &mut R) -> i32 {
// CHECK-NEXT:     CAST!(p as *const R);
// CHECK-NEXT:     (*p).n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn capture(mut r: *const R) -> i32 {
// CHECK-NEXT:     CAPTURE!(r)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn unwritten() -> i32 {
// CHECK-NEXT:     let mut a: R = R { n: 1, k: 2 };
// CHECK-NEXT:     let mut b: R = R { n: 3, k: 4 };
// CHECK-NEXT:     let c: R = R { n: 5, k: 6 };
// CHECK-NEXT:     let mut xs: [i32; 2] = [7, 8];
// CHECK-NEXT:     CALL!(core::ptr::addr_of_mut!(a)) + CALL!(ID!(core::ptr::addr_of_mut!(b))) + read(&c)
// CHECK-NEXT:         + FIRST!(xs.as_mut_ptr() as *const i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn raw(r: *const R) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         saved = r;
// CHECK-NEXT:     }
// CHECK-NEXT:     RAW!(r)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn variadic() -> i32 {
// CHECK-NEXT:     let mut a: R = R { n: 1, k: 2 };
// CHECK-NEXT:     VARIADIC!(core::ptr::addr_of_mut!(a), CALL!(core::ptr::addr_of_mut!(a)) + 6);
// CHECK-NEXT:     CALL!(core::ptr::addr_of_mut!(a))
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut b: R = R { n: 3, k: 4 };
// CHECK-NEXT:     let mut d: R = R { n: 5, k: 6 };
// CHECK-NEXT:     let mut e: R = R { n: 7, k: 8 };
// CHECK-NEXT:     let mut f: R = R { n: 9, k: 10 };
// CHECK-NEXT:     let h: R = R { n: 11, k: 12 };
// CHECK-NEXT:     let mut kept: R = R { n: 13, k: 14 };
// CHECK-NEXT:     let mut c: G = G { a: 1, r: R { n: 2, k: 3 } };
// CHECK-NEXT:     let mut xs: [i32; 3] = [1, 2, 3];
// CHECK-NEXT:     let __slate_printf_arg1 = lifted(&mut b);
// CHECK-NEXT:     let __slate_printf_arg2 = fields(&mut c);
// CHECK-NEXT:     println!("{} {} {}", local(), __slate_printf_arg1, __slate_printf_arg2);
// CHECK-NEXT:     println!("{} {}", objects(), elements());
// CHECK-NEXT:     let __slate_printf_arg0 = nullable(Some(&mut e));
// CHECK-NEXT:     println!("{}", __slate_printf_arg0);
// CHECK-NEXT:     println!("{}", nullable(None));
// CHECK-NEXT:     let __slate_printf_arg1 = cast(&mut d);
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         copies(),
// CHECK-NEXT:         __slate_printf_arg1,
// CHECK-NEXT:         capture(core::ptr::addr_of_mut!(f) as *const R)
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         returned(&h),
// CHECK-NEXT:         raw(core::ptr::addr_of_mut!(kept) as *const R),
// CHECK-NEXT:         unsafe { (*saved).n }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{} {} {}", variadic(), SUM!(xs.as_mut_ptr(), 3i32), unwritten());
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
