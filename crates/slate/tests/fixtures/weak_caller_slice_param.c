#include <stdio.h>

typedef struct {
    unsigned long value;
} entry_t;

struct table {
    int users;
    entry_t *entries;
};

static entry_t entries[8] = {{1}, {2}, {3}, {4}, {5}, {6}, {7}, {8}};
static struct table root = {1, entries};

static inline entry_t *entry_offset(entry_t *base, unsigned long address) {
    return base + (address & 7);
}

#define table_offset(t, address) entry_offset((t)->entries, (address))
#define root_offset(address) table_offset(&root, (address))

__attribute__((weak)) unsigned long lookup(unsigned long address) {
    entry_t *entry = root_offset(address);
    return entry->value;
}

__attribute__((weak)) unsigned long lookup_direct(unsigned long address) {
    return entry_offset(root.entries, address)->value;
}

int main(void) {
    printf("%lu %lu\n", lookup(3), lookup(12));
    printf("%lu %lu\n", lookup_direct(5), lookup_direct(15));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! root_offset {
// CHECK-NEXT:     ($address:expr) => {
// CHECK-NEXT:         table_offset!(core::ptr::addr_of_mut!(root), $address)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! table_offset {
// CHECK-NEXT:     ($t:expr, $address:expr) => {
// CHECK-NEXT:         entry_offset(unsafe { (*$t).entries }, $address)
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_weak_caller_slice_param_c_3 {
// CHECK-NEXT:     value: u64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct table {
// CHECK-NEXT:     users: i32,
// CHECK-NEXT:     entries: *mut __SlateRecord_weak_caller_slice_param_c_3,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut entries: __SlateAlign16<[__SlateRecord_weak_caller_slice_param_c_3; 8]> = __SlateAlign16(
// CHECK-NEXT:     [
// CHECK-NEXT:         __SlateRecord_weak_caller_slice_param_c_3 {
// CHECK-NEXT:             value: 1u64,
// CHECK-NEXT:         },
// CHECK-NEXT:         __SlateRecord_weak_caller_slice_param_c_3 {
// CHECK-NEXT:             value: 2u64,
// CHECK-NEXT:         },
// CHECK-NEXT:         __SlateRecord_weak_caller_slice_param_c_3 {
// CHECK-NEXT:             value: 3u64,
// CHECK-NEXT:         },
// CHECK-NEXT:         __SlateRecord_weak_caller_slice_param_c_3 {
// CHECK-NEXT:             value: 4u64,
// CHECK-NEXT:         },
// CHECK-NEXT:         __SlateRecord_weak_caller_slice_param_c_3 {
// CHECK-NEXT:             value: 5u64,
// CHECK-NEXT:         },
// CHECK-NEXT:         __SlateRecord_weak_caller_slice_param_c_3 {
// CHECK-NEXT:             value: 6u64,
// CHECK-NEXT:         },
// CHECK-NEXT:         __SlateRecord_weak_caller_slice_param_c_3 {
// CHECK-NEXT:             value: 7u64,
// CHECK-NEXT:         },
// CHECK-NEXT:         __SlateRecord_weak_caller_slice_param_c_3 {
// CHECK-NEXT:             value: 8u64,
// CHECK-NEXT:         },
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut root: table = table {
// CHECK-NEXT:     users: 1i32,
// CHECK-NEXT:     entries: unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!(entries.0)
// CHECK-NEXT:             as *mut __SlateRecord_weak_caller_slice_param_c_3
// CHECK-NEXT:     },
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: fn entry_offset(
// CHECK-NEXT:     base: *mut __SlateRecord_weak_caller_slice_param_c_3,
// CHECK-NEXT:     address: u64,
// CHECK-NEXT: ) -> *mut __SlateRecord_weak_caller_slice_param_c_3 {
// CHECK-NEXT:     unsafe { base.add((address & 7) as usize) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn lookup(address: u64) -> u64 {
// CHECK-NEXT:     let entry: *mut __SlateRecord_weak_caller_slice_param_c_3 = root_offset!(address);
// CHECK-NEXT:     unsafe { (*entry).value }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn lookup_direct(address: u64) -> u64 {
// CHECK-NEXT:     unsafe { (*entry_offset(root.entries, address)).value }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%lu %lu\n".as_ptr(), lookup(3u64), lookup(12u64)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%lu %lu\n".as_ptr(),
// CHECK-NEXT:             lookup_direct(5u64),
// CHECK-NEXT:             lookup_direct(15u64),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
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
