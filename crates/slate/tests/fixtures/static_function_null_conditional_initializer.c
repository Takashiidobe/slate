#include <stdio.h>

typedef int (*init_fn)(int);

struct of_entry {
    const char *name;
    const void *data;
};

static int init_a(int x) { return x + 1; }
static int init_b(int x) { return x * 2; }

#define DECLARE(name, fn) \
    { name, (fn == (init_fn)0) ? fn : fn }
#define DECLARE_NE(name, fn, other) \
    { name, (fn != (init_fn)0) ? fn : other }

struct ops {
    int value;
};

static const struct ops dma_ops = { 42 };

#define DECLARE_DATA(name, data) \
    { name, (data == (const struct ops *)0) ? data : data }

static const struct of_entry data_table[] = {
    DECLARE_DATA("dma", &dma_ops),
};

static const struct of_entry table[] = {
    DECLARE("a", init_a),
    DECLARE("b", init_b),
    DECLARE_NE("c", init_a, init_b),
};

int main(void) {
    for (unsigned i = 0; i < sizeof table / sizeof table[0]; i++)
        printf("%s %d\n", table[i].name, ((init_fn)table[i].data)(10));
    printf("%s %d\n", data_table[0].name, ((const struct ops *)data_table[0].data)->value);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct of_entry {
// CHECK-NEXT:     name: *const i8,
// CHECK-NEXT:     data: *const (),
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.init_a")]
// CHECK-NEXT: extern "C-unwind" fn init_a(x: i32) -> i32 {
// CHECK-NEXT:     x + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.init_b")]
// CHECK-NEXT: extern "C-unwind" fn init_b(x: i32) -> i32 {
// CHECK-NEXT:     x * 2
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct ops {
// CHECK-NEXT:     value: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static dma_ops: ops = ops { value: 42i32 };
// CHECK-EMPTY:
// CHECK-NEXT: static data_table: __SlateAlign16<[of_entry; 1]> = __SlateAlign16(
// CHECK-NEXT:     [
// CHECK-NEXT:         of_entry {
// CHECK-NEXT:             name: c"dma".as_ptr(),
// CHECK-NEXT:             data: core::ptr::addr_of!(dma_ops) as *const (),
// CHECK-NEXT:         },
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static table: __SlateAlign16<[of_entry; 3]> = __SlateAlign16(
// CHECK-NEXT:     [
// CHECK-NEXT:         of_entry {
// CHECK-NEXT:             name: c"a".as_ptr(),
// CHECK-NEXT:             data: unsafe {
// CHECK-NEXT:                 core::mem::transmute::<Option<unsafe extern "C-unwind" fn(i32) -> i32>, *const ()>(
// CHECK-NEXT:                     Some(init_a),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         },
// CHECK-NEXT:         of_entry {
// CHECK-NEXT:             name: c"b".as_ptr(),
// CHECK-NEXT:             data: unsafe {
// CHECK-NEXT:                 core::mem::transmute::<Option<unsafe extern "C-unwind" fn(i32) -> i32>, *const ()>(
// CHECK-NEXT:                     Some(init_b),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         },
// CHECK-NEXT:         of_entry {
// CHECK-NEXT:             name: c"c".as_ptr(),
// CHECK-NEXT:             data: unsafe {
// CHECK-NEXT:                 core::mem::transmute::<Option<unsafe extern "C-unwind" fn(i32) -> i32>, *const ()>(
// CHECK-NEXT:                     Some(init_a),
// CHECK-NEXT:                 )
// CHECK-NEXT:             },
// CHECK-NEXT:         },
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut i: u32 = 0;
// CHECK-NEXT:     while (i as u64)
// CHECK-NEXT:         < (core::mem::size_of::<[of_entry; 3]>() as u64)
// CHECK-NEXT:             / (core::mem::size_of::<of_entry>() as u64) {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%s %d\n".as_ptr(),
// CHECK-NEXT:                 table.0[i as usize].name,
// CHECK-NEXT:                 core::mem::transmute::<*const (), Option<unsafe extern "C-unwind" fn(i32) -> i32>>(
// CHECK-NEXT:                         table.0[i as usize].data,
// CHECK-NEXT:                     )
// CHECK-NEXT:                     .unwrap()(10i32),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %d\n".as_ptr(),
// CHECK-NEXT:             data_table.0[0].name,
// CHECK-NEXT:             (*(data_table.0[0].data as *const ops)).value,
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
