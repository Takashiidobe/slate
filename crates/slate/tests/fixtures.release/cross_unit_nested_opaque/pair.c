#include "api.h"

struct left {
    int value;
    struct right *right;
};
struct right {
    int value;
    struct left *left;
};

static struct left left;
static struct right right = {7, &left};

struct left *make_left(void) {
    left.value = 6;
    left.right = &right;
    return &left;
}

int right_value(struct left *left) { return left->right->value; }

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}
// CHECK-NEXT: use crate::__slate_types::left;
// CHECK-NEXT: use crate::__slate_types::right;
// CHECK-EMPTY:
// CHECK-NEXT: static mut left: left = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static mut right: right = {
// CHECK-NEXT:     let mut [[T_0:__t[0-9]+]]: right = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].value = 7i32;
// CHECK-NEXT:     [[T_0]].left = core::ptr::addr_of_mut!(left);
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: pub fn make_left() -> *mut left {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         left.value = 6;
// CHECK-NEXT:         left.right = core::ptr::addr_of_mut!(right);
// CHECK-NEXT:     }
// CHECK-NEXT:     core::ptr::addr_of_mut!(left)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn right_value(left__0: *mut left) -> i32 {
// CHECK-NEXT:     unsafe { (*(*left__0).right).value }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
