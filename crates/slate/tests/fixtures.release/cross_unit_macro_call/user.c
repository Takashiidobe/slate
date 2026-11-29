#include "api.h"

int user(struct item *p) {
    int total = SET(p, p->k + 1);
    total += MAYBE(p);
    total += MAYBE(0);
    return total + GET(p) + item_get(p);
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}
// CHECK-NEXT: use crate::__slate_types::item;
// CHECK-NEXT: use crate::__slate_unit_api::item_get;
// CHECK-NEXT: use crate::__slate_unit_api::item_maybe;
// CHECK-NEXT: use crate::__slate_unit_api::item_set;
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! GET {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         unsafe { item_get(&(*$p)) }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! MAYBE__2 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         unsafe { item_maybe(None) }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! MAYBE {
// CHECK-NEXT:     ($p:expr) => {
// CHECK-NEXT:         unsafe { item_maybe((($p) as *mut item).as_mut()) }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SET {
// CHECK-NEXT:     ($p:expr, $v:expr) => {
// CHECK-NEXT:         {
// CHECK-NEXT:             let __t = $v;
// CHECK-NEXT:             unsafe { item_set(&mut (*$p), __t) }
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn user(p: &mut item) -> i32 {
// CHECK-NEXT:     let mut total: i32 = SET!(p as *mut item, (*p).k + 1);
// CHECK-NEXT:     total += MAYBE!(p as *mut item);
// CHECK-NEXT:     total += MAYBE__2!();
// CHECK-NEXT:     total + GET!(p as *mut item) + item_get(p)
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
