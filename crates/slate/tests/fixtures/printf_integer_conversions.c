#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum color { RED, GREEN, HIGH = 4000000000u };

static void mismatched_signs(unsigned u, int i, unsigned long ul, long l, enum color color) {
  printf("%d %u %ld %lu %d\n", u, i, ul, l, color);
  printf("%5d|%-12u|%012d\n", u, i, u);
}

static void narrow(int i, unsigned u, signed char c, unsigned char uc, short s, _Bool b) {
  printf("%hhd %hhu %hd %hu %hhx %hX %ho\n", i, u, i, u, i, u, i);
  printf("%hhd %hhu %hd %hhx %hhx %d %u\n", c, uc, s, c, uc, b, uc);
}

static void wide(intmax_t j, uintmax_t ju, size_t z, ptrdiff_t t, long long ll, unsigned long long ull) {
  printf("%ji %ju %zu %zx %td %lli %llu %llX %llo\n", j, ju, z, z, t, ll, ull, ull, ull);
}

static void flags(int i, unsigned u) {
  printf("[%5d][%-5d][%05d][%+d][%+5d][%-+5d][%+05d][%-05d][%0d][%-d]\n", i, i, i, i, i, i, i, i, i, i);
  printf("[%5u][%-5u][%05u][%8x][%-8X][%08x][%5o][%05o]\n", u, u, u, u, u, u, u, u);
  printf("[%.1d][%05.1d][%-5.1d][%.4u][%.8x][%2.8X][%-8.8x][%.1x]\n", i, i, i, u, u, u, u, u);
}

int main(void) {
  mismatched_signs(UINT_MAX, -1, ULONG_MAX, -1, HIGH);
  mismatched_signs(7, 7, 7, 7, GREEN);
  narrow(-1, 70000, -3, 200, -300, 1);
  narrow(300, 255, 127, 255, 32767, 0);
  wide(INTMAX_MIN, UINTMAX_MAX, SIZE_MAX, PTRDIFF_MIN, LLONG_MIN, ULLONG_MAX);
  wide(0, 0, 0, 0, 0, 0);
  flags(0, 0);
  flags(-42, 48879);
  flags(INT_MIN, UINT_MAX);
  flags(INT_MAX, 1);
  printf("%d%% of {%u} %%d %i\n", 50, 3u, 'a');
  printf("100%%");
  printf("%%\n");
  printf("%#x %.3d %.0d % d %*d\n", 0, -5, 0, 5, 4, 2);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu i686-unknown-linux-gnu aarch64-unknown-linux-gnu armv7-unknown-linux-gnueabihf
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: fn mismatched_signs(u: u32, i: i32, ul: u64, l: i64, color: u32) {
// X86_64-UNKNOWN-LINUX-GNU-NEXT:     println!("{} {} {} {} {}", u as i32, i as u32, ul as i64, l as u64, color as i32);
// I686-UNKNOWN-LINUX-GNU-NEXT: fn mismatched_signs(u: u32, i: i32, ul: u32, l: i32, color: u32) {
// I686-UNKNOWN-LINUX-GNU-NEXT:     println!("{} {} {} {} {}", u as i32, i as u32, ul as i32, l as u32, color as i32);
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: fn mismatched_signs(u: u32, i: i32, ul: u64, l: i64, color: u32) {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:     println!("{} {} {} {} {}", u as i32, i as u32, ul as i64, l as u64, color as i32);
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: fn mismatched_signs(u: u32, i: i32, ul: u32, l: i32, color: u32) {
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:     println!("{} {} {} {} {}", u as i32, i as u32, ul as i32, l as u32, color as i32);
// CHECK-NEXT:     println!("{:5}|{:<12}|{:012}", u as i32, i as u32, u as i32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn narrow(i: i32, u: u32, c: i8, uc: u8, s: i16, b: bool) {
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {} {:x} {:X} {:o}",
// CHECK-NEXT:         i as i8,
// CHECK-NEXT:         u as u8,
// CHECK-NEXT:         i as i16,
// CHECK-NEXT:         u as u16,
// CHECK-NEXT:         i as u8,
// CHECK-NEXT:         u as u16,
// CHECK-NEXT:         i as u16
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {:x} {:x} {} {}",
// CHECK-NEXT:         c as i32,
// CHECK-NEXT:         uc as i32,
// CHECK-NEXT:         s as i32,
// CHECK-NEXT:         c as u8,
// CHECK-NEXT:         uc as i32,
// CHECK-NEXT:         b as i32,
// CHECK-NEXT:         uc as i32
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// X86_64-UNKNOWN-LINUX-GNU-NEXT: fn wide(j: i64, ju: u64, z: u64, t: i64, ll: i64, ull: u64) {
// I686-UNKNOWN-LINUX-GNU-NEXT: fn wide(j: i64, ju: u64, z: u32, t: i32, ll: i64, ull: u64) {
// AARCH64-UNKNOWN-LINUX-GNU-NEXT: fn wide(j: i64, ju: u64, z: u64, t: i64, ll: i64, ull: u64) {
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT: fn wide(j: i64, ju: u64, z: u32, t: i32, ll: i64, ull: u64) {
// CHECK-NEXT:     println!("{} {} {} {:x} {} {} {} {:X} {:o}", j, ju, z, z, t, ll, ull, ull, ull);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn flags(i: i32, u: u32) {
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "[{:5}][{:<5}][{:05}][{:+}][{:+5}][{:<+5}][{:+05}][{:<5}][{}][{}]",
// CHECK-NEXT:         i,
// CHECK-NEXT:         i,
// CHECK-NEXT:         i,
// CHECK-NEXT:         i,
// CHECK-NEXT:         i,
// CHECK-NEXT:         i,
// CHECK-NEXT:         i,
// CHECK-NEXT:         i,
// CHECK-NEXT:         i,
// CHECK-NEXT:         i
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "[{:5}][{:<5}][{:05}][{:8x}][{:<8X}][{:08x}][{:5o}][{:05o}]",
// CHECK-NEXT:         u,
// CHECK-NEXT:         u,
// CHECK-NEXT:         u,
// CHECK-NEXT:         u,
// CHECK-NEXT:         u,
// CHECK-NEXT:         u,
// CHECK-NEXT:         u,
// CHECK-NEXT:         u
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "[{}][{:5}][{:<5}][{:04}][{:08x}][{:08X}][{:08x}][{:x}]",
// CHECK-NEXT:         i,
// CHECK-NEXT:         i,
// CHECK-NEXT:         i,
// CHECK-NEXT:         u,
// CHECK-NEXT:         u,
// CHECK-NEXT:         u,
// CHECK-NEXT:         u,
// CHECK-NEXT:         u
// CHECK-NEXT:     );
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     mismatched_signs(
// CHECK-NEXT:         2147483647u32.wrapping_mul(2u32).wrapping_add(1),
// CHECK-NEXT:         -1,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         9223372036854775807u64.wrapping_mul(2u64).wrapping_add(1),
// I686-UNKNOWN-LINUX-GNU-NEXT:         2147483647u32.wrapping_mul(2u32).wrapping_add(1),
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         9223372036854775807u64.wrapping_mul(2u64).wrapping_add(1),
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         2147483647u32.wrapping_mul(2u32).wrapping_add(1),
// CHECK-NEXT:         -1,
// CHECK-NEXT:         4000000000,
// CHECK-NEXT:     );
// CHECK-NEXT:     mismatched_signs(7, 7, 7, 7, 1);
// CHECK-NEXT:     narrow(-1, 70000, -3, 200, -300, true);
// CHECK-NEXT:     narrow(300, 255, 127, 255, 32767, false);
// CHECK-NEXT:     wide(
// CHECK-NEXT:         -9223372036854775807i64 - 1i64,
// CHECK-NEXT:         18446744073709551615,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         18446744073709551615,
// X86_64-UNKNOWN-LINUX-GNU-NEXT:         -9223372036854775807i64 - 1i64,
// I686-UNKNOWN-LINUX-GNU-NEXT:         4294967295,
// I686-UNKNOWN-LINUX-GNU-NEXT:         -2147483647i32 - 1i32,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         18446744073709551615,
// AARCH64-UNKNOWN-LINUX-GNU-NEXT:         -9223372036854775807i64 - 1i64,
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         4294967295,
// ARMV7-UNKNOWN-LINUX-GNUEABIHF-NEXT:         -2147483647i32 - 1i32,
// CHECK-NEXT:         -9223372036854775807i64 - 1i64,
// CHECK-NEXT:         9223372036854775807u64.wrapping_mul(2u64).wrapping_add(1),
// CHECK-NEXT:     );
// CHECK-NEXT:     wide(0, 0, 0, 0, 0, 0);
// CHECK-NEXT:     flags(0, 0);
// CHECK-NEXT:     flags(-42, 48879);
// CHECK-NEXT:     flags(
// CHECK-NEXT:         slate_support::INT_MIN as i32,
// CHECK-NEXT:         2147483647u32.wrapping_mul(2u32).wrapping_add(1),
// CHECK-NEXT:     );
// CHECK-NEXT:     flags(slate_support::INT_MAX as i32, 1);
// CHECK-NEXT:     println!("{}% of {{[{][{]}}{}}} %d {}", 50i32, 3u32, b'a' as i32);
// CHECK-NEXT:     print!("100%");
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     println!("%");
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%#x %.3d %.0d % d %*d\n".as_ptr(),
// CHECK-NEXT:             0i32,
// CHECK-NEXT:             -5i32,
// CHECK-NEXT:             0i32,
// CHECK-NEXT:             5i32,
// CHECK-NEXT:             4i32,
// CHECK-NEXT:             2i32,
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
