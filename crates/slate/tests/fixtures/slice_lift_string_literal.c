#include <stddef.h>
#include <stdio.h>

static const int table[3] = {1, 2, 3};

static int compare(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        int diff = (a[i] | 0x20) - b[i];
        if (diff) return diff;
    }
    return 0;
}

static int sum(const char *bytes, size_t n) {
    int total = 0;
    for (size_t i = 0; i < n; i++) total += bytes[i];
    return total;
}

static int sum_or_clear(char *bytes, size_t n, int clear) {
    int total = 0;
    for (size_t i = 0; i < n; i++) {
        total += bytes[i];
        if (clear) bytes[i] = 0;
    }
    return total;
}

static int add_or_clear(int *values, size_t n, int clear) {
    int total = 0;
    for (size_t i = 0; i < n; i++) {
        total += values[i];
        if (clear) values[i] = 0;
    }
    return total;
}

static int clear_local(int *values, size_t n) {
    int total = 0;
    for (size_t i = 0; i < n; i++) {
        total += values[i];
        values[i] = 0;
    }
    return total;
}

int main(int argc, char **argv) {
    char buffer[6] = "INITY";
    int numbers[3] = {4, 5, 6};
    const char *p = argc > 100 ? argv[0] : buffer;
    printf("%d\n", compare(p, "inity", 5));
    printf("%d %d\n", sum("abc", 3), sum("abc" + 1, 2));
    printf("%d %d\n", sum("abc", 0), sum("abc", 4));
    printf("%d\n", sum_or_clear("abc", 4, 0));
    printf("%d\n", add_or_clear((int *)table, 3, 0));
    printf("%d %d\n", clear_local(numbers, 3), numbers[0]);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static table: [i32; 3] = [1, 2, 3];
// CHECK-EMPTY:
// CHECK-NEXT: fn compare(a: *const i8, b: &[i8]) -> i32 {
// CHECK-NEXT:     let n: u64 = b.len() as u64;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         let diff: i32 = ((unsafe { *a.add(i as usize) as i32 }) | 0x20)
// CHECK-NEXT:             - (b[i as usize] as i32);
// CHECK-NEXT:         if diff != 0 {
// CHECK-NEXT:             return diff;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn sum(bytes: &[i8]) -> i32 {
// CHECK-NEXT:     let n: u64 = bytes.len() as u64;
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         total += bytes[i as usize] as i32;
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn sum_or_clear(bytes: *mut i8, n: u64, clear: i32) -> i32 {
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         total += unsafe { *bytes.add(i as usize) as i32 };
// CHECK-NEXT:         if clear != 0 {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 *bytes.add(i as usize) = 0;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn add_or_clear(values: *mut i32, n: u64, clear: i32) -> i32 {
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         total += unsafe { *values.add(i as usize) };
// CHECK-NEXT:         if clear != 0 {
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 *values.add(i as usize) = 0;
// CHECK-NEXT:             }
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn clear_local(values: &mut [i32]) -> i32 {
// CHECK-NEXT:     let n: u64 = values.len() as u64;
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for i in 0..n {
// CHECK-NEXT:         total += values[i as usize];
// CHECK-NEXT:         values[i as usize] = 0;
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     let mut buffer: [i8; 6] = slate_support::__slate_chars(b"INITY\0");
// CHECK-NEXT:     let mut numbers: [i32; 3] = [4, 5, 6];
// CHECK-NEXT:     let p: *const i8 = (if argc > 100 {
// CHECK-NEXT:         unsafe { *argv.add(0) }
// CHECK-NEXT:     } else {
// CHECK-NEXT:         buffer.as_mut_ptr()
// CHECK-NEXT:     }) as *const i8;
// CHECK-NEXT:     println!("{}", compare(p, &[105i8, 110i8, 105i8, 116i8, 121i8]));
// CHECK-NEXT:     println!("{} {}", sum(&[97i8, 98i8, 99i8]), sum(&[98i8, 99i8]));
// CHECK-NEXT:     println!("{} {}", sum(&[]), sum(&[97i8, 98i8, 99i8, 0i8]));
// CHECK-NEXT:     println!("{}", sum_or_clear(c"abc".as_ptr() as *mut i8, 4u64, 0i32));
// CHECK-NEXT:     println!("{}", add_or_clear(core::ptr::addr_of!(table) as *mut i32, 3u64, 0i32));
// CHECK-NEXT:     println!("{} {}", clear_local(numbers.as_mut_slice()), numbers[0]);
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: unsafe extern "C-unwind" fn main(
// CHECK-NEXT:     argc: i32,
// CHECK-NEXT:     argv: *mut *mut core::ffi::c_char,
// CHECK-NEXT:     envp: *mut *mut core::ffi::c_char,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     unsafe { __slate_main(argc as _, argv as _) }
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
