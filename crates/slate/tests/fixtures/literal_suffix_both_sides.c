#include <stdio.h>
#include <string.h>

#define SAME() ((3000000000LL + 1LL) == (2999999999LL + 2LL))
#define ABOVE() ((2000000000LL + 2000000000LL) > (1000000000LL + 1000000000LL))
#define SHIFTED(x) ((x) << 1LL)

static long long widen(long long value) {
    return value;
}

int main(void) {
    char      buffer[4];
    long long total   = widen(7);
    int       written = (char)127 + (unsigned char)200;

    memset(buffer, 1, sizeof(buffer));
    total += (long long)5;

    printf("%d %d\n", SAME(), ABOVE());
    printf("%lld %d %d\n", total, written, buffer[3]);
    printf("%lld\n", SHIFTED(3LL));
    printf("%d\n", (long long)40 == total + 28);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! ABOVE {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         2000000000i64 + 2000000000i64 > 1000000000i64 + 1000000000i64
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SAME {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         3000000000i64 + 1i64 == 2999999999i64 + 2i64
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SHIFTED {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         ($x) << 1i64
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn widen(value: i64) -> i64 {
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut buffer: [i8; 4] = [0i8; 4];
// CHECK-NEXT:     let mut total: i64 = widen(7i64);
// CHECK-NEXT:     let written: i32 = ((127i32 as i8) as i32) + ((200i32 as u8) as i32);
// CHECK-NEXT:     buffer[0usize..4usize].fill((1i32 as i32) as i8);
// CHECK-NEXT:     total += 5i32 as i64;
// CHECK-NEXT:     println!("{} {}", SAME!() as i32, ABOVE!() as i32);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%lld %d %d\n".as_ptr(), total, written, buffer[3] as i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%lld\n".as_ptr(), SHIFTED!(3i64)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("{}", ((40i32 as i64) == total + 28) as i32);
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
