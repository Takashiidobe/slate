// { dg-options "-O2" }
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

struct key {
    int enabled;
};
struct key_true {
    struct key key;
};
struct key_false {
    struct key key;
};

static inline __attribute__((always_inline)) bool branch_jump(struct key *const key, const bool b) {
    __asm__ goto("jmp %l[yes]\n\t.pushsection .data.slate_clone_keys,\"aw\"\n\t.quad %c0 + %c1\n\t.popsection"
                 : : "i"(key), "i"(b) : : yes);
    return false;
yes:
    return true;
}

#define likely(x) __builtin_expect(!!(x), 1)
#define branch_likely(x)                                                  \
    ({                                                                    \
        bool branch;                                                      \
        if (__builtin_types_compatible_p(typeof(*x), struct key_true))    \
            branch = !branch_jump(&(x)->key, true);                       \
        else if (__builtin_types_compatible_p(typeof(*x), struct key_false)) \
            branch = !branch_jump(&(x)->key, true);                       \
        else                                                              \
            branch = false;                                               \
        likely(branch);                                                   \
    })

static struct key_false inlined_read = {{1}};

struct source {
    int (*read)(int);
    int value;
};

static int add_one(int value) {
    return value + 1;
}

static inline __attribute__((always_inline)) int source_read(const struct source *source, int mode) {
    if (branch_likely(&inlined_read))
        return add_one(source->value);
    if (__builtin_constant_p(mode) && mode)
        __asm__ volatile("# mode %c0" : : "i"(mode));
    return source->read(source->value);
}

static int identity(int value) {
    return value;
}

static inline __attribute__((always_inline)) bool fill(size_t size, int **slots, int mode) {
    int total = branch_jump(&inlined_read.key, true);
    for (size_t i = 0; i < size; i++) {
        *slots[i] += 1;
        total += *slots[i];
    }
    if (__builtin_constant_p(mode) && mode)
        __asm__ volatile("# fill %c0" : : "i"(mode));
    return total > 0;
}

bool fill_bulk(size_t size, int **slots, int mode) {
    if (size == 0)
        return false;
    return likely(fill(size, slots, mode));
}

bool (*volatile fill_bulk_entry)(size_t, int **, int) = fill_bulk;

bool fill_one(int **slots) {
    return fill(1, slots, 2);
}

int main(int argc, char **argv) {
    (void)argv;
    struct source source = {identity, 4};
    printf("%d %d\n", source_read(&source, 0), source_read(&source, 2));
    int a = 1, b = 2;
    int *slots[2] = {&a, &b};
    printf("%d %d\n", fill_bulk_entry(2, slots, argc), fill_one(slots));
    printf("%d %d\n", a, b);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "-O2" }
// CHECK-NEXT: macro_rules! branch_likely {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         {
// CHECK-NEXT:             let mut __v: i64;
// CHECK-NEXT:             let mut branch: bool = false;
// CHECK-NEXT:             branch = !branch_jump__const1(
// CHECK-NEXT:                 unsafe { core::ptr::addr_of_mut!((*$x).key) },
// CHECK-NEXT:                 true,
// CHECK-NEXT:             );
// CHECK-NEXT:             __v = !(!branch) as i64;
// CHECK-NEXT:             __v
// CHECK-NEXT:         }
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! likely {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         !(!$x) as i64
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn __builtin_expect([[ARG_0:arg[0-9]+]]: i64, [[ARG_1:arg[0-9]+]]: i64) -> i64;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct key {
// CHECK-NEXT:     enabled: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct key_false {
// CHECK-NEXT:     key: key,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn branch_jump__const1(key: *mut key, b: bool) -> bool {
// CHECK-NEXT:     let mut __slate_asm_target: bool = false;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "jmp {2}\n\t.pushsection .data.slate_clone_keys,\"aw\"\n\t.quad {0} + {1}\n\t.popsection",
// CHECK-NEXT:             sym inlined_read,
// CHECK-NEXT:             const 1u8,
// CHECK-NEXT:             label {
// CHECK-NEXT:                 __slate_asm_target = true;
// CHECK-NEXT:             },
// CHECK-NEXT:             options(nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if __slate_asm_target {
// CHECK-NEXT:         return true;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return false;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn branch_jump__const2(key: *mut key, b: bool) -> bool {
// CHECK-NEXT:     let mut __slate_asm_target: bool = false;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::arch::asm!(
// CHECK-NEXT:             "jmp {2}\n\t.pushsection .data.slate_clone_keys,\"aw\"\n\t.quad {0} + {1}\n\t.popsection",
// CHECK-NEXT:             sym inlined_read,
// CHECK-NEXT:             const 1u8,
// CHECK-NEXT:             label {
// CHECK-NEXT:                 __slate_asm_target = true;
// CHECK-NEXT:             },
// CHECK-NEXT:             options(nostack, att_syntax),
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     if __slate_asm_target {
// CHECK-NEXT:         return true;
// CHECK-NEXT:     } else {
// CHECK-NEXT:         return false;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut inlined_read: key_false = key_false {
// CHECK-NEXT:     key: key { enabled: 1i32 },
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct source {
// CHECK-NEXT:     read: Option<unsafe extern "C-unwind" fn(i32) -> i32>,
// CHECK-NEXT:     value: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn add_one(value: i32) -> i32 {
// CHECK-NEXT:     value + 1
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn source_read__const4(source: &source, mode: i32) -> i32 {
// CHECK-NEXT:     if branch_likely!(core::ptr::addr_of_mut!(inlined_read)) != 0 {
// CHECK-NEXT:         return add_one((*source).value);
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { (*source).read.unwrap()((*source).value) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn source_read__const5(source: &source, mode: i32) -> i32 {
// CHECK-NEXT:     if branch_likely!(core::ptr::addr_of_mut!(inlined_read)) != 0 {
// CHECK-NEXT:         return add_one((*source).value);
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { (*source).read.unwrap()((*source).value) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.identity")]
// CHECK-NEXT: extern "C-unwind" fn identity(value: i32) -> i32 {
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn fill(size: u64, slots: *mut *mut i32, mode: i32) -> bool {
// CHECK-NEXT:     let mut total: i32 = branch_jump__const2(
// CHECK-NEXT:         unsafe { core::ptr::addr_of_mut!(inlined_read.key) },
// CHECK-NEXT:         true,
// CHECK-NEXT:     ) as i32;
// CHECK-NEXT:     let mut i: u64 = 0;
// CHECK-NEXT:     while i < size {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *(*slots.add(i as usize)) += 1;
// CHECK-NEXT:         }
// CHECK-NEXT:         total += unsafe { *(*slots.add(i as usize)) };
// CHECK-NEXT:         i = i.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     total > 0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(always)]
// CHECK-NEXT: fn fill__const3(size: u64, slots: *mut *mut i32, mode: i32) -> bool {
// CHECK-NEXT:     let mut total: i32 = branch_jump__const2(
// CHECK-NEXT:         unsafe { core::ptr::addr_of_mut!(inlined_read.key) },
// CHECK-NEXT:         true,
// CHECK-NEXT:     ) as i32;
// CHECK-NEXT:     for i in 0..size {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             *(*slots.add(i as usize)) += 1;
// CHECK-NEXT:         }
// CHECK-NEXT:         total += unsafe { *(*slots.add(i as usize)) };
// CHECK-NEXT:     }
// CHECK-NEXT:     total > 0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(link_section = ".text.slate_distinct.main.fill_bulk")]
// CHECK-NEXT: extern "C-unwind" fn fill_bulk(size: u64, slots: *mut *mut i32, mode: i32) -> bool {
// CHECK-NEXT:     if size == 0 {
// CHECK-NEXT:         return false;
// CHECK-NEXT:     }
// CHECK-NEXT:     likely!(fill(size, slots, mode)) != 0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut fill_bulk_entry: Option<unsafe extern "C-unwind" fn(u64, *mut *mut i32, i32) -> bool> = Some(
// CHECK-NEXT:     fill_bulk,
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn fill_one(slots: *mut *mut i32) -> bool {
// CHECK-NEXT:     fill__const3(1u64, slots, 2i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main(argc: i32, argv: *mut *mut i8) -> i32 {
// CHECK-NEXT:     argv;
// CHECK-NEXT:     let source: source = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: source = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].read = Some(identity);
// CHECK-NEXT:         [[T_0]].value = 4i32;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         source_read__const4(&source, 0i32),
// CHECK-NEXT:         source_read__const5(&source, 2i32)
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut a: i32 = 1;
// CHECK-NEXT:     let mut b: i32 = 2;
// CHECK-NEXT:     let mut slots: __SlateAlign16<[*mut i32; 2]> = __SlateAlign16(
// CHECK-NEXT:         [core::ptr::addr_of_mut!(a), core::ptr::addr_of_mut!(b)],
// CHECK-NEXT:     );
// CHECK-NEXT:     let __slate_printf_arg0 = unsafe {
// CHECK-NEXT:         core::ptr::read_volatile(core::ptr::addr_of!(fill_bulk_entry))
// CHECK-NEXT:             .unwrap()(2u64, slots.0.as_mut_ptr(), argc) as i32
// CHECK-NEXT:     };
// CHECK-NEXT:     let __slate_printf_arg1 = fill_one(slots.0.as_mut_ptr()) as i32;
// CHECK-NEXT:     println!("{} {}", __slate_printf_arg0, __slate_printf_arg1);
// CHECK-NEXT:     println!("{} {}", a, b);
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
