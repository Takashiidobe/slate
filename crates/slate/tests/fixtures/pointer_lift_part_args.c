#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ADDR(x) (&(x))
#define NUM(p) ((p)->ms.n)
#define BUF(p) ((p)->buf)

struct R {
  double min;
  int n;
};

struct G {
  long k;
  struct R ms;
  int buf[4];
};

struct __attribute__((packed)) P {
  int i;
  char c;
};

struct W {
  int tag;
  union {
    int i;
    float f;
  } u;
};

struct H {
  int n;
  char data[1];
};

static struct G *saved;
static const int table[3] = {1, 2, 3};
static const char *const names[2] = {"ab", "cd"};
static const char text[] = "xyz";
static const int locked[1] = {4};

// @check-fn-begin
static void set(struct R *r) { r->n = 1; }
// @check-fn-end

// @check-fn-begin
static int set_field(struct G *p) {
  p->k = 0;
  set(&p->ms);
  return p->ms.n;
}
// @check-fn-end

// @check-fn-begin
static void set_both(int *x, long *y) {
  *x = 5;
  *y = 6;
}
// @check-fn-end

// @check-fn-begin
static void both_fields(struct G *p) { set_both(&p->ms.n, &p->k); }
// @check-fn-end

// @check-fn-begin
static void set_first(int *b) { *b = 7; }
// @check-fn-end

// @check-fn-begin
static int first_of_field(struct G *p) {
  set_first(p->buf);
  return p->buf[0];
}
// @check-fn-end

// @check-fn-begin
static int sum(const int *b, int n) {
  int s = 0;
  for (int i = 0; i < n; i++)
    s += b[i];
  return s;
}
// @check-fn-end

// @check-fn-begin
static int sum_field(struct G *p, int n) {
  p->k = 2;
  return sum(p->buf, n);
}
// @check-fn-end

// @check-fn-begin
static int head(const int *t) { return *t; }
// @check-fn-end

// @check-fn-begin
static int pick(const int *t, int i) { return t[i]; }
// @check-fn-end

// @check-fn-begin
static int word(const char *const *names, int i) { return names[i][0]; }
// @check-fn-end

// @check-fn-begin
static int length(const char *s) { return (int)strlen(s); }
// @check-fn-end

// @check-fn-begin
static int second(const char *s) { return s[1]; }
// @check-fn-end

// @check-fn-begin
static void write_first(const int *t, int write) {
  if (write)
    *(int *)t = 8;
}
// @check-fn-end

// @check-fn-begin
static void set_heap(int *x, long *y) {
  *x = 9;
  *y = 10;
}
// @check-fn-end

// @check-fn-begin
static long heap_fields(int n) {
  struct G *v = malloc(n * sizeof(struct G));
  for (int i = 0; i < n; i++)
    v[i].k = i;
  set_heap(&v->ms.n, &v->k);
  long r = v[0].ms.n + v[0].k + v[1].k;
  free(v);
  return r;
}
// @check-fn-end

// @check-fn-begin
static void set_slice(int *x, long *y) {
  *x = 11;
  *y = 12;
}
// @check-fn-end

// @check-fn-begin
static long slice_fields(struct G *p) {
  set_slice(&p->ms.n, &p->k);
  return p[1].k + p->ms.n + p->k;
}
// @check-fn-end

// @check-fn-begin
static void set_nullable(int *x) { *x = 13; }
// @check-fn-end

// @check-fn-begin
static void nullable_field(struct G *p) {
  if (p)
    set_nullable(&p->ms.n);
}
// @check-fn-end

// @check-fn-begin
static void set_packed(int *x) { *x = 14; }
// @check-fn-end

// @check-fn-begin
static void packed_field(struct P *p) { set_packed(&p->i); }
// @check-fn-end

// @check-fn-begin
static void set_union(float *x) { *x = 15; }
// @check-fn-end

// @check-fn-begin
static void union_field(struct W *p) { set_union(&p->u.f); }
// @check-fn-end

// @check-fn-begin
static void set_macro(int *x) { *x += 16; }
// @check-fn-end

// @check-fn-begin
static void macro_field(struct G *p) {
  set_macro(ADDR(p->ms.n));
  set_macro(&NUM(p));
  set_macro(BUF(p));
}
// @check-fn-end

// @check-fn-begin
static int *same(int *x) {
  *x += 1;
  return x;
}
// @check-fn-end

// @check-fn-begin
static int returned_field(struct G *p) {
  int *q = same(&p->ms.n);
  p->ms.n += 2;
  *q += 3;
  return p->ms.n;
}
// @check-fn-end

// @check-fn-begin
static int pick_char(const char *s, int i) { return s[i]; }
// @check-fn-end

// @check-fn-begin
static int tail(struct H *h, int n) { return pick_char(h->data, n); }
// @check-fn-end

// @check-fn-begin
static void set_stored(int *x) { *x = 18; }
// @check-fn-end

// @check-fn-begin
static void stored_field(struct G *p) {
  saved = p;
  set_stored(&p->ms.n);
  saved->k = 19;
}
// @check-fn-end

int main(void) {
  struct G a = {1, {0, 0}, {1, 2, 3, 4}};
  printf("%d\n", set_field(&a));
  struct G b = a;
  both_fields(&b);
  printf("%d %ld\n", b.ms.n, b.k);
  struct G c = a;
  printf("%d\n", first_of_field(&c));
  struct G d = a;
  printf("%d\n", sum_field(&d, 4));
  printf("%d %d %d\n", head(table), pick(table, 2), word(names, 1));
  printf("%d %d\n", length(text), second(text));
  int t = 0;
  write_first(locked, 0);
  write_first(&t, 1);
  printf("%d\n", t);
  printf("%ld\n", heap_fields(2));
  struct G two[2] = {{1, {0, 0}, {0}}, {2, {0, 0}, {0}}};
  printf("%ld\n", slice_fields(two));
  struct G e = a;
  nullable_field(&e);
  nullable_field(0);
  printf("%d\n", e.ms.n);
  struct P packed __attribute__((aligned(4))) = {0, 'a'};
  packed_field(&packed);
  int unpacked = packed.i;
  printf("%d\n", unpacked);
  struct W w = {0, {0}};
  union_field(&w);
  printf("%.0f\n", w.u.f);
  struct G f = a;
  macro_field(&f);
  printf("%d %d\n", f.ms.n, f.buf[0]);
  struct G g = a;
  printf("%d\n", returned_field(&g));
  struct H *h = malloc(sizeof(struct H) + 4);
  h->n = 4;
  memcpy(h->data, "hack", 4);
  printf("%d\n", tail(h, 3));
  free(h);
  struct G s = {0, {0, 0}, {0}};
  stored_field(&s);
  printf("%d %ld\n", s.ms.n, s.k);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn set(r: &mut R) {
// CHECK-NEXT:     (*r).n = 1;
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_field(p: &mut G) -> i32 {
// CHECK-NEXT:     (*p).k = 0;
// CHECK-NEXT:     set(&mut (*p).ms);
// CHECK-NEXT:     (*p).ms.n
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_both(x: &mut i32, y: &mut i64) {
// CHECK-NEXT:     *x = 5;
// CHECK-NEXT:     *y = 6;
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn both_fields(p: &mut G) {
// CHECK-NEXT:     set_both(&mut (*p).ms.n, &mut (*p).k);
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_first(b: &mut i32) {
// CHECK-NEXT:     *b = 7;
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn first_of_field(p: &mut G) -> i32 {
// CHECK-NEXT:     set_first(&mut (*p).buf[0usize]);
// CHECK-NEXT:     unsafe { *(*p).buf.as_mut_ptr().add(0) }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn sum(b: *const i32, n: i32) -> i32 {
// CHECK-NEXT:     let mut s: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         s += unsafe { *b.offset(i as isize) };
// CHECK-NEXT:     }
// CHECK-NEXT:     s
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn sum_field(p: &mut [G], n: i32) -> i32 {
// CHECK-NEXT:     p[0usize].k = 2;
// CHECK-NEXT:     sum(p[0usize].buf.as_mut_ptr() as *const i32, n)
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn head(t: &i32) -> i32 {
// CHECK-NEXT:     *t
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn pick(t: &[i32], i: i32) -> i32 {
// CHECK-NEXT:     t[i as usize]
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn word(names__0: &[*const i8], i: i32) -> i32 {
// CHECK-NEXT:     unsafe { *names__0[i as usize].add(0) as i32 }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn length(s: *const i8) -> i32 {
// CHECK-NEXT:     unsafe { (strlen(s as *const core::ffi::c_char) as u64) as i32 }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn second(s: &[i8]) -> i32 {
// CHECK-NEXT:     s[1] as i32
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn write_first(t: *const i32, write: i32) {
// CHECK-NEXT:     if write != 0 {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *(t as *mut i32) = 8;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_heap(x: *mut i32, y: *mut i64) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *x = 9;
// CHECK-NEXT:         *y = 10;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn heap_fields(n: i32) -> i64 {
// CHECK-NEXT:     let v: *mut G = unsafe {
// CHECK-NEXT:         (malloc((n as u64).wrapping_mul(core::mem::size_of::<G>() as u64) as usize)
// CHECK-NEXT:             as *mut ()) as *mut G
// CHECK-NEXT:     };
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             (*v.offset(i as isize)).k = i as i64;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         set_heap(core::ptr::addr_of_mut!((*v).ms.n), core::ptr::addr_of_mut!((*v).k))
// CHECK-NEXT:     };
// CHECK-NEXT:     let r: i64 = unsafe { ((*v.add(0)).ms.n as i64) + (*v.add(0)).k + (*v.add(1)).k };
// CHECK-NEXT:     unsafe { free(v as *mut core::ffi::c_void) };
// CHECK-NEXT:     r
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_slice(x: &mut i32, y: &mut i64) {
// CHECK-NEXT:     *x = 11;
// CHECK-NEXT:     *y = 12;
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn slice_fields(p: &mut [G]) -> i64 {
// CHECK-NEXT:     set_slice(&mut p[0usize].ms.n, &mut p[0usize].k);
// CHECK-NEXT:     p[1].k + (p[0usize].ms.n as i64) + p[0usize].k
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_nullable(x: *mut i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *x = 13;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn nullable_field(p: *mut G) {
// CHECK-NEXT:     if !p.is_null() {
// CHECK-NEXT:         set_nullable(unsafe { core::ptr::addr_of_mut!((*p).ms.n) });
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_packed(x: *mut i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *x = 14;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn packed_field(p: &mut P) {
// CHECK-NEXT:     set_packed(unsafe { core::ptr::addr_of_mut!((*(p as *mut P)).i) });
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_union(x: &mut f32) {
// CHECK-NEXT:     *x = 15i32 as f32;
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn union_field(p: &mut W) {
// CHECK-NEXT:     set_union(unsafe { &mut (*p).u.f });
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_macro(x: *mut i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *x += 16;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn macro_field(p: *mut G) {
// CHECK-NEXT:     set_macro(unsafe { ADDR!((*p).ms.n) });
// CHECK-NEXT:     set_macro(unsafe { core::ptr::addr_of_mut!((*p).ms.n) });
// CHECK-NEXT:     set_macro(BUF!(p));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn same(x: *mut i32) -> *mut i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *x += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     x
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn returned_field(p: *mut G) -> i32 {
// CHECK-NEXT:     let q: *mut i32 = same(unsafe { core::ptr::addr_of_mut!((*p).ms.n) });
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*p).ms.n += 2;
// CHECK-NEXT:         *q += 3;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { (*p).ms.n }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn pick_char(s: *const i8, i: i32) -> i32 {
// CHECK-NEXT:     unsafe { *s.offset(i as isize) as i32 }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn tail(h: *mut H, n: i32) -> i32 {
// CHECK-NEXT:     pick_char(unsafe { (*h).data.as_mut_ptr() as *const i8 }, n)
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_stored(x: *mut i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *x = 18;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn stored_field(p: *mut G) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         saved = p;
// CHECK-NEXT:     }
// CHECK-NEXT:     set_stored(unsafe { core::ptr::addr_of_mut!((*p).ms.n) });
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*saved).k = 19;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// SLATE-FILECHECK-END
