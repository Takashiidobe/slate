#include <stdio.h>

struct Opaque;

typedef struct Point {
  int  x;
  long y;
} Point;

struct Segment {
  Point          from;
  Point          to;
  char           tag;
  double         weight;
  struct Opaque *extra;
};

struct Node {
  int          value;
  struct Node *next;
};

static long segment_length(struct Segment *s) {
  return (s->to.x - s->from.x) + (s->to.y - s->from.y);
}

static int sum_list(struct Node *node, int count) {
  int total = 0;
  while (count-- > 0) {
    total += node->value;
    node = node->next;
  }
  return total;
}

int main(void) {
  struct Segment s;
  s.from.x = 1;
  s.from.y = 2;
  s.to.x   = 10;
  s.to.y   = 20;
  s.tag    = 'a';
  s.weight = 0.5;
  printf("%ld %c %.2f\n", segment_length(&s), s.tag, s.weight);

  struct Node third;
  third.value = 3;
  third.next  = &third;
  struct Node second;
  second.value = 2;
  second.next  = &third;
  struct Node first;
  first.value = 1;
  first.next  = &second;
  first.next->next->value += 4;
  printf("%d\n", sum_list(&first, 3));
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Opaque {}
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Point {
// CHECK-NEXT:     x: i32,
// CHECK-NEXT:     y: i64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Point {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         x: 0i32,
// CHECK-NEXT:         y: 0i64,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Segment {
// CHECK-NEXT:     from: Point,
// CHECK-NEXT:     to: Point,
// CHECK-NEXT:     tag: i8,
// CHECK-NEXT:     weight: f64,
// CHECK-NEXT:     extra: *mut Opaque,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Segment {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         from: Point::ZERO,
// CHECK-NEXT:         to: Point::ZERO,
// CHECK-NEXT:         tag: 0i8,
// CHECK-NEXT:         weight: 0 as f64,
// CHECK-NEXT:         extra: core::ptr::null_mut::<Opaque>(),
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Node {
// CHECK-NEXT:     value: i32,
// CHECK-NEXT:     next: *mut Node,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Node {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         value: 0i32,
// CHECK-NEXT:         next: core::ptr::null_mut::<Node>(),
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn segment_length(s: &Segment) -> i64 {
// CHECK-NEXT:     (((*s).to.x - (*s).from.x) as i64) + ((*s).to.y - (*s).from.y)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn sum_list(mut node: *mut Node, mut count: i32) -> i32 {
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     loop {
// CHECK-NEXT:         let [[V_0:__v[0-9]+]]: i32 = count;
// CHECK-NEXT:         count = [[V_0]] - 1;
// CHECK-NEXT:         if [[V_0]] <= 0 {
// CHECK-NEXT:             break;
// CHECK-NEXT:         }
// CHECK-NEXT:         total += unsafe { (*node).value };
// CHECK-NEXT:         node = unsafe { (*node).next };
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut s: Segment = Segment::ZERO;
// CHECK-NEXT:     s.from.x = 1;
// CHECK-NEXT:     s.from.y = 2;
// CHECK-NEXT:     s.to.x = 10;
// CHECK-NEXT:     s.to.y = 20;
// CHECK-NEXT:     s.tag = b'a' as i8;
// CHECK-NEXT:     s.weight = 0.5f64;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%ld %c %.2f\n".as_ptr(),
// CHECK-NEXT:             segment_length(&s),
// CHECK-NEXT:             s.tag as i32,
// CHECK-NEXT:             s.weight,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut third: Node = Node::ZERO;
// CHECK-NEXT:     third.value = 3;
// CHECK-NEXT:     third.next = core::ptr::addr_of_mut!(third);
// CHECK-NEXT:     let mut second: Node = Node::ZERO;
// CHECK-NEXT:     second.value = 2;
// CHECK-NEXT:     second.next = core::ptr::addr_of_mut!(third);
// CHECK-NEXT:     let mut first: Node = Node::ZERO;
// CHECK-NEXT:     first.value = 1;
// CHECK-NEXT:     first.next = core::ptr::addr_of_mut!(second);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*(*first.next).next).value += 4;
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("{}", sum_list(core::ptr::addr_of_mut!(first), 3i32));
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
