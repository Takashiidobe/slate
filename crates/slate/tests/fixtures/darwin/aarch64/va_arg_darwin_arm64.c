#include <stdio.h>
#include <stdarg.h>

struct small { int a, b; };
struct big { long a, b, c; };
struct hfa { double x, y; };
struct quad { double a, b, c, d; };
struct wide { _Alignas(16) long a; long b; };

int take_int(va_list ap) { return va_arg(ap, int); }
char take_char(va_list ap) { return (char)va_arg(ap, int); }
double take_double(va_list ap) { return va_arg(ap, double); }
long double take_long_double(va_list ap) { return va_arg(ap, long double); }
char *take_pointer(va_list ap) { return va_arg(ap, char *); }
__int128 take_int128(va_list ap) { return va_arg(ap, __int128); }
struct small take_small(va_list ap) { return va_arg(ap, struct small); }
struct big take_big(va_list ap) { return va_arg(ap, struct big); }
struct hfa take_hfa(va_list ap) { return va_arg(ap, struct hfa); }
struct quad take_quad(va_list ap) { return va_arg(ap, struct quad); }
struct wide take_wide(va_list ap) { return va_arg(ap, struct wide); }

long sum(int count, ...) {
  va_list ap;
  va_start(ap, count);
  long total = 0;
  for (int i = 0; i < count; i++)
    total += va_arg(ap, int);
  struct big b = va_arg(ap, struct big);
  va_end(ap);
  return total + b.a + b.c;
}

int main(void) {
  struct big b = {100, 200, 300};
  printf("%ld\n", sum(3, 4, 5, 6, b));
  return 0;
}

// SLATE-FILECHECK-BEGIN aarch64-apple-darwin
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_darwin_arm64_va {
// CHECK-NEXT:     pub unsafe fn arg<L, T>(list: *mut L) -> T {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             let cursor = &mut *(list as *mut *const u8);
// CHECK-NEXT:             let align = core::mem::align_of::<T>().max(8);
// CHECK-NEXT:             *cursor = cursor.map_addr(|address| (address + align - 1) & !(align - 1));
// CHECK-NEXT:             let value = core::ptr::read(*cursor as *const T);
// CHECK-NEXT:             *cursor = cursor.add(core::mem::size_of::<T>().next_multiple_of(8));
// CHECK-NEXT:             value
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-EMPTY:
// CHECK-NEXT:     pub unsafe fn indirect<L, T>(list: *mut L) -> T {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             let cursor = &mut *(list as *mut *const *const T);
// CHECK-NEXT:             let value = core::ptr::read(*cursor).read();
// CHECK-NEXT:             *cursor = cursor.add(1);
// CHECK-NEXT:             value
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct small {
// CHECK-NEXT:     a: i32,
// CHECK-NEXT:     b: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct big {
// CHECK-NEXT:     a: i64,
// CHECK-NEXT:     b: i64,
// CHECK-NEXT:     c: i64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct hfa {
// CHECK-NEXT:     x: f64,
// CHECK-NEXT:     y: f64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct quad {
// CHECK-NEXT:     a: f64,
// CHECK-NEXT:     b: f64,
// CHECK-NEXT:     c: f64,
// CHECK-NEXT:     d: f64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct wide {
// CHECK-NEXT:     a: i64,
// CHECK-NEXT:     b: i64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn take_int(mut ap: &i8) -> i32 {
// CHECK-NEXT:     unsafe { __slate_darwin_arm64_va::arg::<_, i32>(core::ptr::addr_of_mut!(ap)) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn take_char(mut ap: &i8) -> i8 {
// CHECK-NEXT:     unsafe { __slate_darwin_arm64_va::arg::<_, i32>(core::ptr::addr_of_mut!(ap)) as i8 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn take_double(mut ap: &i8) -> f64 {
// CHECK-NEXT:     unsafe { __slate_darwin_arm64_va::arg::<_, f64>(core::ptr::addr_of_mut!(ap)) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn take_long_double(mut ap: &i8) -> f64 {
// CHECK-NEXT:     unsafe { __slate_darwin_arm64_va::arg::<_, f64>(core::ptr::addr_of_mut!(ap)) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn take_pointer(mut ap: &i8) -> *mut i8 {
// CHECK-NEXT:     unsafe { __slate_darwin_arm64_va::arg::<_, *mut i8>(core::ptr::addr_of_mut!(ap)) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn take_int128(mut ap: &i8) -> i128 {
// CHECK-NEXT:     unsafe { __slate_darwin_arm64_va::arg::<_, i128>(core::ptr::addr_of_mut!(ap)) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn take_small(mut ap: &i8) -> small {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_darwin_arm64_va::arg::<_, small>(core::ptr::addr_of_mut!(ap))
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn take_big(mut ap: &i8) -> big {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_darwin_arm64_va::indirect::<_, big>(core::ptr::addr_of_mut!(ap))
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn take_hfa(mut ap: &i8) -> hfa {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_darwin_arm64_va::arg::<_, hfa>(core::ptr::addr_of_mut!(ap))
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn take_quad(mut ap: &i8) -> quad {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_darwin_arm64_va::arg::<_, quad>(core::ptr::addr_of_mut!(ap))
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn take_wide(mut ap: &i8) -> wide {
// CHECK-NEXT:     return unsafe {
// CHECK-NEXT:         __slate_darwin_arm64_va::arg::<_, wide>(core::ptr::addr_of_mut!(ap))
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C-unwind" fn sum(count: i32, mut __va_args: ...) -> i64 {
// CHECK-NEXT:     let mut ap: *mut i8 = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::ffi::VaList<'_>, *mut i8>(__va_args.clone())
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut total: i64 = 0;
// CHECK-NEXT:     for i in 0..count {
// CHECK-NEXT:         total += unsafe {
// CHECK-NEXT:             __slate_darwin_arm64_va::arg::<_, i32>(core::ptr::addr_of_mut!(ap)) as i64
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     let b: big = unsafe {
// CHECK-NEXT:         __slate_darwin_arm64_va::indirect::<_, big>(core::ptr::addr_of_mut!(ap))
// CHECK-NEXT:     };
// CHECK-NEXT:     total + b.a + b.c
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let b: big = big { a: 100, b: 200, c: 300 };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%ld\n".as_ptr(), sum(3, 4i32, 5i32, 6i32, b)) };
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
