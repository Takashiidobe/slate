#include <stdio.h>
#include <stdlib.h>

struct foo {
    int a;
    unsigned counter;
    short array[] __attribute__((counted_by(counter)));
};

struct signed_count {
    int a;
    int counter;
    short array[] __attribute__((counted_by(counter)));
};

union on_stack {
    unsigned char bytes[sizeof(struct foo) + 2 * sizeof(short)];
    struct foo obj;
};

__attribute__((noinline)) static size_t member(struct foo *p, int type) {
    switch (type) {
    case 0:
        return __builtin_dynamic_object_size(p->array, 0);
    case 1:
        return __builtin_dynamic_object_size(p->array, 1);
    case 2:
        return __builtin_dynamic_object_size(p->array, 2);
    default:
        return __builtin_dynamic_object_size((p)->array, 3);
    }
}

__attribute__((noinline)) static size_t element(struct foo *p, int i) {
    return __builtin_dynamic_object_size(&p->array[i], 1);
}

__attribute__((noinline)) static size_t signed_member(struct signed_count *p) {
    return __builtin_dynamic_object_size(p->array, 1);
}

static int calls;

static struct foo *next(struct foo *p) {
    calls++;
    return p;
}

int main(void) {
    union on_stack u = {.obj = {.counter = 0}};
    struct foo *two_but_zero = (struct foo *)&u;
    printf("stack counted: %zu %zu\n", __builtin_dynamic_object_size(two_but_zero->array, 0),
           __builtin_dynamic_object_size(two_but_zero->array, 1));
    u.obj.counter = 1;
    printf("stack counted one: %zu\n", __builtin_dynamic_object_size(two_but_zero->array, 1));

    struct foo *heap = malloc(sizeof(struct foo) + 10 * sizeof(short));
    heap->counter = 3;
    for (int type = 0; type < 4; type++)
        printf("member type %d: %zu\n", type, member(heap, type));
    printf("element 0 1 3: %zu %zu %zu\n", element(heap, 0), element(heap, 1), element(heap, 3));

    struct signed_count *s = malloc(sizeof(struct signed_count) + 10 * sizeof(short));
    s->counter = 4;
    printf("signed 4: %zu\n", signed_member(s));
    s->counter = -4;
    printf("signed -4: %zu\n", signed_member(s));

    printf("effects: %zu calls %d\n", __builtin_dynamic_object_size(next(heap)->array, 1), calls);
    free(s);
    free(heap);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct foo {
// CHECK-NEXT:     a: i32,
// CHECK-NEXT:     counter: u32,
// CHECK-NEXT:     array: [i16; 0],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl foo {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         a: 0i32,
// CHECK-NEXT:         counter: 0u32,
// CHECK-NEXT:         array: [0i16; 0],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct signed_count {
// CHECK-NEXT:     a: i32,
// CHECK-NEXT:     counter: i32,
// CHECK-NEXT:     array: [i16; 0],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union on_stack {
// CHECK-NEXT:     bytes: [u8; 12],
// CHECK-NEXT:     obj: foo,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn member(p: *mut foo, r#type: i32) -> u64 {
// CHECK-NEXT:     match r#type {
// CHECK-NEXT:         0 => {
// CHECK-NEXT:             let [[V_0:__v[0-9]+]]: i64 = unsafe { ((*p).counter as i64).wrapping_mul(2) };
// CHECK-NEXT:             return if [[V_0]] < 0 { 0 } else { [[V_0]] as u64 };
// CHECK-NEXT:         }
// CHECK-NEXT:         1 => {
// CHECK-NEXT:             let [[V_1:__v[0-9]+]]: i64 = unsafe { ((*p).counter as i64).wrapping_mul(2) };
// CHECK-NEXT:             return if [[V_1]] < 0 { 0 } else { [[V_1]] as u64 };
// CHECK-NEXT:         }
// CHECK-NEXT:         2 => {
// CHECK-NEXT:             let [[V_2:__v[0-9]+]]: i64 = unsafe { ((*p).counter as i64).wrapping_mul(2) };
// CHECK-NEXT:             return if [[V_2]] < 0 { 0 } else { [[V_2]] as u64 };
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {
// CHECK-NEXT:             return 0;
// CHECK-NEXT:         }
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { core::mem::zeroed() }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::malloc;
// CHECK-NEXT: use slate_support::free;
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn element(p: *mut foo, i: i32) -> u64 {
// CHECK-NEXT:     let [[V_0]]: i64 = unsafe {
// CHECK-NEXT:         ((*p).counter as i64).wrapping_sub(i as i64).wrapping_mul(2)
// CHECK-NEXT:     };
// CHECK-NEXT:     if [[V_0]] < 0 { 0 } else { [[V_0]] as u64 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[inline(never)]
// CHECK-NEXT: fn signed_member(p: *mut signed_count) -> u64 {
// CHECK-NEXT:     let [[V_0]]: i64 = unsafe { ((*p).counter as i64).wrapping_mul(2) };
// CHECK-NEXT:     if [[V_0]] < 0 { 0 } else { [[V_0]] as u64 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn next(p: &foo) -> &foo {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     p
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut u: on_stack = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: on_stack = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].obj = foo { counter: 0, ..foo::ZERO };
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let two_but_zero: *mut foo = core::ptr::addr_of_mut!(u) as *mut foo;
// CHECK-NEXT:     let [[V_0]]: i64 = unsafe { ((*two_but_zero).counter as i64).wrapping_mul(2) };
// CHECK-NEXT:     let [[V_1]]: i64 = unsafe { ((*two_but_zero).counter as i64).wrapping_mul(2) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"stack counted: %zu %zu\n".as_ptr(),
// CHECK-NEXT:             if [[V_0]] < 0 { 0u64 } else { [[V_0]] as u64 },
// CHECK-NEXT:             if [[V_1]] < 0 { 0u64 } else { [[V_1]] as u64 },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     u.obj.counter = 1;
// CHECK-NEXT:     let [[V_2]]: i64 = unsafe { ((*two_but_zero).counter as i64).wrapping_mul(2) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"stack counted one: %zu\n".as_ptr(),
// CHECK-NEXT:             if [[V_2]] < 0 { 0u64 } else { [[V_2]] as u64 },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let heap: *mut foo = unsafe {
// CHECK-NEXT:         (malloc(
// CHECK-NEXT:             8u64.wrapping_add(10u64.wrapping_mul(core::mem::size_of::<i16>() as u64))
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         ) as *mut ()) as *mut foo
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*heap).counter = 3;
// CHECK-NEXT:     }
// CHECK-NEXT:     for r#type in 0i32..4i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"member type %d: %zu\n".as_ptr(),
// CHECK-NEXT:                 r#type,
// CHECK-NEXT:                 member(heap, r#type),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"element 0 1 3: %zu %zu %zu\n".as_ptr(),
// CHECK-NEXT:             element(heap, 0i32),
// CHECK-NEXT:             element(heap, 1i32),
// CHECK-NEXT:             element(heap, 3i32),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let s: *mut signed_count = unsafe {
// CHECK-NEXT:         (malloc(
// CHECK-NEXT:             8u64.wrapping_add(10u64.wrapping_mul(core::mem::size_of::<i16>() as u64))
// CHECK-NEXT:                 as usize,
// CHECK-NEXT:         ) as *mut ()) as *mut signed_count
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*s).counter = 4;
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"signed 4: %zu\n".as_ptr(), signed_member(s)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*s).counter = -4;
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"signed -4: %zu\n".as_ptr(), signed_member(s)) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"effects: %zu calls %d\n".as_ptr(),
// CHECK-NEXT:             18446744073709551615u64,
// CHECK-NEXT:             calls,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     unsafe { free(s as *mut core::ffi::c_void) };
// CHECK-NEXT:     unsafe { free(heap as *mut core::ffi::c_void) };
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
