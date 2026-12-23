#include <stdio.h>

#pragma pack(4)
struct inner {
    long long p;
    int i;
    int list[2];
    struct {
        short low, high;
    } pair;
};

struct __attribute__((aligned(8))) outer {
    int head;
    struct inner a;
    _Complex double z;
    double tail[];
};
#pragma pack()

static long long *first(struct outer *x) { return &x->a.p; }
static int *second(struct outer *x) { return &x->a.i; }
static int *element(struct outer *x, int n) { return &x->a.list[n]; }
static short *deep(struct outer *x) { return &x->a.pair.high; }
const long long *shared(struct outer *x) { return &x->a.p; }
void *shared_record(struct outer *x) { return &x->a; }
static double *imaginary(struct outer *x) { return &__imag__ x->z; }

int main(void) {
    static struct outer x;
    __builtin_memset(&x, 0, sizeof x);
    x.head = 1;
    x.a.p = 2;
    x.a.i = 3;
    x.a.list[1] = 4;
    x.a.pair.high = 5;
    int copy;
    __builtin_memcpy(&copy, second(&x), sizeof copy);
    *second(&x) = 30;
    *element(&x, 0) = 40;
    *deep(&x) += 50;
    long long wide;
    __builtin_memcpy(&wide, first(&x), sizeof wide);
    wide += 20;
    __builtin_memcpy(first(&x), &wide, sizeof wide);
    double part = 6.5;
    __builtin_memcpy(imaginary(&x), &part, sizeof part);
    printf("%d %lld %d %d %d %d\n", copy, x.a.p, x.a.i, x.a.list[0], x.a.list[1], x.a.pair.high);
    printf("%.1f %.1f\n", __real__ x.z, __imag__ x.z);
    printf("%d %d\n", (int)((char *)first(&x) - (char *)&x), (int)((char *)deep(&x) - (char *)&x));
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     #[link_name = "memset"]
// CHECK-NEXT:     fn __builtin_memset([[ARG_0:arg[0-9]+]]: *mut (), [[ARG_1:arg[0-9]+]]: i32, [[ARG_2:arg[0-9]+]]: u64) -> *mut ();
// CHECK-NEXT:     #[link_name = "memcpy"]
// CHECK-NEXT:     fn __builtin_memcpy([[ARG_0]]: *mut (), [[ARG_1]]: *const (), [[ARG_2]]: u64) -> *mut ();
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, packed(4))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct inner {
// CHECK-NEXT:     p: i64,
// CHECK-NEXT:     i: i32,
// CHECK-NEXT:     list: [i32; 2],
// CHECK-NEXT:     pair: __SlateRecord_packed_nested_field_address_c_8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_packed_nested_field_address_c_8 {
// CHECK-NEXT:     low: i16,
// CHECK-NEXT:     high: i16,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(8))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct outer {
// CHECK-NEXT:     head: core::mem::MaybeUninit<[u8; 4]>,
// CHECK-NEXT:     a: core::mem::MaybeUninit<[u8; 24]>,
// CHECK-NEXT:     z: core::mem::MaybeUninit<[u8; 16]>,
// CHECK-NEXT:     tail: core::mem::MaybeUninit<[u8; 0]>,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn first(x__0: *mut outer) -> *mut i64 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(core::ptr::addr_of_mut!((*x__0).a) as *mut inner)).p)
// CHECK-NEXT:             as *mut i64
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn second(x__0: *mut outer) -> *mut i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(core::ptr::addr_of_mut!((*x__0).a) as *mut inner)).i)
// CHECK-NEXT:             as *mut i32
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn element(x__0: *mut outer, n: i32) -> *mut i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*(core::ptr::addr_of_mut!((*x__0).a)
// CHECK-NEXT:                 as *mut inner)).list) as *mut i32)
// CHECK-NEXT:             .offset(n as isize)
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn deep(x__0: *mut outer) -> *mut i16 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*core::ptr::addr_of_mut!((*(core::ptr::addr_of_mut!((*x__0).a)
// CHECK-NEXT:             as *mut inner)).pair)).high) as *mut i16
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn shared(x__0: &outer) -> *const i64 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*(core::ptr::addr_of!((*x__0).a) as *mut inner)).p)
// CHECK-NEXT:             as *mut i64) as *const i64
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn shared_record(x__0: &outer) -> *mut () {
// CHECK-NEXT:     ((core::ptr::addr_of!((*x__0).a) as *mut inner) as *mut inner) as *mut ()
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn imaginary(x__0: *mut outer) -> *mut f64 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::addr_of_mut!((*(core::ptr::addr_of_mut!((*x__0).z)
// CHECK-NEXT:             as *mut num_complex::Complex<f64>)).im) as *mut f64
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::write_bytes(core::ptr::addr_of_mut!(x) as *mut u8, 0u8, 48 as usize)
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { (core::ptr::addr_of_mut!(x.head) as *mut i32).write_unaligned(1i32) };
// CHECK-NEXT:     let [[T_0:__t[0-9]+]] = 2i64;
// CHECK-NEXT:     let [[T_1:__t[0-9]+]] = unsafe { core::ptr::addr_of_mut!(x.a) as *mut inner };
// CHECK-NEXT:     let mut [[T_2:__t[0-9]+]] = unsafe { [[T_1]].read_unaligned() };
// CHECK-NEXT:     [[T_2]].p = [[T_0]];
// CHECK-NEXT:     unsafe { [[T_1]].write_unaligned([[T_2]]) };
// CHECK-NEXT:     let [[T_3:__t[0-9]+]] = 3i32;
// CHECK-NEXT:     let [[T_4:__t[0-9]+]] = unsafe { core::ptr::addr_of_mut!(x.a) as *mut inner };
// CHECK-NEXT:     let mut [[T_5:__t[0-9]+]] = unsafe { [[T_4]].read_unaligned() };
// CHECK-NEXT:     [[T_5]].i = [[T_3]];
// CHECK-NEXT:     unsafe { [[T_4]].write_unaligned([[T_5]]) };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (core::ptr::addr_of_mut!((*(core::ptr::addr_of_mut!(x.a) as *mut inner)).list)
// CHECK-NEXT:                 as *mut i32)
// CHECK-NEXT:             .add(1)
// CHECK-NEXT:             .write_unaligned(4i32)
// CHECK-NEXT:     };
// CHECK-NEXT:     let [[T_6:__t[0-9]+]] = 5i16;
// CHECK-NEXT:     let [[T_7:__t[0-9]+]] = unsafe { core::ptr::addr_of_mut!(x.a) as *mut inner };
// CHECK-NEXT:     let mut [[T_8:__t[0-9]+]] = unsafe { [[T_7]].read_unaligned() };
// CHECK-NEXT:     [[T_8]].pair.high = [[T_6]];
// CHECK-NEXT:     unsafe { [[T_7]].write_unaligned([[T_8]]) };
// CHECK-NEXT:     let mut copy: i32 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             second(core::ptr::addr_of_mut!(x)) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(copy) as *mut u8,
// CHECK-NEXT:             (core::mem::size_of::<i32>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *second(core::ptr::addr_of_mut!(x)) = 30;
// CHECK-NEXT:         *element(core::ptr::addr_of_mut!(x), 0) = 40;
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: *mut i16 = deep(core::ptr::addr_of_mut!(x));
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         *[[V_0]] = ((*[[V_0]] as i32) + 50) as i16;
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut wide: i64 = 0;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             first(core::ptr::addr_of_mut!(x)) as *const u8,
// CHECK-NEXT:             core::ptr::addr_of_mut!(wide) as *mut u8,
// CHECK-NEXT:             (core::mem::size_of::<i64>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     wide += 20;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(wide) as *const u8,
// CHECK-NEXT:             first(core::ptr::addr_of_mut!(x)) as *mut u8,
// CHECK-NEXT:             (core::mem::size_of::<i64>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let mut part: f64 = 6.5f64;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         core::ptr::copy_nonoverlapping(
// CHECK-NEXT:             core::ptr::addr_of_mut!(part) as *const u8,
// CHECK-NEXT:             imaginary(core::ptr::addr_of_mut!(x)) as *mut u8,
// CHECK-NEXT:             (core::mem::size_of::<f64>() as u64) as usize,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %lld %d %d %d %d\n".as_ptr(),
// CHECK-NEXT:             copy,
// CHECK-NEXT:             {
// CHECK-NEXT:                 let [[T_9:__t[0-9]+]] = (core::ptr::addr_of!(x.a) as *const inner).read_unaligned();
// CHECK-NEXT:                 [[T_9]].p
// CHECK-NEXT:             },
// CHECK-NEXT:             {
// CHECK-NEXT:                 let [[T_10:__t[0-9]+]] = (core::ptr::addr_of!(x.a) as *const inner).read_unaligned();
// CHECK-NEXT:                 [[T_10]].i
// CHECK-NEXT:             },
// CHECK-NEXT:             (core::ptr::addr_of_mut!((*(core::ptr::addr_of_mut!(x.a)
// CHECK-NEXT:                     as *mut inner)).list) as *mut i32)
// CHECK-NEXT:                 .add(0)
// CHECK-NEXT:                 .read_unaligned(),
// CHECK-NEXT:             (core::ptr::addr_of_mut!((*(core::ptr::addr_of_mut!(x.a)
// CHECK-NEXT:                     as *mut inner)).list) as *mut i32)
// CHECK-NEXT:                 .add(1)
// CHECK-NEXT:                 .read_unaligned(),
// CHECK-NEXT:             ({
// CHECK-NEXT:                 let [[T_11:__t[0-9]+]] = (core::ptr::addr_of!(x.a) as *const inner).read_unaligned();
// CHECK-NEXT:                 [[T_11]].pair.high
// CHECK-NEXT:             }) as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%.1f %.1f\n".as_ptr(),
// CHECK-NEXT:             {
// CHECK-NEXT:                 let [[T_12:__t[0-9]+]] = (core::ptr::addr_of!(x.z)
// CHECK-NEXT:                         as *const num_complex::Complex<f64>)
// CHECK-NEXT:                     .read_unaligned();
// CHECK-NEXT:                 [[T_12]].re
// CHECK-NEXT:             },
// CHECK-NEXT:             {
// CHECK-NEXT:                 let [[T_13:__t[0-9]+]] = (core::ptr::addr_of!(x.z)
// CHECK-NEXT:                         as *const num_complex::Complex<f64>)
// CHECK-NEXT:                     .read_unaligned();
// CHECK-NEXT:                 [[T_13]].im
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((first(core::ptr::addr_of_mut!(x)) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(x) as *mut i8) as *mut i8) as i64)
// CHECK-NEXT:                 as i32
// CHECK-NEXT:         },
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             ((deep(core::ptr::addr_of_mut!(x)) as *mut i8)
// CHECK-NEXT:                 .offset_from((core::ptr::addr_of_mut!(x) as *mut i8) as *mut i8) as i64)
// CHECK-NEXT:                 as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut x: outer = unsafe { core::mem::zeroed() };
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
