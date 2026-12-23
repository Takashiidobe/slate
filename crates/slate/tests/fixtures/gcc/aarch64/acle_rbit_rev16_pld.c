#include <arm_acle.h>
#include <stdint.h>
#include <stdio.h>

static int touched = 0;

__attribute__((noinline)) static const void *bump(const void *p) {
  touched += 1;
  return p;
}

__attribute__((noinline)) static void check(uint32_t x, unsigned long l, uint64_t ll) {
  printf("%08x %016lx %016llx\n",
         (unsigned)__rbit(x),
         __rbitl(l),
         (unsigned long long)__rbitll(ll));
  printf("%08x %016lx %016llx\n",
         (unsigned)__rev16(x),
         __rev16l(l),
         (unsigned long long)__rev16ll(ll));
  __pld(&x);
  __pldir(&l);
  __pldx(0, 0, 0, bump(&ll));
  printf("touched %d\n", touched);
}

int main(int argc, char **argv) {
  (void)argv;
  check(0x12345678u * (uint32_t)argc,
        0x0123456789abcdeful * (unsigned long)argc,
        0xdeadbeefcafebabeull * (uint64_t)argc);
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __rev16(__value: u32) -> u32 {
// CHECK-NEXT:     (__value as u32).swap_bytes().rotate_right(16u32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __rev16l(__value: u64) -> u64 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let __slate_rev16: u64 = __value as u64;
// CHECK-NEXT:         (__slate_rev16 & 71777214294589695u64) << 8u32
// CHECK-NEXT:             | __slate_rev16 >> 8u32 & 71777214294589695u64
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __rev16ll(__value: u64) -> u64 {
// CHECK-NEXT:     {
// CHECK-NEXT:         let __slate_rev16: u64 = __value as u64;
// CHECK-NEXT:         (__slate_rev16 & 71777214294589695u64) << 8u32
// CHECK-NEXT:             | __slate_rev16 >> 8u32 & 71777214294589695u64
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __rbit(__value: u32) -> u32 {
// CHECK-NEXT:     u32::reverse_bits(__value)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __rbitl(__value: u64) -> u64 {
// CHECK-NEXT:     __value.reverse_bits()
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn __rbitll(__value: u64) -> u64 {
// CHECK-NEXT:     u64::reverse_bits(__value)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut touched: i32 = 0;
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn bump(p: *const ()) -> *const () {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         touched += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     p
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn check(mut x: u32, mut l: u64, mut ll: u64) {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%08x %016lx %016llx\n".as_ptr(),
// CHECK-NEXT:             __rbit(x) as u32,
// CHECK-NEXT:             __rbitl(l),
// CHECK-NEXT:             __rbitll(ll) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%08x %016lx %016llx\n".as_ptr(),
// CHECK-NEXT:             __rev16(x) as u32,
// CHECK-NEXT:             __rev16l(l),
// CHECK-NEXT:             __rev16ll(ll) as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     {
// CHECK-NEXT:         let _ = bump(core::ptr::addr_of_mut!(ll) as *const ());
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("touched {}", unsafe { touched });
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut u8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     check(
// CHECK-NEXT:         0x12345678u32.wrapping_mul(argc as u32),
// CHECK-NEXT:         0x0123456789abcdefu64.wrapping_mul(argc as u64),
// CHECK-NEXT:         0xdeadbeefcafebabeu64.wrapping_mul(argc as u64),
// CHECK-NEXT:     );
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
