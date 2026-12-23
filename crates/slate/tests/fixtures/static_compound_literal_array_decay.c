#include <stdio.h>

struct fifo { unsigned in, out, mask; void *data; int buf[4]; };
static struct fifo queue = (struct fifo){ .mask = 3, .data = queue.buf };
static struct fifo shifted = (struct fifo){ .mask = 3, .data = (shifted).buf + 1 };

static const int parents[][2] = { {1, 2}, {3, 4} };
struct init_data { const int *parent; };
static struct init_data *selected = &(struct init_data){ .parent = parents[1] };

struct outer { struct fifo inner; };
static struct outer nested;
static struct init_data *member = &(struct init_data){ .parent = nested.inner.buf };

int main(void) {
    queue.buf[2] = 7;
    nested.inner.buf[0] = 9;
    printf("%d %d %d %d %d\n", queue.data == queue.buf, ((int *)queue.data)[2],
           shifted.data == shifted.buf + 1, selected->parent[1], *member->parent);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct fifo {
// CHECK-NEXT:     r#in: u32,
// CHECK-NEXT:     out: u32,
// CHECK-NEXT:     mask: u32,
// CHECK-NEXT:     data: *mut (),
// CHECK-NEXT:     buf: [i32; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl fifo {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         r#in: 0u32,
// CHECK-NEXT:         out: 0u32,
// CHECK-NEXT:         mask: 0u32,
// CHECK-NEXT:         data: core::ptr::null_mut(),
// CHECK-NEXT:         buf: [0i32; 4],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut queue: fifo = {
// CHECK-NEXT:     let mut [[T_0:__t[0-9]+]]: fifo = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].mask = 3u32;
// CHECK-NEXT:     [[T_0]].data = unsafe { core::ptr::addr_of_mut!(queue.buf) as *mut () };
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut shifted: fifo = {
// CHECK-NEXT:     let mut [[T_0]]: fifo = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].mask = 3u32;
// CHECK-NEXT:     [[T_0]].data = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!(shifted.buf) as *mut i32).wrapping_offset(1 as isize)
// CHECK-NEXT:             as *mut ()
// CHECK-NEXT:     };
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static parents: __SlateAlign16<{{\[\[}}i32; 2]; 2]> = __SlateAlign16(
// CHECK-NEXT:     {{\[\[}}1i32, 2i32], [3i32, 4i32]],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct init_data {
// CHECK-NEXT:     parent: *const i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut selected: *mut init_data = core::ptr::addr_of_mut!(__slate_compound_selected_0);
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct outer {
// CHECK-NEXT:     inner: fifo,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl outer {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         inner: fifo::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut nested: outer = outer::ZERO;
// CHECK-EMPTY:
// CHECK-NEXT: static mut member: *mut init_data = core::ptr::addr_of_mut!(__slate_compound_member_0);
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         queue.buf[2] = 7;
// CHECK-NEXT:         nested.inner.buf[0] = 9;
// CHECK-NEXT:     }
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {} {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             (queue.data == (core::ptr::addr_of_mut!(queue.buf) as *mut ())) as i32
// CHECK-NEXT:         },
// CHECK-NEXT:         { unsafe { *(queue.data as *mut i32).add(2) } },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             (shifted.data
// CHECK-NEXT:                 == ((core::ptr::addr_of_mut!(shifted.buf) as *mut i32).add(1)
// CHECK-NEXT:                     as *mut ())) as i32
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe { *(*selected).parent.add(1) },
// CHECK-NEXT:         unsafe { *(*member).parent }
// CHECK-NEXT:     );
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut __slate_compound_selected_0: init_data = init_data {
// CHECK-NEXT:     parent: core::ptr::addr_of!(parents.0[1]) as *const i32,
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut __slate_compound_member_0: init_data = init_data {
// CHECK-NEXT:     parent: unsafe { core::ptr::addr_of_mut!(nested.inner.buf) as *const i32 },
// CHECK-NEXT: };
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
