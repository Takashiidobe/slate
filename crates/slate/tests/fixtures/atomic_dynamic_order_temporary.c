#include <stdio.h>
#include <stddef.h>

enum { RELAXED, RELEASE };

static int calls;

static int to_c11(int mo) { return mo == RELAXED ? __ATOMIC_RELAXED : __ATOMIC_RELEASE; }

static void *make(void *value) {
    calls++;
    return value;
}

struct tree { void *root; };

static void publish(struct tree *tree, void *node) {
    void *value = make(node);
    __atomic_store_n(&tree->root, value,
                     to_c11(__builtin_constant_p(make(node)) && make(node) == NULL ? RELAXED : RELEASE));
}

int main(void) {
    static int target;
    struct tree tree = { NULL };
    publish(&tree, &target);
    printf("%d %d\n", tree.root == &target, calls);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: const RELAXED: u32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: fn to_c11(mo: i32) -> i32 {
// CHECK-NEXT:     if mo == (RELAXED as i32) { 0 } else { 3 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn make(value: *mut ()) -> *mut () {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct tree {
// CHECK-NEXT:     root: *mut (),
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn publish(tree: &mut tree, node: *mut ()) {
// CHECK-NEXT:     let value: *mut () = make(node);
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: bool = false && make(node).is_null();
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0:__t[0-9]+]] = value;
// CHECK-NEXT:         to_c11(![[V_0]] as i32);
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             core::sync::atomic::AtomicPtr::from_ptr(
// CHECK-NEXT:                     core::ptr::addr_of_mut!((*tree).root) as *mut *mut (),
// CHECK-NEXT:                 )
// CHECK-NEXT:                 .store([[T_0]] as *mut (), core::sync::atomic::Ordering::SeqCst)
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut tree: tree = tree {
// CHECK-NEXT:         root: core::ptr::null_mut::<()>(),
// CHECK-NEXT:     };
// CHECK-NEXT:     {
// CHECK-NEXT:         let [[T_0]] = core::ptr::addr_of_mut!(target) as *mut ();
// CHECK-NEXT:         publish(&mut tree, [[T_0]])
// CHECK-NEXT:     };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         (tree.root == (core::ptr::addr_of_mut!(target) as *mut ())) as i32,
// CHECK-NEXT:         unsafe { calls }
// CHECK-NEXT:     );
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut target: i32 = unsafe { core::mem::zeroed() };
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
