#include <stdio.h>
#include "list.h"

int main(void) {
    struct list list = {1, -2, 40000, 14};
    struct list *ref = &list;
    printf("%d\n", list_mark(&ref, "_AD"));
    printf("%d\n", list_mark(&ref, "full"));
    printf("%d %u %u %d\n", list.fill, list.compress, list.count, list_fill(&list));
    shared_list.compress += 1;
    printf("%d %u %d\n", shared_list.fill, shared_list.count, list_fill(&shared_list));
    struct wide wide = {3, 41, 31};
    printf("%d\n", wide_bump(&wide, "wide"));
    printf("%d %u\n", (int)wide.value, wide.tag);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_types;
// CHECK-NEXT: #[path = "list.rs"]
// CHECK-NEXT: mod __slate_unit_list;
// CHECK-EMPTY:
// CHECK-NEXT: use crate::__slate_types::list;
// CHECK-NEXT: use crate::__slate_types::wide;
// CHECK-NEXT: use crate::__slate_unit_list::list_fill;
// CHECK-NEXT: use crate::__slate_unit_list::list_mark;
// CHECK-NEXT: use crate::__slate_unit_list::wide_bump;
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     static mut shared_list: list;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn fflush(_0: *mut slate_support::FILE) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut list: list = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: list = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].len = 1i64;
// CHECK-NEXT:         [[T_0]].__slate_bits_0.__set_fill(-2i32);
// CHECK-NEXT:         [[T_0]].__slate_bits_0.__set_compress(40000u32);
// CHECK-NEXT:         [[T_0]].__slate_bits_0.__set_count(14u32);
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let r#ref: *mut list = core::ptr::addr_of_mut!(list);
// CHECK-NEXT:     println!("{}", list_mark(&r#ref, c"_AD"));
// CHECK-NEXT:     println!("{}", list_mark(&r#ref, c"full"));
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %u %u %d\n".as_ptr(),
// CHECK-NEXT:             list.__slate_bits_0.__get_fill(),
// CHECK-NEXT:             list.__slate_bits_0.__get_compress() as i32,
// CHECK-NEXT:             list.__slate_bits_0.__get_count() as i32,
// CHECK-NEXT:             list_fill(core::ptr::addr_of_mut!(list) as *const list),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     let [[T_1:__t[0-9]+]] = ((unsafe {
// CHECK-NEXT:         (*core::ptr::addr_of!(shared_list.__slate_bits_0)).__get_compress() as i32
// CHECK-NEXT:     }) + 1) as u32;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*core::ptr::addr_of_mut!(shared_list.__slate_bits_0)).__set_compress([[T_1]])
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %u %d\n".as_ptr(),
// CHECK-NEXT:             (*core::ptr::addr_of!(shared_list.__slate_bits_0)).__get_fill(),
// CHECK-NEXT:             (*core::ptr::addr_of!(shared_list.__slate_bits_0)).__get_count() as i32,
// CHECK-NEXT:             list_fill(core::ptr::addr_of_mut!(shared_list) as *const list),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
// CHECK-NEXT:     let mut wide: wide = {
// CHECK-NEXT:         let mut [[T_2:__t[0-9]+]]: wide = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_2]].id = 3i32;
// CHECK-NEXT:         [[T_2]].__slate_bits_0
// CHECK-NEXT:             .__set_value(
// CHECK-NEXT:                 <bitint::BUint<200, 4, 32, bitint::A8>>::from_bint(
// CHECK-NEXT:                     <bitint::BInt<200, 4, 32, bitint::A8>>::from_i128(41 as i128),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             );
// CHECK-NEXT:         [[T_2]].__slate_bits_0.__set_tag(31u32);
// CHECK-NEXT:         [[T_2]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let __slate_printf_arg0 = wide_bump(&mut wide, c"wide");
// CHECK-NEXT:     println!("{}", __slate_printf_arg0);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %u\n".as_ptr(),
// CHECK-NEXT:             (wide.__slate_bits_0.__get_value().to_u128() as u32) as i32,
// CHECK-NEXT:             wide.__slate_bits_0.__get_tag() as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { fflush(core::ptr::null_mut()) };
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
