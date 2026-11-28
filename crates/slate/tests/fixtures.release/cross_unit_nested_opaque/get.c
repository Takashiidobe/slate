#include "state.h"
#include <string.h>

struct left {
    int value;
    struct right *right;
};

struct hidden {
    int a;
};
struct split {
    int n;
    struct hidden *hidden;
};

static struct hidden hidden = {5};
static struct split split = {1, &hidden};

int get(struct state *state) { return state->n; }

int named(struct state *state, const char *name) {
    return state->n + (int)strlen(name);
}

int left_value(struct left *left) { return left->value; }

struct split *make_split(void) { return &split; }

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}
// CHECK-NEXT: use crate::__slate_types::jump;
// CHECK-NEXT: use crate::__slate_types::left;
// CHECK-NEXT: use crate::__slate_types::right;
// CHECK-NEXT: use crate::__slate_types::state;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct hidden {
// CHECK-NEXT:     a: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct split {
// CHECK-NEXT:     n: i32,
// CHECK-NEXT:     hidden: *mut hidden,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut hidden: hidden = hidden { a: 5i32 };
// CHECK-EMPTY:
// CHECK-NEXT: static mut split: split = {
// CHECK-NEXT:     let mut [[T_0:__t[0-9]+]]: split = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].n = 1i32;
// CHECK-NEXT:     [[T_0]].hidden = core::ptr::addr_of_mut!(hidden);
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::strlen;
// CHECK-EMPTY:
// CHECK-NEXT: pub fn get(state: *mut state) -> i32 {
// CHECK-NEXT:     unsafe { (*state).n }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn named(state: *mut state, name: &core::ffi::CStr) -> i32 {
// CHECK-NEXT:     (unsafe { (*state).n }) + ((name.count_bytes() as u64) as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn left_value(left: *mut left) -> i32 {
// CHECK-NEXT:     unsafe { (*left).value }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn make_split() -> *mut split {
// CHECK-NEXT:     core::ptr::addr_of_mut!(split)
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
