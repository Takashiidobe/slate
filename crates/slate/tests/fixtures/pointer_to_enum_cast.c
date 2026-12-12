/* { dg-options "-std=c23" } */
#include <stdint.h>
#include <stdio.h>

enum model { MODEL_A, MODEL_B, MODEL_C = 7 };
enum wide { WIDE_MAX = 0x100000000LL };
enum small : unsigned char { SMALL_X = 1 };

struct match { const void *data; };
static const struct match table[] = { { (void *)MODEL_B }, { (void *)MODEL_C } };

static const void *match_data(int i) { return table[i].data; }

int main(void) {
    enum model m = (enum model)match_data(1);
    enum wide w = (enum wide)(void *)(uintptr_t)0x80000007u;
    enum small s = (enum small)(void *)(uintptr_t)0x1ff;
    printf("%d %d %llx %d\n", (enum model)match_data(0), m, (unsigned long long)w, s);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-std=c23" }
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct r#match {
// CHECK-NEXT:     data: *const (),
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: const MODEL_B: u32 = 1;
// CHECK-EMPTY:
// CHECK-NEXT: const MODEL_C: u32 = 7;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static table: __SlateAlign16<[r#match; 2]> = __SlateAlign16(
// CHECK-NEXT:     [
// CHECK-NEXT:         r#match {
// CHECK-NEXT:             data: ((MODEL_B as i32) as *mut ()) as *const (),
// CHECK-NEXT:         },
// CHECK-NEXT:         r#match {
// CHECK-NEXT:             data: ((MODEL_C as i32) as *mut ()) as *const (),
// CHECK-NEXT:         },
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn match_data(i: i32) -> *const () {
// CHECK-NEXT:     table.0[i as usize].data
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let m: u32 = (match_data(1i32) as u32) as u32;
// CHECK-NEXT:     let w: u64 = (((0x80000007u32 as u64) as *mut ()) as u64) as u64;
// CHECK-NEXT:     let s: u8 = (((0x1ffi32 as u64) as *mut ()) as u8) as u8;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %llx %d\n".as_ptr(),
// CHECK-NEXT:             (match_data(0i32) as u32) as u32,
// CHECK-NEXT:             m,
// CHECK-NEXT:             w,
// CHECK-NEXT:             s as i32,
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
