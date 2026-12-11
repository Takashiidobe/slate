#include <stdio.h>

struct hdr {
    unsigned char n;
    unsigned long long segs[4];
} __attribute__((packed));

#define swap(a, b) do { __typeof__(a) __tmp = (a); (a) = (b); (b) = __tmp; } while (0)

int main(void) {
    struct hdr h = {0, {10, 20, 30, 40}};
    unsigned long long d = 7;
    struct hdr *p = &h;
    for (int i = 0; i < 4; i++)
        swap(d, p->segs[i]);
    printf("%llu %llu %llu %llu %llu\n", d, p->segs[0], p->segs[1], p->segs[2], p->segs[3]);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct hdr {
// CHECK-NEXT:     n: u8,
// CHECK-NEXT:     segs: [u64; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut h: hdr = hdr {
// CHECK-NEXT:         n: 0,
// CHECK-NEXT:         segs: [10, 20, 30, 40],
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut d: u64 = 7;
// CHECK-NEXT:     let p: *mut hdr = core::ptr::addr_of_mut!(h);
// CHECK-NEXT:     for i in 0i32..4i32 {
// CHECK-NEXT:         let __tmp: u64 = d;
// CHECK-NEXT:         d = unsafe {
// CHECK-NEXT:             (core::ptr::addr_of_mut!((*p).segs) as *mut u64)
// CHECK-NEXT:                 .offset(i as isize)
// CHECK-NEXT:                 .read_unaligned()
// CHECK-NEXT:         };
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             (core::ptr::addr_of_mut!((*p).segs) as *mut u64)
// CHECK-NEXT:                 .offset(i as isize)
// CHECK-NEXT:                 .write_unaligned(__tmp)
// CHECK-NEXT:         };
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%llu %llu %llu %llu %llu\n".as_ptr(),
// CHECK-NEXT:             d,
// CHECK-NEXT:             (core::ptr::addr_of_mut!((*p).segs) as *mut u64).add(0).read_unaligned(),
// CHECK-NEXT:             (core::ptr::addr_of_mut!((*p).segs) as *mut u64).add(1).read_unaligned(),
// CHECK-NEXT:             (core::ptr::addr_of_mut!((*p).segs) as *mut u64).add(2).read_unaligned(),
// CHECK-NEXT:             (core::ptr::addr_of_mut!((*p).segs) as *mut u64).add(3).read_unaligned(),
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
