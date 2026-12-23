#include <stdio.h>

struct __attribute__((packed)) packed {
    char pad;
    int a[4];
    double d;
    short grid[2][3];
};

struct __attribute__((packed, aligned(2))) half_packed {
    short pad;
    long long wide[2];
};

struct outer {
    char tag;
    struct packed items[2];
};

int post(struct packed *x, int i) {
    int old = x->a[i]++;
    return old;
}

int pre(struct packed *x, int i) {
    return --x->a[i];
}

int compound(struct packed *x, int i) {
    return x->a[i] += 3;
}

int next(int *counter) {
    return ++*counter;
}

int called_index(struct packed *x, int *counter) {
    x->a[next(counter)] *= 2;
    return x->a[next(counter)]++;
}

short grid(struct packed *x, int i, int j) {
    return x->grid[i][j]++;
}

long long wide(struct half_packed *x, int i) {
    return x->wide[i]--;
}

int nested(struct outer *x, int i, int j) {
    return x->items[i].a[j]++;
}

int explicit_address(struct packed *x) {
    return (*&x->a[2])++;
}

int main(void) {
    struct packed p = {0, {1, 2, 3, 4}, 1.5, {{1, 2, 3}, {4, 5, 6}}};
    struct half_packed h = {0, {10, 20}};
    struct outer o = {0};
    int counter = 0;
    printf("%d %d %d\n", post(&p, 1), pre(&p, 2), compound(&p, 3));
    printf("%d %d\n", called_index(&p, &counter), counter);
    printf("%d %lld %d\n", grid(&p, 1, 2), wide(&h, 1), nested(&o, 1, 3));
    printf("%d\n", explicit_address(&p));
    for (int i = 0; i < 4; i++) {
        printf("%d %d\n", p.a[i], o.items[1].a[i]);
    }
    printf("%d %lld %lld\n", p.grid[1][2], h.wide[0], h.wide[1]);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct packed {
// CHECK-NEXT:     pad: i8,
// CHECK-NEXT:     a: [i32; 4],
// CHECK-NEXT:     d: f64,
// CHECK-NEXT:     grid: {{\[\[}}i16; 3]; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl packed {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         pad: 0i8,
// CHECK-NEXT:         a: [0i32; 4],
// CHECK-NEXT:         d: 0 as f64,
// CHECK-NEXT:         grid: {{\[\[}}0i16; 3]; 2],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed(2))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct half_packed {
// CHECK-NEXT:     pad: i16,
// CHECK-NEXT:     wide: [i64; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct outer {
// CHECK-NEXT:     tag: i8,
// CHECK-NEXT:     items: [packed; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl outer {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         tag: 0i8,
// CHECK-NEXT:         items: [packed::ZERO; 2],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn post(x: &mut packed, i: i32) -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: *mut i32 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*(x as *mut packed)).a) as *mut i32).offset(i as isize)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: i32 = unsafe { [[V_0]].read_unaligned() };
// CHECK-NEXT:     unsafe { [[V_0]].write_unaligned([[V_1]] + 1) };
// CHECK-NEXT:     let old: i32 = [[V_1]];
// CHECK-NEXT:     old
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn pre(x: &mut packed, i: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: *mut i32 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*(x as *mut packed)).a) as *mut i32).offset(i as isize)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_1]]: i32 = (unsafe { [[V_0]].read_unaligned() }) - 1;
// CHECK-NEXT:     unsafe { [[V_0]].write_unaligned([[V_1]]) };
// CHECK-NEXT:     [[V_1]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn compound(x: &mut packed, i: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: *mut i32 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*(x as *mut packed)).a) as *mut i32).offset(i as isize)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_1]]: i32 = (unsafe { [[V_0]].read_unaligned() }) + 3;
// CHECK-NEXT:     unsafe { [[V_0]].write_unaligned([[V_1]]) };
// CHECK-NEXT:     [[V_1]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn next(counter: &mut i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: i32 = *counter + 1;
// CHECK-NEXT:     *counter = [[V_0]];
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn called_index(x: &mut packed, counter: &mut i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: *mut i32 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*(x as *mut packed)).a) as *mut i32)
// CHECK-NEXT:             .offset(next(counter) as isize)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { [[V_0]].write_unaligned([[V_0]].read_unaligned() * 2) };
// CHECK-NEXT:     let [[V_1]]: *mut i32 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*(x as *mut packed)).a) as *mut i32)
// CHECK-NEXT:             .offset(next(counter) as isize)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: i32 = unsafe { [[V_1]].read_unaligned() };
// CHECK-NEXT:     unsafe { [[V_1]].write_unaligned([[V_2]] + 1) };
// CHECK-NEXT:     [[V_2]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn grid(x: &mut packed, i: i32, j: i32) -> i16 {
// CHECK-NEXT:     let [[V_0]]: *mut i16 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!(*(core::ptr::addr_of_mut!((*(x as *mut packed)).grid)
// CHECK-NEXT:                     as *mut [i16; 3])
// CHECK-NEXT:                 .offset(i as isize)) as *mut i16)
// CHECK-NEXT:             .offset(j as isize)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_1]]: i16 = unsafe { [[V_0]].read_unaligned() };
// CHECK-NEXT:     unsafe { [[V_0]].write_unaligned((([[V_1]] as i32) + 1) as i16) };
// CHECK-NEXT:     [[V_1]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn wide(x: &mut half_packed, i: i32) -> i64 {
// CHECK-NEXT:     let [[V_0]]: *mut i64 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*(x as *mut half_packed)).wide) as *mut i64)
// CHECK-NEXT:             .offset(i as isize)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_1]]: i64 = unsafe { [[V_0]].read_unaligned() };
// CHECK-NEXT:     unsafe { [[V_0]].write_unaligned([[V_1]] - 1) };
// CHECK-NEXT:     [[V_1]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nested(x: &mut outer, i: i32, j: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: *mut i32 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*(*x).items.as_mut_ptr().offset(i as isize)).a)
// CHECK-NEXT:                 as *mut i32)
// CHECK-NEXT:             .offset(j as isize)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_1]]: i32 = unsafe { [[V_0]].read_unaligned() };
// CHECK-NEXT:     unsafe { [[V_0]].write_unaligned([[V_1]] + 1) };
// CHECK-NEXT:     [[V_1]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn explicit_address(x: &mut packed) -> i32 {
// CHECK-NEXT:     let [[V_0]]: *mut i32 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*(x as *mut packed)).a) as *mut i32).add(2)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[V_1]]: i32 = unsafe { [[V_0]].read_unaligned() };
// CHECK-NEXT:     unsafe { [[V_0]].write_unaligned([[V_1]] + 1) };
// CHECK-NEXT:     [[V_1]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut p: packed = packed {
// CHECK-NEXT:         pad: 0,
// CHECK-NEXT:         a: [1, 2, 3, 4],
// CHECK-NEXT:         d: 1.5f64,
// CHECK-NEXT:         grid: {{\[\[}}1, 2, 3], [4, 5, 6]],
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut h: half_packed = half_packed {
// CHECK-NEXT:         pad: 0,
// CHECK-NEXT:         wide: [10, 20],
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut o: outer = outer { tag: 0, ..outer::ZERO };
// CHECK-NEXT:     let mut counter: i32 = 0;
// CHECK-NEXT:     let __slate_printf_arg0 = post(&mut p, 1);
// CHECK-NEXT:     let __slate_printf_arg1 = pre(&mut p, 2);
// CHECK-NEXT:     let __slate_printf_arg2 = compound(&mut p, 3);
// CHECK-NEXT:     println!("{} {} {}", __slate_printf_arg0, __slate_printf_arg1, __slate_printf_arg2);
// CHECK-NEXT:     let __slate_printf_arg0 = called_index(&mut p, &mut counter);
// CHECK-NEXT:     println!("{} {}", __slate_printf_arg0, counter);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %lld %d\n".as_ptr(),
// CHECK-NEXT:             grid(&mut p, 1, 2) as i32,
// CHECK-NEXT:             wide(&mut h, 1),
// CHECK-NEXT:             nested(&mut o, 1, 3),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let __slate_printf_arg0 = explicit_address(&mut p);
// CHECK-NEXT:     println!("{}", __slate_printf_arg0);
// CHECK-NEXT:     for i in 0i32..4i32 {
// CHECK-NEXT:         let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%d %d\n".as_ptr(),
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(p.a) as *mut i32)
// CHECK-NEXT:                     .offset(i as isize)
// CHECK-NEXT:                     .read_unaligned(),
// CHECK-NEXT:                 (core::ptr::addr_of_mut!(o.items[1].a) as *mut i32)
// CHECK-NEXT:                     .offset(i as isize)
// CHECK-NEXT:                     .read_unaligned(),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %lld %lld\n".as_ptr(),
// CHECK-NEXT:             (core::ptr::addr_of_mut!(p.grid[1]) as *mut i16).add(2).read_unaligned()
// CHECK-NEXT:                 as i32,
// CHECK-NEXT:             (core::ptr::addr_of_mut!(h.wide) as *mut i64).add(0).read_unaligned(),
// CHECK-NEXT:             (core::ptr::addr_of_mut!(h.wide) as *mut i64).add(1).read_unaligned(),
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
