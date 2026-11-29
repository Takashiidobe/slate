// { dg-options "/Zc:preprocessor" }
#include <stdio.h>

struct pair {
    int a;
    int b;
};

static int g;
static int order;
static int cells[4];
static struct pair record;
static int *pointer = &g;
static unsigned ug;
static signed char narrow;
static long long wide;
static double real;

static void reset(void) {
    g = 3;
    order = 0;
    cells[0] = cells[1] = cells[2] = cells[3] = 3;
    record.a = record.b = 3;
    ug = 3;
    narrow = 3;
    wide = 3;
    real = 3;
}

static int change(void) {
    order = order * 10 + 2;
    g += 5;
    cells[1] += 5;
    record.b += 5;
    ug += 5;
    narrow += 5;
    wide += 5;
    real += 5;
    return 4;
}

static unsigned change_unsigned(void) { return (unsigned)change(); }
static long long change_wide(void) { return change(); }
static double change_real(void) { return change(); }

static int first(void) {
    order = order * 10 + 1;
    return 3;
}

static int *where(void) {
    order = order * 10 + 1;
    g += 5;
    return &cells[2];
}

static int index_of(void) {
    order = order * 10 + 1;
    g += 5;
    return 2;
}

static void assignments(void) {
    reset();
    *where() = g;
    printf("%d\n", cells[2]);
    reset();
    *where() += g;
    printf("%d\n", cells[2]);
    reset();
    cells[index_of()] = g;
    printf("%d\n", cells[2]);
    reset();
    cells[index_of()] += g;
    printf("%d\n", cells[2]);
    reset();
    *where() = change();
    printf("%d %d\n", order, cells[2]);
    reset();
    *where() += change();
    printf("%d %d\n", order, cells[2]);
    reset();
    g += change();
    printf("%d\n", g);
    reset();
    g = g + change();
    printf("%d\n", g);
    reset();
    cells[1] = cells[1] + change();
    printf("%d\n", cells[1]);
    reset();
    int kept = *where() = g;
    printf("%d %d\n", kept, cells[2]);
}

static void operands(void) {
    int result;
    reset();
    result = g + change();
    printf("%d ", result);
    reset();
    result = g - change();
    printf("%d ", result);
    reset();
    result = g * change();
    printf("%d ", result);
    reset();
    result = g / change();
    printf("%d ", result);
    reset();
    result = g & change();
    printf("%d ", result);
    reset();
    result = g << change();
    printf("%d ", result);
    reset();
    result = -g + change();
    printf("%d ", result);
    reset();
    result = (g + 1) + change();
    printf("%d ", result);
    reset();
    result = (2 * g) + change();
    printf("%d ", result);
    reset();
    result = change() - g;
    printf("%d\n", result);
}

static void memory(void) {
    int result;
    reset();
    result = *pointer + change();
    printf("%d ", result);
    reset();
    result = cells[1] + change();
    printf("%d ", result);
    reset();
    result = record.b + change();
    printf("%d ", result);
    reset();
    result = cells[1] - change();
    printf("%d\n", result);
}

static void types(void) {
    reset();
    unsigned u = ug + change_unsigned();
    printf("%u ", u);
    reset();
    u = (ug + 1) + change_unsigned();
    printf("%u ", u);
    reset();
    int n = narrow + change();
    printf("%d ", n);
    reset();
    long long w = wide + change_wide();
    printf("%lld ", w);
    reset();
    w = (long long)g + change_wide();
    printf("%lld ", w);
    reset();
    double r = real + change_real();
    printf("%g ", r);
    reset();
    r = real / change_real();
    printf("%g\n", r);
}

static void comparisons(void) {
    reset();
    int less = g < change();
    reset();
    int greater = g > change();
    reset();
    int less_equal = g <= change();
    reset();
    int greater_equal = g >= change();
    reset();
    int equal = g == change() - 1;
    reset();
    int different = g != change() - 1;
    reset();
    int through = *pointer < change();
    printf("%d %d %d %d %d %d %d\n", less, greater, less_equal, greater_equal, equal, different, through);
}

static void calls(void) {
    reset();
    int sum = first() + change();
    printf("%d %d ", order, sum);
    reset();
    int difference = first() - change();
    printf("%d %d ", order, difference);
    reset();
    int less = first() < change();
    printf("%d %d\n", order, less);
}

static int kept;

static int pair(int a, int b) { return a * 100 + b; }

static void hoisted(void) {
    reset();
    int sum = g + (kept = change());
    reset();
    int reversed = pair(change(), g);
    reset();
    int comma = g + (change(), 1);
    reset();
    int list[2] = {g, kept = change()};
    reset();
    int conditional = g + (kept ? change() : 0);
    printf("%d %d %d %d %d\n", sum, reversed, comma, list[0], conditional);
}

static void scaled(void) {
    int result;
    reset();
    result = (g - 1) + change();
    printf("%d ", result);
    reset();
    result = (1 - g) + change();
    printf("%d ", result);
    reset();
    result = (g * 3) + change();
    printf("%d ", result);
    reset();
    result = (g << 2) + change();
    printf("%d ", result);
    reset();
    result = (g << 4) + change();
    printf("%d ", result);
    reset();
    result = (2 * g + 1) + change();
    printf("%d ", result);
    reset();
    result = (record.b + 1) + change();
    printf("%d ", result);
    reset();
    result = (*pointer + 1) + change();
    printf("%d ", result);
    reset();
    result = (g + 1) * change();
    printf("%d ", result);
    reset();
    result = (2 * g) * change();
    printf("%d\n", result);
}

int main(void) {
    hoisted();
    scaled();
    assignments();
    operands();
    memory();
    types();
    comparisons();
    calls();
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-pc-windows-msvc
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![allow(arithmetic_overflow, unconditional_panic)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: //! { dg-options "/Zc:preprocessor" }
// CHECK-NEXT: mod __slate_oldnames {
// CHECK-NEXT:     #[link(name = "oldnames")]
// CHECK-NEXT:     unsafe extern "C" {}
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct pair {
// CHECK-NEXT:     a: i32,
// CHECK-NEXT:     b: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: static mut g: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static mut order: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static mut cells: __SlateAlign16<[i32; 4]> = __SlateAlign16(
// CHECK-NEXT:     unsafe { core::mem::zeroed() },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut record: pair = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static mut pointer: *mut i32 = core::ptr::addr_of_mut!(g);
// CHECK-EMPTY:
// CHECK-NEXT: static mut ug: u32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static mut narrow: i8 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static mut wide: i64 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static mut real: f64 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn reset() {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         g = 3;
// CHECK-NEXT:         order = 0;
// CHECK-NEXT:         cells.0[3] = 3;
// CHECK-NEXT:         cells.0[2] = 3;
// CHECK-NEXT:         cells.0[1] = 3;
// CHECK-NEXT:         cells.0[0] = 3;
// CHECK-NEXT:         record.b = 3;
// CHECK-NEXT:         record.a = 3;
// CHECK-NEXT:         ug = 3;
// CHECK-NEXT:         narrow = 3;
// CHECK-NEXT:         wide = 3;
// CHECK-NEXT:         real = 3i32 as f64;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn change() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         order = order * 10 + 2;
// CHECK-NEXT:         g += 5;
// CHECK-NEXT:         cells.0[1] += 5;
// CHECK-NEXT:         record.b += 5;
// CHECK-NEXT:         ug = ug.wrapping_add(5);
// CHECK-NEXT:         narrow = ((narrow as i32) + 5) as i8;
// CHECK-NEXT:         wide += 5;
// CHECK-NEXT:         real += 5i32 as f64;
// CHECK-NEXT:     }
// CHECK-NEXT:     4
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn change_unsigned() -> u32 {
// CHECK-NEXT:     change() as u32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn change_wide() -> i64 {
// CHECK-NEXT:     change() as i64
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn change_real() -> f64 {
// CHECK-NEXT:     change() as f64
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn first() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         order = order * 10 + 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     3
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn r#where() -> *mut i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         order = order * 10 + 1;
// CHECK-NEXT:         g += 5;
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe { (core::ptr::addr_of_mut!(cells.0) as *mut i32).add(2) }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn index_of() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         order = order * 10 + 1;
// CHECK-NEXT:         g += 5;
// CHECK-NEXT:     }
// CHECK-NEXT:     2
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn assignments() {
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: *mut i32 = r#where();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_0]] = g;
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), cells.0[2]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: *mut i32 = r#where();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_1]] += g;
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), cells.0[2]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_2:__v[0-9]+]]: *mut i32 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!(cells.0) as *mut i32).offset(index_of() as isize)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_2]] = g;
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), cells.0[2]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_3:__v[0-9]+]]: *mut i32 = unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!(cells.0) as *mut i32).offset(index_of() as isize)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_3]] += g;
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), cells.0[2]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *r#where() = change();
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %d\n".as_ptr(), order, cells.0[2]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_4:__v[0-9]+]]: *mut i32 = r#where();
// CHECK-NEXT:     let [[V_5:__v[0-9]+]]: i32 = change();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_4]] += [[V_5]];
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %d\n".as_ptr(), order, cells.0[2]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_6:__v[0-9]+]]: i32 = change();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         g += [[V_6]];
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), g) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_7:__v[0-9]+]]: i32 = change();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         g = g + [[V_7]];
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), g) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_8:__v[0-9]+]]: i32 = change();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         cells.0[1] = cells.0[1] + [[V_8]];
// CHECK-NEXT:     }
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), cells.0[1]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_9:__v[0-9]+]]: *mut i32 = r#where();
// CHECK-NEXT:     let [[V_10:__v[0-9]+]]: i32 = unsafe { g };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_9]] = [[V_10]];
// CHECK-NEXT:     }
// CHECK-NEXT:     let kept__0: i32 = [[V_10]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %d\n".as_ptr(), kept__0, cells.0[2]) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn operands() {
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_0]]: i32 = change();
// CHECK-NEXT:     let mut result: i32 = (unsafe { g }) + [[V_0]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_1]]: i32 = change();
// CHECK-NEXT:     result = (unsafe { g }) - [[V_1]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_2]]: i32 = change();
// CHECK-NEXT:     result = (unsafe { g }) * [[V_2]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_3]]: i32 = change();
// CHECK-NEXT:     result = (unsafe { g }) / [[V_3]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_4]]: i32 = change();
// CHECK-NEXT:     result = (unsafe { g }) & [[V_4]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_5]]: i32 = change();
// CHECK-NEXT:     result = (unsafe { g }) << [[V_5]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     result = -unsafe { g } + change();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_6]]: i32 = change();
// CHECK-NEXT:     result = (unsafe { g }) + 1 + [[V_6]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_7]]: i32 = change();
// CHECK-NEXT:     result = 2 * unsafe { g } + [[V_7]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     result = change() - unsafe { g };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn memory() {
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_1]]: i32 = change();
// CHECK-NEXT:     let mut result: i32 = (unsafe { *pointer }) + [[V_1]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_2]]: i32 = change();
// CHECK-NEXT:     result = (unsafe { cells.0[1] }) + [[V_2]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_3]]: i32 = change();
// CHECK-NEXT:     result = (unsafe { record.b }) + [[V_3]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_4]]: i32 = change();
// CHECK-NEXT:     result = (unsafe { cells.0[1] }) - [[V_4]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn types() {
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_0]]: u32 = change_unsigned();
// CHECK-NEXT:     let mut u: u32 = unsafe { ug.wrapping_add([[V_0]]) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%u ".as_ptr(), u) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_1]]: u32 = change_unsigned();
// CHECK-NEXT:     u = unsafe { ug.wrapping_add(1).wrapping_add([[V_1]]) };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%u ".as_ptr(), u) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let n: i32 = (unsafe { narrow as i32 }) + change();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), n) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_2]]: i64 = change_wide();
// CHECK-NEXT:     let mut w: i64 = (unsafe { wide }) + [[V_2]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%lld ".as_ptr(), w) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     w = (unsafe { g as i64 }) + change_wide();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%lld ".as_ptr(), w) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_3]]: f64 = change_real();
// CHECK-NEXT:     let mut r: f64 = (unsafe { real }) + [[V_3]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%g ".as_ptr(), r) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_4]]: f64 = change_real();
// CHECK-NEXT:     r = (unsafe { real }) / [[V_4]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%g\n".as_ptr(), r) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn comparisons() {
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_0]]: i32 = change();
// CHECK-NEXT:     let less: i32 = ((unsafe { g }) < [[V_0]]) as i32;
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_1]]: i32 = change();
// CHECK-NEXT:     let greater: i32 = ((unsafe { g }) > [[V_1]]) as i32;
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_2]]: i32 = change();
// CHECK-NEXT:     let less_equal: i32 = ((unsafe { g }) <= [[V_2]]) as i32;
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_3]]: i32 = change();
// CHECK-NEXT:     let greater_equal: i32 = ((unsafe { g }) >= [[V_3]]) as i32;
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_4]]: i32 = change() - 1;
// CHECK-NEXT:     let equal: i32 = ((unsafe { g }) == [[V_4]]) as i32;
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_5]]: i32 = change() - 1;
// CHECK-NEXT:     let different: i32 = ((unsafe { g }) != [[V_5]]) as i32;
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_7]]: i32 = change();
// CHECK-NEXT:     let through: i32 = ((unsafe { *pointer }) < [[V_7]]) as i32;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %d %d %d %d %d\n".as_ptr(),
// CHECK-NEXT:             less,
// CHECK-NEXT:             greater,
// CHECK-NEXT:             less_equal,
// CHECK-NEXT:             greater_equal,
// CHECK-NEXT:             equal,
// CHECK-NEXT:             different,
// CHECK-NEXT:             through,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn calls() {
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let sum: i32 = first() + change();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %d ".as_ptr(), order, sum) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let difference: i32 = first() - change();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %d ".as_ptr(), order, difference) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let less: i32 = (first() < change()) as i32;
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d %d\n".as_ptr(), order, less) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut kept: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn pair(a: i32, b: i32) -> i32 {
// CHECK-NEXT:     a * 100 + b
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn hoisted() {
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_0]]: i32 = change();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         kept = [[V_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     let sum: i32 = (unsafe { g }) + [[V_0]];
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let reversed: i32 = pair(change(), unsafe { g });
// CHECK-NEXT:     reset();
// CHECK-NEXT:     change();
// CHECK-NEXT:     let comma: i32 = (unsafe { g }) + 1;
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let mut list: [i32; 2] = [0i32; 2];
// CHECK-NEXT:     let [[V_1]]: i32 = unsafe { g };
// CHECK-NEXT:     let [[V_2]]: i32 = change();
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         kept = [[V_2]];
// CHECK-NEXT:     }
// CHECK-NEXT:     list = [[[V_1]], [[V_2]]];
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let mut conditional: i32 = 0;
// CHECK-NEXT:     let [[V_3]]: i32 = if (unsafe { kept }) != 0 {
// CHECK-NEXT:         change()
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0
// CHECK-NEXT:     };
// CHECK-NEXT:     conditional = (unsafe { g }) + [[V_3]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %d %d %d\n".as_ptr(),
// CHECK-NEXT:             sum,
// CHECK-NEXT:             reversed,
// CHECK-NEXT:             comma,
// CHECK-NEXT:             list[0],
// CHECK-NEXT:             conditional,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn scaled() {
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_0]]: i32 = change();
// CHECK-NEXT:     let mut result: i32 = (unsafe { g }) - 1 + [[V_0]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     result = 1 - unsafe { g } + change();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     result = (unsafe { g }) * 3 + change();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_1]]: i32 = change();
// CHECK-NEXT:     result = ((unsafe { g }) << 2i32) + [[V_1]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     result = ((unsafe { g }) << 4i32) + change();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_2]]: i32 = change();
// CHECK-NEXT:     result = 2 * unsafe { g } + 1 + [[V_2]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     let [[V_3]]: i32 = change();
// CHECK-NEXT:     result = (unsafe { record.b }) + 1 + [[V_3]];
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     result = (unsafe { *pointer }) + 1 + change();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     result = ((unsafe { g }) + 1) * change();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d ".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     reset();
// CHECK-NEXT:     result = 2 * unsafe { g } * change();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe { slate_support::printf(c"%d\n".as_ptr(), result) };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     hoisted();
// CHECK-NEXT:     scaled();
// CHECK-NEXT:     assignments();
// CHECK-NEXT:     operands();
// CHECK-NEXT:     memory();
// CHECK-NEXT:     types();
// CHECK-NEXT:     comparisons();
// CHECK-NEXT:     calls();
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
