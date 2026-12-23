// merge-sources: units/named_types_helper.c
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef unsigned long uLong;

struct counters {
    unsigned long total;
    long delta;
    size_t bytes;
    uint64_t wide;
    char tag;
    const char *name;
    char label[4];
};

struct tally {
    long count;
    size_t bytes;
    char tag;
};

extern long tally_sum(const struct tally *tally);

static struct counters shared = {1UL, -2L, 3, 4, 'x', "shared", "abc"};

uLong add_total(uLong left, unsigned long right) { return left + right; }

long negate(long value) { return -value; }

size_t measure(const char *text, size_t limit) {
    size_t length = 0;
    while (length < limit && text[length]) {
        length += 1;
    }
    return length;
}

uint64_t widen(uint32_t value) { return (uint64_t)value << 32; }

uLong apply(uLong (*operation)(uLong, unsigned long), uLong value) {
    return operation(value, 1UL);
}

uLong clamp_base(uLong value, unsigned char byte, size_t length) {
    if (length < 16) {
        value += byte;
    }
    if (value >= 65521U) {
        value -= 65521U;
    }
    return value;
}

size_t width_of_long(void) { return sizeof(long); }

int main(void) {
    struct tally tally = {5, 6, 'a'};
    uLong total = add_total(shared.total, 41UL);
    long delta = negate(shared.delta);
    size_t bytes = measure(shared.name, 16) + shared.bytes;
    printf("%lu %ld %zu %llu %c %s\n", total, delta, bytes,
           (unsigned long long)widen(1), shared.tag, shared.label);
    printf("%lu %llu\n", apply(add_total, total), (unsigned long long)shared.wide);
    printf("%lu %ld\n", clamp_base(65530UL, 200, 3), tally_sum(&tally));
    printf("%d\n", width_of_long() == sizeof(long));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}target linux-x86_64: 2 compiles
// CHECK-NEXT:   named_types.c: [] 1 compiled
// CHECK-NEXT:   units/named_types_helper.c: [] 1 compiled
// CHECK-NEXT: target windows-x86_64: 2 compiles
// CHECK-NEXT:   named_types.c: [] 1 compiled
// CHECK-NEXT:   units/named_types_helper.c: [] 1 compiled
// CHECK-NEXT: total: 4 compiles across 2 targets
// CHECK-NEXT: unit named_types: 19 items, 1 gated, 0 duplicated functions
// CHECK-NEXT:   spliced fn:add_total: 2 variants
// CHECK-NEXT:   spliced fn:__slate_main: 2 variants
// CHECK-NEXT: unit named_types_helper: 6 items, 1 gated, 0 duplicated functions
// CHECK-NEXT: macros: 0 function-like, 0 lifted at least once (expansions counted per distinct compile)
// CHECK-NEXT: projection: 12 checked, 0 not translatable, 0 mismatches
// CHECK-NEXT: signatures: 2 shared symbols, 0 mismatches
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
// CHECK-NEXT: #[path = "named_types_helper.rs"]
// CHECK-NEXT: mod __slate_unit_named_types_helper;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct counters {
// CHECK-NEXT:     total: c_ulong,
// CHECK-NEXT:     delta: c_long,
// CHECK-NEXT:     bytes: size_t,
// CHECK-NEXT:     wide: u64,
// CHECK-NEXT:     tag: c_char,
// CHECK-NEXT:     name: *const c_char,
// CHECK-NEXT:     label: [c_char; 4],
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct tally {
// CHECK-NEXT:     count: c_long,
// CHECK-NEXT:     bytes: size_t,
// CHECK-NEXT:     tag: c_char,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: #[cfg_attr(unix, unsafe(link_section = ".text.slate_distinct.named_types.add_total"))]
// CHECK-NEXT: extern "C-unwind" fn add_total(left: c_ulong, right: c_ulong) -> c_ulong {
// CHECK-NEXT:     left.wrapping_add(right)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn apply(
// CHECK-NEXT:     operation: Option<unsafe extern "C-unwind" fn(c_ulong, c_ulong) -> c_ulong>,
// CHECK-NEXT:     value: c_ulong,
// CHECK-NEXT: ) -> c_ulong {
// CHECK-NEXT:     unsafe { operation.unwrap()(value, 1) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn clamp_base(
// CHECK-NEXT:     mut value: c_ulong,
// CHECK-NEXT:     byte: u8,
// CHECK-NEXT:     length: size_t,
// CHECK-NEXT: ) -> c_ulong {
// CHECK-NEXT:     if length < 16 {
// CHECK-NEXT:         value = value.wrapping_add(byte as c_ulong);
// CHECK-NEXT:     }
// CHECK-NEXT:     if value >= 65521 {
// CHECK-NEXT:         value = value.wrapping_sub(65521);
// CHECK-NEXT:     }
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn measure(text: *const c_char, limit: size_t) -> size_t {
// CHECK-NEXT:     let mut length: size_t = 0;
// CHECK-NEXT:     while length < limit && (unsafe { *text.add(length as usize) }) != 0 {
// CHECK-NEXT:         length = length.wrapping_add(1);
// CHECK-NEXT:     }
// CHECK-NEXT:     length
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn negate(value: c_long) -> c_long {
// CHECK-NEXT:     -value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn widen(value: u32) -> u64 {
// CHECK-NEXT:     (value as u64) << 32i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn width_of_long() -> size_t {
// CHECK-NEXT:     core::mem::size_of::<c_long>() as size_t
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
// CHECK-NEXT: //! merge-sources: units/named_types_helper.c
// CHECK-NEXT: #[cfg(not(any(all(target_arch = "x86_64", target_os = "linux", target_env = "gnu"), all(target_arch = "x86_64", windows, target_env = "msvc"))))]
// CHECK-NEXT: compile_error!("this crate was not translated for this target");
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut tally: tally = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: tally = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].count = 5 as c_long;
// CHECK-NEXT:         [[T_0]].bytes = 6 as size_t;
// CHECK-NEXT:         [[T_0]].tag = b'a' as c_char;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let total: c_ulong = add_total(unsafe { shared.total }, 41);
// CHECK-NEXT:     let delta: c_long = negate(unsafe { shared.delta });
// CHECK-NEXT:     let bytes: size_t = measure(unsafe { shared.name }, 16)
// CHECK-NEXT:         .wrapping_add(unsafe { shared.bytes });
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%lu %ld %zu %llu %c %s\n".as_ptr(),
// CHECK-NEXT:                 total,
// CHECK-NEXT:                 delta,
// CHECK-NEXT:                 bytes,
// CHECK-NEXT:                 widen(1) as u64,
// CHECK-NEXT:                 shared.tag as i32,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(shared.label) as *mut c_char,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%lu %llu\n".as_ptr(),
// CHECK-NEXT:                 apply(Some(add_total), total),
// CHECK-NEXT:                 shared.wide as u64,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%lu %ld\n".as_ptr(),
// CHECK-NEXT:                 clamp_base(65530, 200, 3),
// CHECK-NEXT:                 tally_sum(core::ptr::addr_of_mut!(tally) as *const tally),
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     #[cfg(windows)]
// CHECK-NEXT:     {
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             slate_support::printf(
// CHECK-NEXT:                 c"%d\n".as_ptr(),
// CHECK-NEXT:                 (width_of_long() == (core::mem::size_of::<c_long>() as size_t)) as i32,
// CHECK-NEXT:             )
// CHECK-NEXT:         };
// CHECK-NEXT:         slate_support::__slate_flush_stdout();
// CHECK-NEXT:     }
// CHECK-NEXT:     #[cfg(unix)]
// CHECK-NEXT:     {
// CHECK-NEXT:         slate_support::c_println!(
// CHECK-NEXT:             "{} {} {} {} {} {}",
// CHECK-NEXT:             total,
// CHECK-NEXT:             delta,
// CHECK-NEXT:             bytes,
// CHECK-NEXT:             widen(1) as u64,
// CHECK-NEXT:             slate_support::c_byte(unsafe { shared.tag as u8 }),
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 slate_support::c_text(
// CHECK-NEXT:                     core::ptr::addr_of_mut!(shared.label) as *mut c_char,
// CHECK-NEXT:                 )
// CHECK-NEXT:             }
// CHECK-NEXT:         );
// CHECK-NEXT:         println!("{} {}", apply(Some(add_total), total), unsafe { shared.wide as u64 });
// CHECK-NEXT:         println!(
// CHECK-NEXT:             "{} {}",
// CHECK-NEXT:             clamp_base(65530, 200, 3),
// CHECK-NEXT:             unsafe { tally_sum(core::ptr::addr_of_mut!(tally) as *const tally) }
// CHECK-NEXT:         );
// CHECK-NEXT:         println!(
// CHECK-NEXT:             "{}",
// CHECK-NEXT:             (width_of_long() == (core::mem::size_of::<c_long>() as size_t)) as i32
// CHECK-NEXT:         );
// CHECK-NEXT:     }
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut shared: counters = counters {
// CHECK-NEXT:     total: 1 as c_ulong,
// CHECK-NEXT:     delta: -2 as c_long,
// CHECK-NEXT:     bytes: 3 as size_t,
// CHECK-NEXT:     wide: 4u64,
// CHECK-NEXT:     tag: b'x' as c_char,
// CHECK-NEXT:     name: c"shared".as_ptr(),
// CHECK-NEXT:     label: slate_support::__slate_chars(b"abc\0"),
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     fn tally_sum([[ARG_0:arg[0-9]+]]: *const tally) -> c_long;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: use core::ffi::c_long;
// CHECK-NEXT: use core::ffi::c_ulong;
// CHECK-NEXT: use slate_support::size_t;
// CHECK-NEXT: file named_types_helper.rs
// CHECK-NEXT: #[cfg(windows)]
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct tally {
// CHECK-NEXT:     count: c_long,
// CHECK-NEXT:     bytes: size_t,
// CHECK-NEXT:     tag: c_char,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(no_mangle)]
// CHECK-NEXT: extern "C-unwind" fn tally_sum(tally: *const tally) -> c_long {
// CHECK-NEXT:     unsafe { (*tally).count + ((*tally).bytes as c_long) + ((*tally).tag as c_long) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: use core::ffi::c_char;
// CHECK-NEXT: use core::ffi::c_long;
// CHECK-NEXT: use slate_support::size_t;
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
