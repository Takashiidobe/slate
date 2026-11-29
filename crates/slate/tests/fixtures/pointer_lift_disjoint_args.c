#include <stddef.h>
#include <stdio.h>

#define ELEM(a, i) (a)[i]

struct G {
  int a;
  int b;
};

struct R {
  double min;
  double max;
};

union U {
  int i;
  unsigned u;
};

struct Nest {
  struct G left;
  struct G right;
};

// @check-fn-begin
static void set_fields(int *x, int *y) {
  *x = 1;
  *y = 2;
}
// @check-fn-end

// @check-fn-begin
static void set_through(int *x, int *y) {
  *x += 3;
  *y += 4;
}
// @check-fn-end

// @check-fn-begin
static void through(struct G *p) { set_through(&p->a, &p->b); }
// @check-fn-end

// @check-fn-begin
static void set_elements(struct R *x, struct R *y) {
  x->min = -180;
  x->max = 180;
  y->min = -85;
  y->max = 85;
}
// @check-fn-end

// @check-fn-begin
static void set_nested(struct G *x, int *y) {
  x->a = 5;
  x->b = 6;
  *y = 7;
}
// @check-fn-end

// @check-fn-begin
static void set_same(int *x, int *y) {
  *x = 8;
  *y += 9;
}
// @check-fn-end

// @check-fn-begin
static void set_union(int *x, unsigned *y) {
  *x = 10;
  *y += 11;
}
// @check-fn-end

// @check-fn-begin
static void set_inside(struct G *x, int *y) {
  x->b = 12;
  *y += 13;
}
// @check-fn-end

// @check-fn-begin
static void set_same_element(struct R *x, struct R *y) {
  x->min = 14;
  y->min += 15;
}
// @check-fn-end

// @check-fn-begin
static void set_unknown_element(struct R *x, struct R *y) {
  x->min = 16;
  y->min += 17;
}
// @check-fn-end

// @check-fn-begin
static void set_owner(int *x, int *y) {
  struct G *owner = (struct G *)((char *)x - offsetof(struct G, a));
  owner->b = 18;
  *y += 19;
}
// @check-fn-end

// @check-fn-begin
static void set_wide(int *x, int *y) {
  struct G *whole = (struct G *)x;
  whole->b = 20;
  *y += 21;
}
// @check-fn-end

// @check-fn-begin
static void set_three(int *x, int *y, int *z) {
  *x = 22;
  *y = 23;
  *z += 24;
}
// @check-fn-end

// @check-fn-begin
static void set_counted(int *x, int n, int *y, int m) {
  *x = 25 + n;
  *y = 26 + m;
}
// @check-fn-end

// @check-fn-begin
static void set_optional(struct R *x, struct R *y) {
  x->min = 27;
  if (y)
    y->min = 28;
}
// @check-fn-end

// @check-fn-begin
static void set_next(struct R *x, struct R *y) {
  x[1].min = 29;
  y->min += 30;
}
// @check-fn-end

// @check-fn-begin
static void set_one(struct R *x) { x->max = 31; }
// @check-fn-end

// @check-fn-begin
static void set_macro(struct R *x, struct R *y) {
  x->min = 32;
  y->min = 33;
}
// @check-fn-end

int main(void) {
  struct G g = {0, 0};
  set_fields(&g.a, &g.b);
  printf("%d %d\n", g.a, g.b);

  struct G t = {1, 1};
  through(&t);
  printf("%d %d\n", t.a, t.b);

  struct R r[2];
  set_elements(&r[0], &r[1]);
  printf("%.0f %.0f %.0f %.0f\n", r[0].min, r[0].max, r[1].min, r[1].max);

  struct Nest n = {{0, 0}, {0, 0}};
  set_nested(&n.left, &n.right.b);
  printf("%d %d %d\n", n.left.a, n.left.b, n.right.b);

  int same = 0;
  set_same(&same, &same);
  printf("%d\n", same);

  union U u = {0};
  set_union(&u.i, &u.u);
  printf("%d\n", u.i);

  struct Nest in = {{0, 0}, {0, 0}};
  set_inside(&in.left, &in.left.b);
  printf("%d\n", in.left.b);

  struct R e[2] = {{0, 0}, {0, 0}};
  set_same_element(&e[1], &e[1]);
  printf("%.0f\n", e[1].min);

  struct R k[2] = {{0, 0}, {0, 0}};
  int at = same == 17;
  set_unknown_element(&k[at], &k[1]);
  printf("%.0f\n", k[1].min);

  struct G o = {0, 0};
  set_owner(&o.a, &o.b);
  printf("%d\n", o.b);

  struct G w = {0, 0};
  set_wide(&w.a, &w.b);
  printf("%d\n", w.b);

  struct G s = {0, 0};
  set_three(&s.a, &s.b, &s.a);
  printf("%d %d\n", s.a, s.b);

  int v[2] = {0, 0};
  set_counted(v, 2, v + 1, 1);
  printf("%d %d\n", v[0], v[1]);

  struct R q[2] = {{0, 0}, {0, 0}};
  set_optional(&q[0], &q[1]);
  set_optional(&q[1], 0);
  set_one(&q[1]);
  printf("%.0f %.0f %.0f\n", q[0].min, q[1].min, q[1].max);

  struct R z[2] = {{0, 0}, {0, 0}};
  set_next(&z[0], &z[1]);
  printf("%.0f\n", z[1].min);

  struct R c[2] = {{0, 0}, {0, 0}};
  set_macro(&ELEM(c, 0), &ELEM(c, 1));
  printf("%.0f %.0f\n", c[0].min, c[1].min);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK-LABEL: {{^}}fn set_fields(x: &mut i32, y: &mut i32) {
// CHECK-NEXT:     *x = 1;
// CHECK-NEXT:     *y = 2;
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_through(x: *mut i32, y: *mut i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *x += 3;
// CHECK-NEXT:         *y += 4;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn through(p: &mut G) {
// CHECK-NEXT:     set_through(core::ptr::addr_of_mut!((*p).a), core::ptr::addr_of_mut!((*p).b));
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_elements(x: &mut R, y: &mut R) {
// CHECK-NEXT:     (*x).min = -180i32 as f64;
// CHECK-NEXT:     (*x).max = 180i32 as f64;
// CHECK-NEXT:     (*y).min = -85i32 as f64;
// CHECK-NEXT:     (*y).max = 85i32 as f64;
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_nested(x: &mut G, y: &mut i32) {
// CHECK-NEXT:     (*x).a = 5;
// CHECK-NEXT:     (*x).b = 6;
// CHECK-NEXT:     *y = 7;
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_same(x: *mut i32, y: *mut i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *x = 8;
// CHECK-NEXT:         *y += 9;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_union(x: *mut i32, y: *mut u32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *x = 10;
// CHECK-NEXT:         *y = (*y).wrapping_add(11);
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_inside(x: *mut G, y: *mut i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*x).b = 12;
// CHECK-NEXT:         *y += 13;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_same_element(x: *mut R, y: *mut R) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*x).min = 14i32 as f64;
// CHECK-NEXT:         (*y).min += 15i32 as f64;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_unknown_element(x: *mut R, y: *mut R) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*x).min = 16i32 as f64;
// CHECK-NEXT:         (*y).min += 17i32 as f64;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_owner(x: *mut i32, y: *mut i32) {
// CHECK-NEXT:     let owner: *mut G = unsafe {
// CHECK-NEXT:         (x as *mut i8).sub((core::mem::offset_of!(G, a) as u64) as usize) as *mut G
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*owner).b = 18;
// CHECK-NEXT:         *y += 19;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_wide(x: *mut i32, y: *mut i32) {
// CHECK-NEXT:     let whole: *mut G = x as *mut G;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*whole).b = 20;
// CHECK-NEXT:         *y += 21;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_three(x: *mut i32, y: *mut i32, z: *mut i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *x = 22;
// CHECK-NEXT:         *y = 23;
// CHECK-NEXT:         *z += 24;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_counted(x: &mut i32, n: i32, y: &mut i32, m: i32) {
// CHECK-NEXT:     *x = 25 + n;
// CHECK-NEXT:     *y = 26 + m;
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_optional(x: &mut R, y: Option<&mut R>) {
// CHECK-NEXT:     let mut y = y;
// CHECK-NEXT:     (*x).min = 27i32 as f64;
// CHECK-NEXT:     if let Some(y) = y.as_deref_mut() {
// CHECK-NEXT:         (*y).min = 28i32 as f64;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_next(x: *mut R, y: *mut R) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*x.add(1)).min = 29i32 as f64;
// CHECK-NEXT:         (*y).min += 30i32 as f64;
// CHECK-NEXT:     }
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_one(x: &mut R) {
// CHECK-NEXT:     (*x).max = 31i32 as f64;
// CHECK: {{^}}}
// CHECK-LABEL: {{^}}fn set_macro(x: &mut R, y: &mut R) {
// CHECK-NEXT:     (*x).min = 32i32 as f64;
// CHECK-NEXT:     (*y).min = 33i32 as f64;
// CHECK: {{^}}}
// SLATE-FILECHECK-END
