#include <stdio.h>

struct __attribute__((packed, aligned(16))) aligned_block {
    volatile unsigned control;
    volatile unsigned short status;
    char tag[2];
    volatile unsigned data[2];
};

#pragma pack(push, 4)
struct capped_block {
    volatile unsigned control;
    volatile unsigned short status;
    volatile unsigned data;
};
#pragma pack(pop)

unsigned run_aligned(struct aligned_block *block, int index) {
    block->control = 1;
    block->status = 2;
    block->data[index] += 3;
    return block->control + block->status + block->data[index];
}

unsigned run_capped(struct capped_block *block) {
    block->control = 4;
    block->status = 5;
    block->data += 6;
    return block->control + block->status + block->data;
}

int main(void) {
    struct aligned_block aligned = {0};
    struct capped_block capped = {0};
    printf("%u\n", run_aligned(&aligned, 1));
    printf("%u\n", run_capped(&capped));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct aligned_block {
// CHECK-NEXT:     control: u32,
// CHECK-NEXT:     status: u16,
// CHECK-NEXT:     tag: [i8; 2],
// CHECK-NEXT:     data: [u32; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl aligned_block {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         control: 0u32,
// CHECK-NEXT:         status: 0u16,
// CHECK-NEXT:         tag: [0i8; 2],
// CHECK-NEXT:         data: [0u32; 2],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct capped_block {
// CHECK-NEXT:     control: u32,
// CHECK-NEXT:     status: u16,
// CHECK-NEXT:     data: u32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl capped_block {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         control: 0u32,
// CHECK-NEXT:         status: 0u16,
// CHECK-NEXT:         data: 0u32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn run_aligned(block: &mut aligned_block, index: i32) -> u32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(core::ptr::addr_of_mut!((*block).control), 1u32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { core::ptr::write_volatile(core::ptr::addr_of_mut!((*block).status), 2u16) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(
// CHECK-NEXT:             (*block).data.as_mut_ptr().offset(index as isize),
// CHECK-NEXT:             core::ptr::read_volatile((*block).data.as_mut_ptr().offset(index as isize))
// CHECK-NEXT:                 .wrapping_add(3),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!((*block).control))
// CHECK-NEXT:             .wrapping_add(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!((*block).status)) as u32,
// CHECK-NEXT:             )
// CHECK-NEXT:             .wrapping_add(
// CHECK-NEXT:                 core::ptr::read_volatile(
// CHECK-NEXT:                     (*block).data.as_mut_ptr().offset(index as isize),
// CHECK-NEXT:                 ),
// CHECK-NEXT:             )
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn run_capped(block: &mut capped_block) -> u32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(core::ptr::addr_of_mut!((*block).control), 4u32)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { core::ptr::write_volatile(core::ptr::addr_of_mut!((*block).status), 5u16) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_volatile(
// CHECK-NEXT:             core::ptr::addr_of_mut!((*block).data),
// CHECK-NEXT:             core::ptr::read_volatile(core::ptr::addr_of!((*block).data)).wrapping_add(6),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!((*block).control))
// CHECK-NEXT:             .wrapping_add(
// CHECK-NEXT:                 core::ptr::read_volatile(core::ptr::addr_of!((*block).status)) as u32,
// CHECK-NEXT:             )
// CHECK-NEXT:             .wrapping_add(core::ptr::read_volatile(core::ptr::addr_of!((*block).data)))
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut aligned: aligned_block = aligned_block {
// CHECK-NEXT:         control: 0,
// CHECK-NEXT:         ..aligned_block::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut capped: capped_block = capped_block {
// CHECK-NEXT:         control: 0,
// CHECK-NEXT:         ..capped_block::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%u\n".as_ptr(), run_aligned(&mut aligned, 1)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%u\n".as_ptr(), run_capped(&mut capped)) };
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
