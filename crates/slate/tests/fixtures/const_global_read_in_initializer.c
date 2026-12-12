#include <stdio.h>

#define ALIGN(x, a) (((x) + ((__typeof__(x))(a) - 1)) & ~((__typeof__(x))(a) - 1))

static const unsigned buck_vranges_count = 11;
struct regulator_desc { const char *name; unsigned n_voltages; };
static const struct regulator_desc regulators[] = {
    { "buck1", buck_vranges_count },
    { .name = "buck2", .n_voltages = buck_vranges_count + 1 },
};

static const unsigned image_data_size = 100;
static const unsigned output_offset = ALIGN(image_data_size, 64);
static const unsigned char low_byte = (unsigned char)(output_offset + 200);
static const unsigned chained = output_offset * 2;

static const double scale = 2.5;
static const double doubled = scale * 2;

static const struct regulator_desc copied = { "copy", 3 };
static const struct regulator_desc whole = copied;

int main(void) {
    printf("%s %u %s %u\n", regulators[0].name, regulators[0].n_voltages, regulators[1].name,
           regulators[1].n_voltages);
    printf("%u %u %u %g\n", output_offset, low_byte, chained, doubled);
    printf("%s %u\n", whole.name, whole.n_voltages);
    return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![allow(long_running_const_eval)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: static buck_vranges_count: u32 = 11;
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(transparent)]
// CHECK-NEXT: struct __SlateConst<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateConst<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct regulator_desc {
// CHECK-NEXT:     name: *const i8,
// CHECK-NEXT:     n_voltages: u32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static regulators: __SlateAlign16<[regulator_desc; 2]> = __SlateAlign16(
// CHECK-NEXT:     [
// CHECK-NEXT:         regulator_desc {
// CHECK-NEXT:             name: c"buck1".as_ptr(),
// CHECK-NEXT:             n_voltages: 11u32,
// CHECK-NEXT:         },
// CHECK-NEXT:         regulator_desc {
// CHECK-NEXT:             name: c"buck2".as_ptr(),
// CHECK-NEXT:             n_voltages: 11u32.wrapping_add(1u32),
// CHECK-NEXT:         },
// CHECK-NEXT:     ],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static image_data_size: u32 = 100;
// CHECK-EMPTY:
// CHECK-NEXT: static output_offset: u32 = 100u32.wrapping_add((64i32 as u32).wrapping_sub(1u32))
// CHECK-NEXT:     & !(64i32 as u32).wrapping_sub(1u32);
// CHECK-EMPTY:
// CHECK-NEXT: static low_byte: u8 = (100u32.wrapping_add((64i32 as u32).wrapping_sub(1u32))
// CHECK-NEXT:         & !(64i32 as u32).wrapping_sub(1u32))
// CHECK-NEXT:     .wrapping_add(200u32) as u8;
// CHECK-EMPTY:
// CHECK-NEXT: static chained: u32 = (100u32.wrapping_add((64i32 as u32).wrapping_sub(1u32))
// CHECK-NEXT:         & !(64i32 as u32).wrapping_sub(1u32))
// CHECK-NEXT:     .wrapping_mul(2u32);
// CHECK-EMPTY:
// CHECK-NEXT: static scale: f64 = 2.5f64;
// CHECK-EMPTY:
// CHECK-NEXT: static doubled: f64 = 2.5f64 * (2i32 as f64);
// CHECK-EMPTY:
// CHECK-NEXT: static copied: __SlateConst<regulator_desc> = __SlateConst(
// CHECK-NEXT:     {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: regulator_desc = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].name = c"copy".as_ptr();
// CHECK-NEXT:         [[T_0]].n_voltages = 3u32;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static whole: __SlateConst<regulator_desc> = __SlateConst(
// CHECK-NEXT:     {
// CHECK-NEXT:         let mut [[T_0]]: regulator_desc = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].name = c"copy".as_ptr();
// CHECK-NEXT:         [[T_0]].n_voltages = 3u32;
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     },
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%s %u %s %u\n".as_ptr(),
// CHECK-NEXT:             regulators.0[0].name,
// CHECK-NEXT:             regulators.0[0].n_voltages,
// CHECK-NEXT:             regulators.0[1].name,
// CHECK-NEXT:             regulators.0[1].n_voltages,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%u %u %u %g\n".as_ptr(),
// CHECK-NEXT:             output_offset,
// CHECK-NEXT:             low_byte as i32,
// CHECK-NEXT:             chained,
// CHECK-NEXT:             doubled,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%s %u\n".as_ptr(), whole.0.name, whole.0.n_voltages)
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
