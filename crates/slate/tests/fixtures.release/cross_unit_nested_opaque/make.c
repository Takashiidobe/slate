#include "state.h"

struct jump {
    int status;
};

static struct state state = {3, 0};

struct state *make(void) { return &state; }

int top(struct state *state) {
    struct jump jump = {4};
    state->jump = &jump;
    int status = state->jump->status;
    state->jump = 0;
    return status + state->n;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}
// CHECK-NEXT: use crate::__slate_types::jump;
// CHECK-NEXT: use crate::__slate_types::state;
// CHECK-EMPTY:
// CHECK-NEXT: static mut state: state = {
// CHECK-NEXT:     let mut [[T_0:__t[0-9]+]]: state = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].n = 3i32;
// CHECK-NEXT:     [[T_0]].jump = core::ptr::null_mut::<jump>();
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: pub fn make() -> *mut state {
// CHECK-NEXT:     core::ptr::addr_of_mut!(state)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn top(state__0: *mut state) -> i32 {
// CHECK-NEXT:     let mut jump: jump = jump { status: 4 };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*state__0).jump = core::ptr::addr_of_mut!(jump);
// CHECK-NEXT:     }
// CHECK-NEXT:     let status: i32 = unsafe { (*(*state__0).jump).status };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*state__0).jump = core::ptr::null_mut::<jump>();
// CHECK-NEXT:     }
// CHECK-NEXT:     status + unsafe { (*state__0).n }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
