#include <stdio.h>
#include <stdint.h>
struct S { uint32_t len : 31; uint8_t wide : 1; uint32_t hash : 30; uint8_t type : 2; uint32_t next; };
struct __attribute__((packed)) P { char c; int a : 13; signed int b : 29; _Bool f : 1; };
int main(void) {
    struct S s = {0}; struct P p = {0};
    s.len = 0x7fffffff; s.wide = 1; s.hash = 12345; s.type = 3; s.next = 9;
    s.len -= 2;
    p.a = -7; p.b = -123456; p.f = 1; p.c = 'x';
    printf("%u %u %u %u %u %d %d %d %c %zu\n", s.len, s.wide, s.hash, s.type, s.next, p.a, p.b, p.f, p.c, sizeof p);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct S {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits4U0,
// CHECK-NEXT:     next: u32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct P {
// CHECK-NEXT:     c: i8,
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits5U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits4U0 {
// CHECK-NEXT:         pub bytes: [u8; 8],
// CHECK-NEXT:     }
// CHECK-NEXT:     #[derive(Clone, Copy)]
// CHECK-NEXT:     pub struct __SlateBits5U0 {
// CHECK-NEXT:         pub bytes: [u8; 6],
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn fflush(_0: *mut slate_support::FILE) -> i32;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits4U0 {
// CHECK-NEXT:     const fn __get_len(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 0, 31) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_len(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 31, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_wide(&self) -> u8 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 31, 1) as u8
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_wide(&mut self, value: u8) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 31, 1, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_hash(&self) -> u32 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 32, 30) as u32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_hash(&mut self, value: u32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 32, 30, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_type(&self) -> u8 {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 62, 2) as u8
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_type(&mut self, value: u8) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 62, 2, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl __slate_bits::__SlateBits5U0 {
// CHECK-NEXT:     const fn __get_a(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 0, 13) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_a(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 0, 13, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_b(&self) -> i32 {
// CHECK-NEXT:         bitint::load_bits_signed(&self.bytes, 13, 29) as i32
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_b(&mut self, value: i32) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 13, 29, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __get_f(&self) -> bool {
// CHECK-NEXT:         bitint::load_bits(&self.bytes, 42, 1) != 0
// CHECK-NEXT:     }
// CHECK-NEXT:     const fn __set_f(&mut self, value: bool) {
// CHECK-NEXT:         bitint::store_bits(&mut self.bytes, 42, 1, value as u128)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut s: S = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: S = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].__slate_bits_0.__set_len(0u32);
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut p: P = {
// CHECK-NEXT:         let mut [[T_1:__t[0-9]+]]: P = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_1]].c = 0i8;
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     };
// CHECK-NEXT:     s.__slate_bits_0.__set_len(2147483647u32);
// CHECK-NEXT:     s.__slate_bits_0.__set_wide(1u8);
// CHECK-NEXT:     s.__slate_bits_0.__set_hash(12345u32);
// CHECK-NEXT:     s.__slate_bits_0.__set_type(3u8);
// CHECK-NEXT:     s.next = 9;
// CHECK-NEXT:     let [[T_2:__t[0-9]+]] = ((s.__slate_bits_0.__get_len() as i32) - 2) as u32;
// CHECK-NEXT:     s.__slate_bits_0.__set_len([[T_2]]);
// CHECK-NEXT:     p.__slate_bits_0.__set_a(-7i32);
// CHECK-NEXT:     p.__slate_bits_0.__set_b(-123456i32);
// CHECK-NEXT:     p.__slate_bits_0.__set_f(true);
// CHECK-NEXT:     p.c = 120;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %u %u %u %u %d %d %d %c %zu\n".as_ptr(),
// CHECK-NEXT:             s.__slate_bits_0.__get_len() as i32,
// CHECK-NEXT:             s.__slate_bits_0.__get_wide() as i32,
// CHECK-NEXT:             s.__slate_bits_0.__get_hash() as i32,
// CHECK-NEXT:             s.__slate_bits_0.__get_type() as i32,
// CHECK-NEXT:             s.next,
// CHECK-NEXT:             p.__slate_bits_0.__get_a(),
// CHECK-NEXT:             p.__slate_bits_0.__get_b(),
// CHECK-NEXT:             p.__slate_bits_0.__get_f() as i32,
// CHECK-NEXT:             p.c as i32,
// CHECK-NEXT:             core::mem::size_of::<P>() as u64,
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
