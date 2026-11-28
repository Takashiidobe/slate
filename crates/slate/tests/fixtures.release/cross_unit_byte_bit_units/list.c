#include <string.h>
#include "list.h"

struct list shared_list = {7, -3, 9, 2};

int list_mark(struct list **ref, const char *name) {
    struct list *list = *ref;
    if (list->count >= 15) {
        return 0;
    }
    list->count++;
    list->fill -= 5;
    return (int)strlen(name);
}

int list_fill(const struct list *list) { return list->fill + (int)list->compress; }

int wide_bump(struct wide *wide, const char *name) {
    wide->value += 1;
    wide->tag++;
    return (int)strlen(name) + wide->id;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}
// CHECK-NEXT: use crate::__slate_types::list;
// CHECK-NEXT: use crate::__slate_types::wide;
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: static mut shared_list: list = {
// CHECK-NEXT:     let mut [[T_0:__t[0-9]+]]: list = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].len = 7i64;
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_fill(-3i32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_compress(9u32);
// CHECK-NEXT:     [[T_0]].__slate_bits_0.__set_count(2u32);
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::strlen;
// CHECK-EMPTY:
// CHECK-NEXT: pub fn list_mark(r#ref: &*mut list, name: &core::ffi::CStr) -> i32 {
// CHECK-NEXT:     let list: *mut list = *r#ref;
// CHECK-NEXT:     if (unsafe { (*list).__slate_bits_0.__get_count() as i32 }) >= 15 {
// CHECK-NEXT:         return 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[T_0]] = ((unsafe { (*list).__slate_bits_0.__get_count() as i32 }) + 1) as u32;
// CHECK-NEXT:     unsafe { (*list).__slate_bits_0.__set_count([[T_0]]) };
// CHECK-NEXT:     let [[T_1:__t[0-9]+]] = (unsafe { (*list).__slate_bits_0.__get_fill() }) - 5;
// CHECK-NEXT:     unsafe { (*list).__slate_bits_0.__set_fill([[T_1]]) };
// CHECK-NEXT:     (name.count_bytes() as u64) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn list_fill(list: *const list) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*list).__slate_bits_0.__get_fill()
// CHECK-NEXT:             + ((*list).__slate_bits_0.__get_compress() as i32)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn wide_bump(wide: &mut wide, name: &core::ffi::CStr) -> i32 {
// CHECK-NEXT:     let [[T_0]] = unsafe {
// CHECK-NEXT:         (*wide).__slate_bits_0
// CHECK-NEXT:             .__get_value()
// CHECK-NEXT:             .wrapping_add(
// CHECK-NEXT:                 <bitint::BUint<200, 4, 32, bitint::A8>>::from_bint(
// CHECK-NEXT:                     <bitint::BInt<200, 4, 32, bitint::A8>>::from_i128(1 as i128),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { (*wide).__slate_bits_0.__set_value([[T_0]]) };
// CHECK-NEXT:     let [[T_1]] = ((unsafe { (*wide).__slate_bits_0.__get_tag() as i32 }) + 1) as u32;
// CHECK-NEXT:     unsafe { (*wide).__slate_bits_0.__set_tag([[T_1]]) };
// CHECK-NEXT:     ((name.count_bytes() as u64) as i32) + (*wide).id
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
