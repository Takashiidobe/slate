#include <stdio.h>

struct node {
  int          value;
  struct node *next;
};

static int  cells[4] = {1, 2, 3, 4};
static int *shared   = cells;

static void redirect(int **slot) { *slot = &cells[3]; }

static int advance(void) {
  shared = &cells[2];
  return 10;
}

static int unchanged(int *from) {
  int *p = from + 1;
  int  r = *p += 5;
  return r + *p;
}

static int reassigned(int *from) {
  int *p = from;
  int  r = *p++ += 2;
  return r * 100 + *p;
}

static int address_taken(void) {
  int *p = cells;
  redirect(&p);
  int r = (*p)++;
  return r * 10 + *p;
}

static int global_source(void) {
  int r = *shared += advance();
  return r * 10 + *shared;
}

static int shadowed(void) {
  int *p = cells;
  int  r = *p += ({
    int  other = 7;
    int *p     = &other;
    *p;
  });
  return r * 10 + *p;
}

static int chained(int x) {
  int a, b, c;
  a = b = c = x + 1;
  c         = (b = a) + 4;
  int old   = a++;
  int twice = b = old;
  a         = twice = a + b;
  return a * 1000 + b * 100 + c * 10 + twice + old;
}

static int walk(struct node *list) {
  int total = 0;
  for (struct node *n = list; n; n = n->next) {
    struct node *here = n;
    total += here->value *= 2;
    here = here->next;
    if (here) total += here->value++;
  }
  return total;
}

static int elvis(int x) {
  int seen;
  int y = (seen = x - 1) ?: 31;
  return seen * 100 + y;
}

static int rows(int n, int (*grid)[n]) {
  int total = 0;
  for (int i = 0; i < n; i++) total += (*grid)[i];
  int(*p)[n] = grid;
  return total * 100 + (int)sizeof(p) / (int)sizeof(grid);
}

int main(void) {
  printf("%d\n", unchanged(cells));
  printf("%d\n", reassigned(cells));
  printf("%d\n", address_taken());
  printf("%d\n", global_source());
  printf("%d\n", shadowed());
  printf("%d\n", chained(3));
  struct node third  = {5, 0};
  struct node second = {4, &third};
  struct node first  = {3, &second};
  printf("%d\n", walk(&first));
  printf("%d %d\n", elvis(1), elvis(4));
  printf("%d\n", rows(4, &cells));
  printf("%d %d %d %d\n", cells[0], cells[1], cells[2], cells[3]);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct node {
// CHECK-NEXT:     value: i32,
// CHECK-NEXT:     next: *mut node,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut cells: __SlateAlign16<[i32; 4]> = __SlateAlign16([1i32, 2i32, 3i32, 4i32]);
// CHECK-EMPTY:
// CHECK-NEXT: static mut shared: *mut i32 = unsafe { core::ptr::addr_of_mut!(cells.0) as *mut i32 };
// CHECK-EMPTY:
// CHECK-NEXT: fn redirect(slot: &mut *mut i32) {
// CHECK-NEXT:     *slot = unsafe { (core::ptr::addr_of_mut!(cells.0) as *mut i32).add(3) };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn advance() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         shared = (core::ptr::addr_of_mut!(cells.0) as *mut i32).add(2);
// CHECK-NEXT:     }
// CHECK-NEXT:     10
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn unchanged(from: *mut i32) -> i32 {
// CHECK-NEXT:     let p: *mut i32 = unsafe { from.add(1) };
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = (unsafe { *p }) + 5;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *p = [[V_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     let r: i32 = [[V_0]];
// CHECK-NEXT:     r + unsafe { *p }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn reassigned(from: *mut i32) -> i32 {
// CHECK-NEXT:     let mut p: *mut i32 = from;
// CHECK-NEXT:     let [[V_0]]: *mut i32 = p;
// CHECK-NEXT:     p = unsafe { [[V_0]].add(1) };
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: i32 = (unsafe { *[[V_0]] }) + 2;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_0]] = [[V_1]];
// CHECK-NEXT:     }
// CHECK-NEXT:     let r: i32 = [[V_1]];
// CHECK-NEXT:     r * 100 + unsafe { *p }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn address_taken() -> i32 {
// CHECK-NEXT:     let mut p: *mut i32 = unsafe { core::ptr::addr_of_mut!(cells.0) as *mut i32 };
// CHECK-NEXT:     redirect(&mut p);
// CHECK-NEXT:     let [[V_0]]: *mut i32 = p;
// CHECK-NEXT:     let [[V_1]]: i32 = unsafe { *[[V_0]] };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_0]] = [[V_1]] + 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     let r: i32 = [[V_1]];
// CHECK-NEXT:     r * 10 + unsafe { *p }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn global_source() -> i32 {
// CHECK-NEXT:     let [[V_0]]: i32 = advance();
// CHECK-NEXT:     let [[V_1]]: *mut i32 = unsafe { shared };
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: i32 = (unsafe { *[[V_1]] }) + [[V_0]];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_1]] = [[V_2]];
// CHECK-NEXT:     }
// CHECK-NEXT:     let r: i32 = [[V_2]];
// CHECK-NEXT:     r * 10 + unsafe { *shared }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn shadowed() -> i32 {
// CHECK-NEXT:     let p: *mut i32 = unsafe { core::ptr::addr_of_mut!(cells.0) as *mut i32 };
// CHECK-NEXT:     let mut r: i32 = 0;
// CHECK-NEXT:     let mut [[V_0]]: i32;
// CHECK-NEXT:     {
// CHECK-NEXT:         let mut other: i32 = 7;
// CHECK-NEXT:         let p: *mut i32 = core::ptr::addr_of_mut!(other);
// CHECK-NEXT:         [[V_0]] = unsafe { *p };
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[V_1]]: i32 = (unsafe { *p }) + [[V_0]];
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *p = [[V_1]];
// CHECK-NEXT:     }
// CHECK-NEXT:     r = [[V_1]];
// CHECK-NEXT:     r * 10 + unsafe { *p }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn chained(x: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: i32 = x + 1;
// CHECK-NEXT:     let mut c: i32 = [[V_0]];
// CHECK-NEXT:     let mut b: i32 = [[V_0]];
// CHECK-NEXT:     let mut a: i32 = [[V_0]];
// CHECK-NEXT:     b = a;
// CHECK-NEXT:     c = a + 4;
// CHECK-NEXT:     let [[V_1]]: i32 = a;
// CHECK-NEXT:     a = [[V_1]] + 1;
// CHECK-NEXT:     let old: i32 = [[V_1]];
// CHECK-NEXT:     b = old;
// CHECK-NEXT:     let mut twice: i32 = old;
// CHECK-NEXT:     let [[V_2]]: i32 = a + b;
// CHECK-NEXT:     twice = [[V_2]];
// CHECK-NEXT:     a = [[V_2]];
// CHECK-NEXT:     a * 1000 + b * 100 + c * 10 + twice + old
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn walk(list: *mut node) -> i32 {
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     let mut n: *mut node = list;
// CHECK-NEXT:     while !n.is_null() {
// CHECK-NEXT:         let mut here: *mut node = n;
// CHECK-NEXT:         let [[V_0]]: i32 = (unsafe { (*here).value }) * 2;
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             (*here).value = [[V_0]];
// CHECK-NEXT:         }
// CHECK-NEXT:         total += [[V_0]];
// CHECK-NEXT:         here = unsafe { (*here).next };
// CHECK-NEXT:         if !here.is_null() {
// CHECK-NEXT:             let [[V_1]]: i32 = unsafe { (*here).value };
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 (*here).value = [[V_1]] + 1;
// CHECK-NEXT:             }
// CHECK-NEXT:             total += [[V_1]];
// CHECK-NEXT:         }
// CHECK-NEXT:         n = unsafe { (*n).next };
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn elvis(x: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: i32 = x - 1;
// CHECK-NEXT:     let seen: i32 = [[V_0]];
// CHECK-NEXT:     let y: i32 = if [[V_0]] != 0 { [[V_0]] } else { 31 };
// CHECK-NEXT:     seen * 100 + y
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn rows(n: i32, grid: *mut [i32; 0]) -> i32 {
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         total += unsafe { *(grid as *mut i32).offset(i as isize) };
// CHECK-NEXT:     }
// CHECK-NEXT:     let p: *mut [i32; 0] = grid as *mut [i32; 0];
// CHECK-NEXT:     total * 100
// CHECK-NEXT:         + (core::mem::size_of::<*mut [i32; 0]>() as i32)
// CHECK-NEXT:             / (core::mem::size_of::<*mut [i32; 0]>() as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("{}", unchanged(unsafe { core::ptr::addr_of_mut!(cells.0) as *mut i32 }));
// CHECK-NEXT:     println!("{}", reassigned(unsafe { core::ptr::addr_of_mut!(cells.0) as *mut i32 }));
// CHECK-NEXT:     println!("{}", address_taken());
// CHECK-NEXT:     println!("{}", global_source());
// CHECK-NEXT:     println!("{}", shadowed());
// CHECK-NEXT:     println!("{}", chained(3i32));
// CHECK-NEXT:     let mut third: node = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: node = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].value = 5i32;
// CHECK-NEXT:         [[T_0]].next = core::ptr::null_mut::<node>();
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut second: node = {
// CHECK-NEXT:         let mut [[T_1:__t[0-9]+]]: node = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_1]].value = 4i32;
// CHECK-NEXT:         [[T_1]].next = core::ptr::addr_of_mut!(third);
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut first: node = {
// CHECK-NEXT:         let mut [[T_2:__t[0-9]+]]: node = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_2]].value = 3i32;
// CHECK-NEXT:         [[T_2]].next = core::ptr::addr_of_mut!(second);
// CHECK-NEXT:         [[T_2]]
// CHECK-NEXT:     };
// CHECK-NEXT:     println!("{}", walk(core::ptr::addr_of_mut!(first)));
// CHECK-NEXT:     println!("{} {}", elvis(1i32), elvis(4i32));
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{}",
// CHECK-NEXT:         rows(4i32, unsafe { core::ptr::addr_of_mut!(cells.0) as *mut [i32; 0] })
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {}",
// CHECK-NEXT:         unsafe { cells.0[0] },
// CHECK-NEXT:         unsafe { cells.0[1] },
// CHECK-NEXT:         unsafe { cells.0[2] },
// CHECK-NEXT:         unsafe { cells.0[3] }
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
