#include <stdio.h>
#include <string.h>

struct pm_api_info { int api_id; char api_name[24]; unsigned char api_name_len; };

#define PM_API(id) { id, #id, strlen(#id) }

enum { PM_GET_API_VERSION = 1, PM_FORCE_POWERDOWN = 8 };

static struct pm_api_info pm_api_list[] = {
    PM_API(PM_GET_API_VERSION),
    PM_API(PM_FORCE_POWERDOWN),
};

static const int ordered = strcmp("abc", "abd") < 0;
static const int equal_prefix = memcmp("slate", "slab", 3) == 0;

int main(void) {
    for (unsigned i = 0; i < sizeof pm_api_list / sizeof pm_api_list[0]; i++)
        printf("%d %s %u\n", pm_api_list[i].api_id, pm_api_list[i].api_name,
               pm_api_list[i].api_name_len);
    printf("%d %d\n", ordered, equal_prefix);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct pm_api_info {
// CHECK-NEXT:     api_id: i32,
// CHECK-NEXT:     api_name: [i8; 24],
// CHECK-NEXT:     api_name_len: u8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: const PM_GET_API_VERSION: u32 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: const PM_FORCE_POWERDOWN: u32 = 8;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut pm_api_list: __SlateAlign16<[pm_api_info; 2]> = __SlateAlign16(
// CHECK-NEXT:     [
// CHECK-NEXT:         pm_api_info {
// CHECK-NEXT:             api_id: PM_GET_API_VERSION as i32,
// CHECK-NEXT:             api_name: slate_support::__slate_chars(b"PM_GET_API_VERSION\0\0\0\0\0\0"),
// CHECK-NEXT:             api_name_len: 18u8,
// CHECK-NEXT:         },
// CHECK-NEXT:         pm_api_info {
// CHECK-NEXT:             api_id: PM_FORCE_POWERDOWN as i32,
// CHECK-NEXT:             api_name: slate_support::__slate_chars(b"PM_FORCE_POWERDOWN\0\0\0\0\0\0"),
// CHECK-NEXT:             api_name_len: 18u8,
// CHECK-NEXT:         },
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static ordered: i32 = true as i32;
// CHECK-EMPTY:
// CHECK-NEXT: static equal_prefix: i32 = true as i32;
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<[pm_api_info; 2]>() as u64)
// CHECK-NEXT:             / (core::mem::size_of::<pm_api_info>() as u64) {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%d %s %u\n".as_ptr(),
// CHECK-NEXT:                 pm_api_list.0[i as usize].api_id,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(pm_api_list.0[i as usize].api_name) as *mut i8,
// CHECK-NEXT:                 pm_api_list.0[i as usize].api_name_len as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     println!("{} {}", unsafe { ordered }, unsafe { equal_prefix });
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
