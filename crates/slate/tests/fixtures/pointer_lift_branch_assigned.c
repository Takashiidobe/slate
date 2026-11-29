#include <stddef.h>
#include <stdio.h>

struct item {
    int n;
    struct item *next;
};

static int get(const struct item *item) { return item->n; }

static int pick(const struct item *a, const struct item *b, int c) {
    const struct item *p;
    if (c)
        p = a;
    else
        p = b;
    return get(p);
}

static int get_after_call(const struct item *item) { return item->n + 1; }

static int pick_after_call(const struct item *a, const struct item *b, int c) {
    const struct item *p;
    if (c) {
        printf("a ");
        p = a;
    } else {
        int scaled = c + 1;
        printf("b%d ", scaled);
        p = b;
    }
    return get_after_call(p);
}

static int get_or_zero(const struct item *item) { return item ? item->n : 0; }

static int pick_or_null(const struct item *a, int c) {
    const struct item *p;
    if (c)
        p = a;
    else
        p = NULL;
    return get_or_zero(p);
}

static int get_or_zero_after_call(const struct item *item) {
    return item ? item->n : 0;
}

static int pick_or_null_after_call(const struct item *a, int c) {
    const struct item *p;
    if (c) {
        const struct item *q = a;
        printf("%d ", q->n);
        p = q;
    } else {
        printf("null ");
        p = NULL;
    }
    return get_or_zero_after_call(p);
}

static void bump(struct item *item) { item->n++; }

static void pick_and_bump(struct item *a, struct item *b, int c) {
    struct item *p;
    if (c)
        p = a;
    else
        p = b;
    bump(p);
}

static int get_reassigned(const struct item *item) { return item->n; }

static int pick_then_step(const struct item *a, const struct item *b, int c) {
    const struct item *p;
    if (c)
        p = a;
    else
        p = b;
    int n = get_reassigned(p);
    if (p->next) p = p->next;
    return n + p->n;
}

static int get_one_arm(const struct item *item) { return item->n; }

static int pick_one_arm(const struct item *a, int c) {
    const struct item *p;
    if (c) p = a;
    return c ? get_one_arm(p) : -1;
}

static int twice(int n) { return n * 2; }
static int negate(int n) { return -n; }

static int apply(int n, int c) {
    int (*f)(int);
    if (c)
        f = twice;
    else
        f = negate;
    return f(n);
}

int main(void) {
    struct item a = {1, NULL}, b = {2, NULL};
    struct item c = {3, NULL}, d = {4, NULL};
    struct item head = {5, &d};
    printf("%d %d\n", pick(&a, &b, 1), pick(&a, &b, 0));
    printf("%d\n", pick_after_call(&a, &b, 1));
    printf("%d\n", pick_after_call(&a, &b, 0));
    printf("%d %d\n", pick_or_null(&a, 1), pick_or_null(&a, 0));
    printf("%d\n", pick_or_null_after_call(&a, 1));
    printf("%d\n", pick_or_null_after_call(&a, 0));
    pick_and_bump(&c, &d, 1);
    pick_and_bump(&c, &d, 0);
    printf("%d %d\n", c.n, d.n);
    printf("%d %d\n", pick_then_step(&head, &a, 1), pick_then_step(&head, &a, 0));
    printf("%d %d\n", pick_one_arm(&a, 1), pick_one_arm(&a, 0));
    printf("%d %d\n", apply(3, 1), apply(3, 0));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct item {
// CHECK-NEXT:     n: i32,
// CHECK-NEXT:     next: *mut item,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn get(item: &item) -> i32 {
// CHECK-NEXT:     (*item).n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick(a: &item, b: &item, c: i32) -> i32 {
// CHECK-NEXT:     let p: &item = if c != 0 {
// CHECK-NEXT:         a
// CHECK-NEXT:     } else {
// CHECK-NEXT:         b
// CHECK-NEXT:     };
// CHECK-NEXT:     get(p)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn get_after_call(item: &item) -> i32 {
// CHECK-NEXT:     (*item).n + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick_after_call(a: &item, b: &item, c: i32) -> i32 {
// CHECK-NEXT:     let p: &item = if c != 0 {
// CHECK-NEXT:         unsafe { slate_support::printf(c"a ".as_ptr()) };
// CHECK-NEXT:         a
// CHECK-NEXT:     } else {
// CHECK-NEXT:         let [[V_0:__v[0-9]+]]: i32 = c + 1;
// CHECK-NEXT:         unsafe { slate_support::printf(c"b%d ".as_ptr(), [[V_0]]) };
// CHECK-NEXT:         b
// CHECK-NEXT:     };
// CHECK-NEXT:     get_after_call(p)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn get_or_zero(item: Option<&item>) -> i32 {
// CHECK-NEXT:     if let Some(item) = item { (*item).n } else { 0 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick_or_null(a: Option<&item>, c: i32) -> i32 {
// CHECK-NEXT:     let p: Option<&item> = if c != 0 {
// CHECK-NEXT:         a
// CHECK-NEXT:     } else {
// CHECK-NEXT:         None
// CHECK-NEXT:     };
// CHECK-NEXT:     get_or_zero(p)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn get_or_zero_after_call(item: Option<&item>) -> i32 {
// CHECK-NEXT:     if let Some(item) = item { (*item).n } else { 0 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick_or_null_after_call(a: Option<&item>, c: i32) -> i32 {
// CHECK-NEXT:     let p: Option<&item> = if c != 0 {
// CHECK-NEXT:         let [[V_0]]: Option<&item> = a;
// CHECK-NEXT:         unsafe { slate_support::printf(c"%d ".as_ptr(), (*[[V_0]].unwrap()).n) };
// CHECK-NEXT:         [[V_0]]
// CHECK-NEXT:     } else {
// CHECK-NEXT:         unsafe { slate_support::printf(c"null ".as_ptr()) };
// CHECK-NEXT:         None
// CHECK-NEXT:     };
// CHECK-NEXT:     get_or_zero_after_call(p)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn bump(item: *mut item) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*item).n += 1;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick_and_bump(a: *mut item, b: *mut item, c: i32) {
// CHECK-NEXT:     let p: *mut item = if c != 0 {
// CHECK-NEXT:         a
// CHECK-NEXT:     } else {
// CHECK-NEXT:         b
// CHECK-NEXT:     };
// CHECK-NEXT:     bump(p);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn get_reassigned(item: *const item) -> i32 {
// CHECK-NEXT:     unsafe { (*item).n }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick_then_step(a: &item, b: &item, c: i32) -> i32 {
// CHECK-NEXT:     let mut p: *const item = if c != 0 {
// CHECK-NEXT:         a as *const item
// CHECK-NEXT:     } else {
// CHECK-NEXT:         b as *const item
// CHECK-NEXT:     };
// CHECK-NEXT:     let n: i32 = get_reassigned(p);
// CHECK-NEXT:     if !unsafe { (*p).next.is_null() } {
// CHECK-NEXT:         p = unsafe { (*p).next as *const item };
// CHECK-NEXT:     }
// CHECK-NEXT:     n + unsafe { (*p).n }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn get_one_arm(item: *const item) -> i32 {
// CHECK-NEXT:     unsafe { (*item).n }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pick_one_arm(a: &item, c: i32) -> i32 {
// CHECK-NEXT:     let mut p: *const item = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     if c != 0 {
// CHECK-NEXT:         p = a as *const item;
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[V_0]]: i32 = if c != 0 {
// CHECK-NEXT:         get_one_arm(p)
// CHECK-NEXT:     } else {
// CHECK-NEXT:         -1
// CHECK-NEXT:     };
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.twice")]
// CHECK-NEXT: extern "C-unwind" fn twice(n: i32) -> i32 {
// CHECK-NEXT:     n * 2
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.negate")]
// CHECK-NEXT: extern "C-unwind" fn negate(n: i32) -> i32 {
// CHECK-NEXT:     -n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn apply(n: i32, c: i32) -> i32 {
// CHECK-NEXT:     let f: Option<unsafe extern "C-unwind" fn(i32) -> i32> = {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]]: Option<unsafe extern "C-unwind" fn(i32) -> i32> = if c != 0 {
// CHECK-NEXT:             Some(twice)
// CHECK-NEXT:         } else {
// CHECK-NEXT:             Some(negate)
// CHECK-NEXT:         };
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { f.unwrap()(n) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let a: item = {
// CHECK-NEXT:         let mut [[T_0]]: item = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].n = 1i32;
// CHECK-NEXT:         [[T_0]].next = core::ptr::null_mut::<item>();
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: item = {
// CHECK-NEXT:         let mut [[T_1:__t[0-9]+]]: item = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_1]].n = 2i32;
// CHECK-NEXT:         [[T_1]].next = core::ptr::null_mut::<item>();
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut c: item = {
// CHECK-NEXT:         let mut [[T_2:__t[0-9]+]]: item = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_2]].n = 3i32;
// CHECK-NEXT:         [[T_2]].next = core::ptr::null_mut::<item>();
// CHECK-NEXT:         [[T_2]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut d: item = {
// CHECK-NEXT:         let mut [[T_3:__t[0-9]+]]: item = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_3]].n = 4i32;
// CHECK-NEXT:         [[T_3]].next = core::ptr::null_mut::<item>();
// CHECK-NEXT:         [[T_3]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let head: item = {
// CHECK-NEXT:         let mut [[T_4:__t[0-9]+]]: item = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_4]].n = 5i32;
// CHECK-NEXT:         [[T_4]].next = core::ptr::addr_of_mut!(d);
// CHECK-NEXT:         [[T_4]]
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d\n".as_ptr(),
// CHECK-NEXT:             pick(&a, &b, 1i32),
// CHECK-NEXT:             pick(&a, &b, 0i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), pick_after_call(&a, &b, 1i32)) };
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), pick_after_call(&a, &b, 0i32)) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d\n".as_ptr(),
// CHECK-NEXT:             pick_or_null(Some(&a), 1i32),
// CHECK-NEXT:             pick_or_null(Some(&a), 0i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%d\n".as_ptr(), pick_or_null_after_call(Some(&a), 1i32))
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%d\n".as_ptr(), pick_or_null_after_call(Some(&a), 0i32))
// CHECK-NEXT:     };
// CHECK-NEXT:     pick_and_bump(core::ptr::addr_of_mut!(c), core::ptr::addr_of_mut!(d), 1i32);
// CHECK-NEXT:     pick_and_bump(core::ptr::addr_of_mut!(c), core::ptr::addr_of_mut!(d), 0i32);
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %d\n".as_ptr(), c.n, d.n) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d\n".as_ptr(),
// CHECK-NEXT:             pick_then_step(&head, &a, 1i32),
// CHECK-NEXT:             pick_then_step(&head, &a, 0i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d\n".as_ptr(),
// CHECK-NEXT:             pick_one_arm(&a, 1i32),
// CHECK-NEXT:             pick_one_arm(&a, 0i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%d %d\n".as_ptr(), apply(3i32, 1i32), apply(3i32, 0i32))
// CHECK-NEXT:     };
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
