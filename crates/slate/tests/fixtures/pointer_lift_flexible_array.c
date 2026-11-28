#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct layer {
    int n;
    int *links;
};

struct node {
    int id;
    struct layer layers[];
};

struct zero {
    int id;
    int values[0];
};

struct outer {
    int id;
    struct zero tail;
};

struct named {
    int id;
    char name[];
};

struct fixed {
    int id;
    int values[4];
};

static int first(struct node *node) {
    if (node->id < 1) return 0;
    return node->layers[0].n;
}

static int through_caller(struct node *node) {
    return node->id + first(node);
}

static int through_address(struct node *node) {
    struct layer(*layers)[] = &node->layers;
    return node->id < 1 ? 0 : (*layers)[0].n;
}

static int address_first(struct node *node) {
    struct layer *layer = &node->layers[0];
    return node->id < 1 ? 0 : layer->n;
}

static void set_first(struct node *node, int n) {
    if (node->id < 1) return;
    node->layers[0].n = n;
}

static int zero_first(struct zero *zero) {
    if (zero->id < 1) return 0;
    return zero->values[0];
}

static int nested_first(struct outer *outer) {
    if (outer->id < 1) return 0;
    return outer->tail.values[0];
}

static int only_id(struct node *node) { return node->id; }

static int fixed_second(struct fixed *fixed) {
    return fixed->id + fixed->values[1];
}

static size_t name_length(struct named *named) {
    return named->id < 1 ? 0 : strlen(named->name);
}

static void heap_set(struct node *node, int n) { node->layers[0].n = n; }

static int heap_get(struct node *node) { return node->layers[0].n; }

int main(void) {
    struct node empty = {0};
    struct node plain = {0};
    struct zero none = {0};
    struct outer outer = {0};
    struct named named = {0};
    struct fixed fixed = {1, {2, 3, 4, 5}};
    set_first(&empty, 1);
    printf("%d %d\n", first(&empty), through_caller(&empty));
    printf("%d %d\n", through_address(&empty), address_first(&empty));
    printf("%d %d\n", zero_first(&none), nested_first(&outer));
    printf("%zu\n", name_length(&named));
    printf("%d %d\n", only_id(&plain), fixed_second(&fixed));
    struct node *full = malloc(sizeof(struct node) + sizeof(struct layer));
    if (!full) return 1;
    heap_set(full, 7);
    printf("%d\n", heap_get(full));
    free(full);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct layer {
// CHECK-NEXT:     n: i32,
// CHECK-NEXT:     links: *mut i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct node {
// CHECK-NEXT:     id: i32,
// CHECK-NEXT:     layers: [layer; 0],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct zero {
// CHECK-NEXT:     id: i32,
// CHECK-NEXT:     values: [i32; 0],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct outer {
// CHECK-NEXT:     id: i32,
// CHECK-NEXT:     tail: zero,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct named {
// CHECK-NEXT:     id: i32,
// CHECK-NEXT:     name: [i8; 0],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct fixed {
// CHECK-NEXT:     id: i32,
// CHECK-NEXT:     values: [i32; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::malloc;
// CHECK-NEXT: use slate_support::free;
// CHECK-NEXT: use slate_support::strlen;
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn fflush(_0: *mut slate_support::FILE) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn first(node: *mut node) -> i32 {
// CHECK-NEXT:     if (unsafe { (*node).id }) < 1 {
// CHECK-NEXT:         return 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { (*(core::ptr::addr_of_mut!((*node).layers) as *mut layer).add(0)).n }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn through_caller(node: *mut node) -> i32 {
// CHECK-NEXT:     (unsafe { (*node).id }) + first(node)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn through_address(node: *mut node) -> i32 {
// CHECK-NEXT:     let layers: *mut [layer; 0] = unsafe { core::ptr::addr_of_mut!((*node).layers) };
// CHECK-NEXT:     if (unsafe { (*node).id }) < 1 {
// CHECK-NEXT:         0
// CHECK-NEXT:     } else {
// CHECK-NEXT:         unsafe { (*(core::ptr::addr_of_mut!(*layers) as *mut layer).add(0)).n }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn address_first(node: *mut node) -> i32 {
// CHECK-NEXT:     let layer: *mut layer = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*node).layers) as *mut layer).add(0)
// CHECK-NEXT:     };
// CHECK-NEXT:     if (unsafe { (*node).id }) < 1 { 0 } else { unsafe { (*layer).n } }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn set_first(node: *mut node, n: i32) {
// CHECK-NEXT:     if (unsafe { (*node).id }) < 1 {
// CHECK-NEXT:         return;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*(core::ptr::addr_of_mut!((*node).layers) as *mut layer).add(0)).n = n;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn zero_first(zero: *mut zero) -> i32 {
// CHECK-NEXT:     if (unsafe { (*zero).id }) < 1 {
// CHECK-NEXT:         return 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { *(*zero).values.as_mut_ptr().add(0) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nested_first(outer: *mut outer) -> i32 {
// CHECK-NEXT:     if (unsafe { (*outer).id }) < 1 {
// CHECK-NEXT:         return 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { *(*outer).tail.values.as_mut_ptr().add(0) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn only_id(node: &node) -> i32 {
// CHECK-NEXT:     (*node).id
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn fixed_second(fixed: &fixed) -> i32 {
// CHECK-NEXT:     (*fixed).id + unsafe { *((*fixed).values.as_ptr() as *mut i32).add(1) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn name_length(named: *mut named) -> u64 {
// CHECK-NEXT:     if (unsafe { (*named).id }) < 1 {
// CHECK-NEXT:         0
// CHECK-NEXT:     } else {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             strlen(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!((*named).name) as *const i8)
// CHECK-NEXT:                     as *const core::ffi::c_char,
// CHECK-NEXT:             ) as u64
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn heap_set(node: *mut node, n: i32) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*(core::ptr::addr_of_mut!((*node).layers) as *mut layer).add(0)).n = n;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn heap_get(node: *mut node) -> i32 {
// CHECK-NEXT:     unsafe { (*(core::ptr::addr_of_mut!((*node).layers) as *mut layer).add(0)).n }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut empty: node = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: node = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].id = 0i32;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let plain: node = {
// CHECK-NEXT:         let mut [[T_1:__t[0-9]+]]: node = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_1]].id = 0i32;
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut none: zero = {
// CHECK-NEXT:         let mut [[T_2:__t[0-9]+]]: zero = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_2]].id = 0i32;
// CHECK-NEXT:         [[T_2]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut outer: outer = {
// CHECK-NEXT:         let mut [[T_3:__t[0-9]+]]: outer = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_3]].id = 0i32;
// CHECK-NEXT:         [[T_3]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut named: named = {
// CHECK-NEXT:         let mut [[T_4:__t[0-9]+]]: named = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_4]].id = 0i32;
// CHECK-NEXT:         [[T_4]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let fixed: fixed = fixed {
// CHECK-NEXT:         id: 1,
// CHECK-NEXT:         values: [2, 3, 4, 5],
// CHECK-NEXT:     };
// CHECK-NEXT:     set_first(core::ptr::addr_of_mut!(empty), 1i32);
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         first(core::ptr::addr_of_mut!(empty)),
// CHECK-NEXT:         through_caller(core::ptr::addr_of_mut!(empty))
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         through_address(core::ptr::addr_of_mut!(empty)),
// CHECK-NEXT:         address_first(core::ptr::addr_of_mut!(empty))
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         zero_first(core::ptr::addr_of_mut!(none)),
// CHECK-NEXT:         nested_first(core::ptr::addr_of_mut!(outer))
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%zu\n".as_ptr(),
// CHECK-NEXT:             name_length(core::ptr::addr_of_mut!(named)),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     println!("{} {}", only_id(&plain), fixed_second(&fixed));
// CHECK-NEXT:     let full: *mut node = unsafe {
// CHECK-NEXT:         (malloc(8u64.wrapping_add(core::mem::size_of::<layer>() as u64) as usize)
// CHECK-NEXT:             as *mut ()) as *mut node
// CHECK-NEXT:     };
// CHECK-NEXT:     if full.is_null() {
// CHECK-NEXT:         return 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     heap_set(full, 7i32);
// CHECK-NEXT:     println!("{}", heap_get(full));
// CHECK-NEXT:     unsafe { free((full as *mut ()) as *mut core::ffi::c_void) };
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
