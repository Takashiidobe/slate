#include <stdio.h>

struct addr {
    unsigned int w[4];
};

struct hdr {
    unsigned char n;
    struct addr segs[3];
} __attribute__((packed));

static unsigned int through_pointer(struct hdr *p, int i) {
    return p->segs[i].w[1] + p->segs[2].w[3];
}

int main(void) {
    struct hdr h = {1, {{{1, 2, 3, 4}}, {{5, 6, 7, 8}}, {{9, 10, 11, 12}}}};
    h.segs[1].w[2] = 70;
    printf("%u %u %u\n", h.segs[1].w[2], h.segs[0].w[0], through_pointer(&h, 1));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct addr {
// CHECK-NEXT:     w: [u32; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct hdr {
// CHECK-NEXT:     n: u8,
// CHECK-NEXT:     segs: [addr; 3],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn through_pointer(p: &hdr, i: i32) -> u32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*(core::ptr::addr_of_mut!((*((p as *const hdr)
// CHECK-NEXT:                     as *mut hdr)).segs) as *mut addr)
// CHECK-NEXT:                 .offset(i as isize)).w) as *mut u32)
// CHECK-NEXT:             .add(1)
// CHECK-NEXT:             .read_unaligned()
// CHECK-NEXT:             .wrapping_add(
// CHECK-NEXT:                 (core::ptr::addr_of_mut!((*(core::ptr::addr_of_mut!((*((p as *const hdr)
// CHECK-NEXT:                             as *mut hdr)).segs) as *mut addr)
// CHECK-NEXT:                         .add(2)).w) as *mut u32)
// CHECK-NEXT:                     .add(3)
// CHECK-NEXT:                     .read_unaligned(),
// CHECK-NEXT:             )
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut h: hdr = hdr {
// CHECK-NEXT:         n: 1,
// CHECK-NEXT:         segs: [
// CHECK-NEXT:             addr { w: [1, 2, 3, 4] },
// CHECK-NEXT:             addr { w: [5, 6, 7, 8] },
// CHECK-NEXT:             addr { w: [9, 10, 11, 12] },
// CHECK-NEXT:         ],
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!(h.segs[1].w) as *mut u32).add(2).write_unaligned(70u32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %u %u\n".as_ptr(),
// CHECK-NEXT:             (core::ptr::addr_of_mut!(h.segs[1].w) as *mut u32).add(2).read_unaligned(),
// CHECK-NEXT:             (core::ptr::addr_of_mut!(h.segs[0].w) as *mut u32).add(0).read_unaligned(),
// CHECK-NEXT:             through_pointer(&h, 1i32),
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
