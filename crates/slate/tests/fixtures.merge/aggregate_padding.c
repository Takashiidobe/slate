// merge-extra-targets: linux-i686 i686-unknown-linux-gnu clang
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef unsigned char byte;

struct mixed_long {
    int first;
    long second;
};

struct mixed_pointer {
    int first;
    int second;
    int third;
    void *pointer;
};

struct mixed_size {
    unsigned int first;
    size_t second;
};

struct mixed_wide {
    int first;
    long long second;
    int third;
};

struct wide_char {
    short first;
    wchar_t second;
};

struct outer_long {
    int first;
    struct mixed_long inner;
};

struct fixed {
    int first;
    short second;
    byte third[2];
    float fourth;
};

struct longs {
    long first;
    long second;
    long third[2];
};

struct links {
    struct links *next;
    const char *name;
    int (*call)(int);
};

struct doubles {
    double first;
    long long second;
};

struct outer_fixed {
    int first;
    struct fixed inner;
};

static struct mixed_long global_mixed = {.first = 1};
static struct fixed global_fixed = {.first = 2};

static int same(const void *left, const void *right, size_t size) {
    return memcmp(left, right, size) == 0;
}

static int mixed(int value) {
    struct mixed_long a = {.first = value};
    struct mixed_pointer b = {.first = value};
    struct mixed_size c = {.first = (unsigned)value};
    struct mixed_wide d = {.first = value};
    struct wide_char e = {.first = (short)value};
    struct outer_long f = {.first = value};
    struct mixed_wide expected;
    memset(&expected, 0, sizeof expected);
    expected.first = value;
    return same(&d, &expected, sizeof d) + a.first + b.first + (int)c.first + d.first + e.first + f.first +
           (int)f.inner.second;
}

static int portable(int value) {
    struct fixed a = {.first = value};
    struct longs b = {.first = value};
    struct links c = {.name = "name"};
    struct doubles d = {.second = value};
    struct outer_fixed e = {.first = value};
    return a.first + (int)b.first + c.name[0] + (int)d.second + e.first + e.inner.second;
}

int main(void) {
    printf("%d %d\n", mixed(3), portable(4));
    printf("%d %d\n", global_mixed.first, global_fixed.first);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-i686: 1 compiles
// CHECK-NEXT:   aggregate_padding.c: [] 1 compiled
// CHECK-NEXT: target linux-x86_64: 1 compiles
// CHECK-NEXT:   aggregate_padding.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 1 compiles
// CHECK-NEXT:   aggregate_padding.c: [] 1 compiled
// CHECK-NEXT: total: 3 compiles across 3 targets
// CHECK-NEXT: unit aggregate_padding: 25 items, 1 gated, 0 duplicated functions
// CHECK-NEXT:   spliced fn:__slate_main: 2 variants
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 0 shared symbols, 0 mismatches
// CHECK-NEXT: exit: 0
// CHECK-NEXT: file main.rs
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct doubles {
// CHECK-NEXT:     first: f64,
// CHECK-NEXT:     second: i64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct fixed {
// CHECK-NEXT:     first: i32,
// CHECK-NEXT:     second: i16,
// CHECK-NEXT:     third: [u8; 2],
// CHECK-NEXT:     fourth: f32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct links {
// CHECK-NEXT:     next: *mut links,
// CHECK-NEXT:     name: *const c_char,
// CHECK-NEXT:     call: Option<unsafe extern "C-unwind" fn(i32) -> i32>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct longs {
// CHECK-NEXT:     first: c_long,
// CHECK-NEXT:     second: c_long,
// CHECK-NEXT:     third: [c_long; 2],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct mixed_long {
// CHECK-NEXT:     first: i32,
// CHECK-NEXT:     second: c_long,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct mixed_pointer {
// CHECK-NEXT:     first: i32,
// CHECK-NEXT:     second: i32,
// CHECK-NEXT:     third: i32,
// CHECK-NEXT:     pointer: *mut (),
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct mixed_size {
// CHECK-NEXT:     first: u32,
// CHECK-NEXT:     second: size_t,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct mixed_wide {
// CHECK-NEXT:     first: i32,
// CHECK-NEXT:     second: i64,
// CHECK-NEXT:     third: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct outer_fixed {
// CHECK-NEXT:     first: i32,
// CHECK-NEXT:     inner: fixed,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct outer_long {
// CHECK-NEXT:     first: i32,
// CHECK-NEXT:     inner: mixed_long,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct wide_char {
// CHECK-NEXT:     first: i16,
// CHECK-NEXT:     second: wchar_t,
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
// CHECK-EMPTY:
// CHECK-NEXT: //! merge-extra-targets: linux-i686 i686-unknown-linux-gnu clang
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(c"%d %d\n".as_ptr(), mixed(3i32), portable(4i32))
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%d %d\n".as_ptr(),
// CHECK-NEXT:                 global_mixed.first,
// CHECK-NEXT:                 global_fixed.first,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         println!("{} {}", mixed(3i32), portable(4i32));
// CHECK-NEXT:         println!("{} {}", unsafe { global_mixed.first }, unsafe { global_fixed.first });
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn mixed(value: i32) -> i32 {
// CHECK-NEXT:     let a: mixed_long = mixed_long {
// CHECK-NEXT:         first: value,
// CHECK-NEXT:         ..mixed_long::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: mixed_pointer = mixed_pointer {
// CHECK-NEXT:         first: value,
// CHECK-NEXT:         ..mixed_pointer::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let c: mixed_size = mixed_size {
// CHECK-NEXT:         first: value as u32,
// CHECK-NEXT:         ..mixed_size::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut d: mixed_wide = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: mixed_wide = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].first = value;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let e: wide_char = wide_char {
// CHECK-NEXT:         first: value as i16,
// CHECK-NEXT:         ..wide_char::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let f: outer_long = outer_long {
// CHECK-NEXT:         first: value,
// CHECK-NEXT:         ..outer_long::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut expected: mixed_wide = mixed_wide::ZERO;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(expected) as *mut u8,
// CHECK-NEXT:             0u8,
// CHECK-NEXT:             (core::mem::size_of::<mixed_wide>() as size_t) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     expected.first = value;
// CHECK-NEXT:     same(
// CHECK-NEXT:         core::ptr::addr_of_mut!(d) as *const (),
// CHECK-NEXT:         core::ptr::addr_of_mut!(expected) as *const (),
// CHECK-NEXT:         core::mem::size_of::<mixed_wide>() as size_t,
// CHECK-NEXT:     ) + a.first + b.first + (c.first as i32) + d.first + (e.first as i32) + f.first
// CHECK-NEXT:         + (f.inner.second as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn portable(value: i32) -> i32 {
// CHECK-NEXT:     let a: fixed = fixed {
// CHECK-NEXT:         first: value,
// CHECK-NEXT:         ..fixed::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let b: longs = longs {
// CHECK-NEXT:         first: value as c_long,
// CHECK-NEXT:         ..longs::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let c: links = links {
// CHECK-NEXT:         name: c"name".as_ptr(),
// CHECK-NEXT:         ..links::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let d: doubles = doubles {
// CHECK-NEXT:         second: value as i64,
// CHECK-NEXT:         ..doubles::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let e: outer_fixed = outer_fixed {
// CHECK-NEXT:         first: value,
// CHECK-NEXT:         ..outer_fixed::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     a.first + (b.first as i32) + unsafe { *c.name.add(0) as i32 } + (d.second as i32)
// CHECK-NEXT:         + e.first + (e.inner.second as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn same(left: *const (), right: *const (), size: size_t) -> i32 {
// CHECK-NEXT:     ((unsafe {
// CHECK-NEXT:         memcmp(
// CHECK-NEXT:             left as *const core::ffi::c_void,
// CHECK-NEXT:             right as *const core::ffi::c_void,
// CHECK-NEXT:             size as usize,
// CHECK-NEXT:         ) as i32
// CHECK-NEXT:     }) == 0) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl doubles {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         first: 0 as f64,
// CHECK-NEXT:         second: 0i64,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl fixed {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         first: 0i32,
// CHECK-NEXT:         second: 0i16,
// CHECK-NEXT:         third: [0u8; 2],
// CHECK-NEXT:         fourth: 0 as f32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl links {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         next: core::ptr::null_mut(),
// CHECK-NEXT:         name: core::ptr::null(),
// CHECK-NEXT:         call: None,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl longs {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         first: 0 as c_long,
// CHECK-NEXT:         second: 0 as c_long,
// CHECK-NEXT:         third: [0 as c_long; 2],
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl mixed_long {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         first: 0i32,
// CHECK-NEXT:         second: 0 as c_long,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl mixed_pointer {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         first: 0i32,
// CHECK-NEXT:         second: 0i32,
// CHECK-NEXT:         third: 0i32,
// CHECK-NEXT:         pointer: core::ptr::null_mut(),
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl mixed_size {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         first: 0u32,
// CHECK-NEXT:         second: 0 as size_t,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl mixed_wide {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         first: 0i32,
// CHECK-NEXT:         second: 0i64,
// CHECK-NEXT:         third: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl outer_fixed {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         first: 0i32,
// CHECK-NEXT:         inner: fixed::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl outer_long {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         first: 0i32,
// CHECK-NEXT:         inner: mixed_long::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl wide_char {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         first: 0i16,
// CHECK-NEXT:         second: 0 as wchar_t,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut global_fixed: fixed = fixed {
// CHECK-NEXT:     first: 2i32,
// CHECK-NEXT:     ..fixed::ZERO
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut global_mixed: mixed_long = mixed_long {
// CHECK-NEXT:     first: 1i32,
// CHECK-NEXT:     ..mixed_long::ZERO
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: use core::ffi::c_long;
// CHECK-NEXT: use slate_support::size_t;
// CHECK-NEXT: use slate_support::wchar_t;
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::memcmp;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
