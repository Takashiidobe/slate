#include <stdio.h>

#define W 8
#define MASK (0xffu << 4)
#define NEG -3
#define RATIO 2.5
#define NAME "word"
#define SCALE(x) ((x) * W)

static int table[W];

static int fill(void) {
    int total = 0;
    for (int k = 0; k < W; k++) {
        table[k & (W - 1)] = k * NEG;
        total += table[k];
    }
    return total;
}

static int shadowed(void) {
#define LIMIT 3
    int sum = LIMIT;
#undef LIMIT
    int LIMIT = 5;
    return sum + LIMIT;
}

int main(void) {
    unsigned mask = MASK;
    unsigned long long wide = W;
    double ratio = RATIO * W;
    printf("%d %u %llu %.1f %s %d %d\n", fill(), mask, wide, ratio, NAME, SCALE(3),
           shadowed());
#undef W
#define W 4
    printf("%d %d\n", W, SCALE(2));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! LIMIT {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         3i32
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: const MASK: u32 = 0xffu32 << 4i32;
// CHECK-EMPTY:
// CHECK-NEXT: const NEG: i32 = -3i32;
// CHECK-EMPTY:
// CHECK-NEXT: const RATIO: f64 = 2.5f64;
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SCALE {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         ($x) * 4
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! SCALE__2 {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         ($x) * 8
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: const W__2: i32 = 4i32;
// CHECK-EMPTY:
// CHECK-NEXT: const W: i32 = 8i32;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut table: __SlateAlign16<[i32; 8]> = __SlateAlign16(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn fill() -> i32 {
// CHECK-NEXT:     let mut total: i32 = 0;
// CHECK-NEXT:     for k in 0..W {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             table.0[(k & W - 1) as usize] = k * NEG;
// CHECK-NEXT:         }
// CHECK-NEXT:         total += unsafe { table.0[k as usize] };
// CHECK-NEXT:     }
// CHECK-NEXT:     total
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn shadowed() -> i32 {
// CHECK-NEXT:     let sum: i32 = LIMIT!();
// CHECK-NEXT:     let LIMIT: i32 = 5;
// CHECK-NEXT:     sum + LIMIT
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mask: u32 = MASK;
// CHECK-NEXT:     let wide: u64 = W as u64;
// CHECK-NEXT:     let ratio: f64 = RATIO * (W as f64);
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %u %llu %.1f %s %d %d\n".as_ptr(),
// CHECK-NEXT:             fill(),
// CHECK-NEXT:             mask,
// CHECK-NEXT:             wide,
// CHECK-NEXT:             ratio,
// CHECK-NEXT:             c"word".as_ptr() as *mut i8,
// CHECK-NEXT:             SCALE__2!(3i32),
// CHECK-NEXT:             shadowed(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!("{} {}", W__2, SCALE!(2i32));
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
