#include <string.h>
#include "api.h"

struct hidden {
    long double value;
};

static struct hidden instance = {6.5L};

int meter_name(struct meter **meter, const char *name) {
    return (int)((*meter)->scale * 2) + (int)strlen(name);
}

void meter_scale(struct meter *meter, long double factor) {
    meter->scale *= factor;
    meter->count += 1;
}

int meter_less(const struct meter *a, const struct meter *b) {
    return a->scale < b->scale;
}

int parse(const char *text, long double *out) {
    *out = (long double)strlen(text) / 2;
    return text[0];
}

long double total(const long double *values, int count) {
    long double sum = 0;
    for (int i = 0; i < count; ++i)
        sum += values[i];
    return sum;
}

int measure(const long double *values, int count) {
    int sum = 0;
    for (int i = 0; i < count; ++i)
        sum += (int)values[i];
    return sum;
}

int complex_name(long double _Complex *value, const char *name) {
    return (int)creall(*value) + (int)strlen(name);
}

int buffer_add(struct buffer *buffer, const char *text) {
    buffer->data = buffer->init.b;
    buffer->size += (int)strlen(text);
    strcpy(buffer->data, text);
    return buffer->size;
}

int hooks_run(struct hooks *hooks, const char *name) {
    hooks->calls += (int)strlen(name);
    return (int)hooks->apply(1.5L) + hooks->calls;
}

struct hidden *hidden_new(void) { return &instance; }

int hidden_name(struct hidden *hidden, const char *name) {
    return (int)(hidden->value * 2) + (int)strlen(name);
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}
// CHECK-NEXT: use crate::__slate_types::LongDouble;
// CHECK-NEXT: use crate::__slate_types::__SlateRecord_api_h_11;
// CHECK-NEXT: use crate::__slate_types::buffer;
// CHECK-NEXT: use crate::__slate_types::hidden;
// CHECK-NEXT: use crate::__slate_types::hooks;
// CHECK-NEXT: use crate::__slate_types::meter;
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C" {
// CHECK-NEXT:     safe fn __slate_f80_add(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_sub(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_mul(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_div(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_copysign(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_fmax(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_fmin(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_powi(__a: LongDouble, __n: i32) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_neg(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     fn __slate_f80_va_arg(__ap: *mut core::ffi::VaList<'static>) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_abs(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_ceil(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_floor(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_sqrt(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_cbrt(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_exp(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_exp2(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_expm1(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_log(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_log2(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_log10(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_log1p(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_sin(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_cos(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_tan(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_asin(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_acos(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_atan(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_sinh(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_cosh(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_tanh(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_asinh(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_acosh(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_atanh(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_nearbyint(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_fract(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_round(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_trunc(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_rint(__a: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_fmod(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_remainder(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_pow(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_fdim(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_hypot(__a: LongDouble, __b: LongDouble) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_signbit(__a: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_is_fp_class(__a: LongDouble, __flags: i32) -> bool;
// CHECK-NEXT:     safe fn __slate_cf80_add(
// CHECK-NEXT:         __a: num_complex::Complex<LongDouble>,
// CHECK-NEXT:         __b: num_complex::Complex<LongDouble>,
// CHECK-NEXT:     ) -> num_complex::Complex<LongDouble>;
// CHECK-NEXT:     safe fn __slate_cf80_sub(
// CHECK-NEXT:         __a: num_complex::Complex<LongDouble>,
// CHECK-NEXT:         __b: num_complex::Complex<LongDouble>,
// CHECK-NEXT:     ) -> num_complex::Complex<LongDouble>;
// CHECK-NEXT:     safe fn __slate_cf80_mul(
// CHECK-NEXT:         __a: num_complex::Complex<LongDouble>,
// CHECK-NEXT:         __b: num_complex::Complex<LongDouble>,
// CHECK-NEXT:     ) -> num_complex::Complex<LongDouble>;
// CHECK-NEXT:     safe fn __slate_cf80_div(
// CHECK-NEXT:         __a: num_complex::Complex<LongDouble>,
// CHECK-NEXT:         __b: num_complex::Complex<LongDouble>,
// CHECK-NEXT:     ) -> num_complex::Complex<LongDouble>;
// CHECK-NEXT:     safe fn __slate_cf80_mul_basic(
// CHECK-NEXT:         __a: num_complex::Complex<LongDouble>,
// CHECK-NEXT:         __b: num_complex::Complex<LongDouble>,
// CHECK-NEXT:     ) -> num_complex::Complex<LongDouble>;
// CHECK-NEXT:     safe fn __slate_cf80_div_basic(
// CHECK-NEXT:         __a: num_complex::Complex<LongDouble>,
// CHECK-NEXT:         __b: num_complex::Complex<LongDouble>,
// CHECK-NEXT:     ) -> num_complex::Complex<LongDouble>;
// CHECK-NEXT:     safe fn __slate_cf80_div_improved(
// CHECK-NEXT:         __a: num_complex::Complex<LongDouble>,
// CHECK-NEXT:         __b: num_complex::Complex<LongDouble>,
// CHECK-NEXT:     ) -> num_complex::Complex<LongDouble>;
// CHECK-NEXT:     safe fn __slate_cf80_neg(
// CHECK-NEXT:         __a: num_complex::Complex<LongDouble>,
// CHECK-NEXT:     ) -> num_complex::Complex<LongDouble>;
// CHECK-NEXT:     safe fn __slate_f80_fma(
// CHECK-NEXT:         __a: LongDouble,
// CHECK-NEXT:         __b: LongDouble,
// CHECK-NEXT:         __c: LongDouble,
// CHECK-NEXT:     ) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_lt(__a: LongDouble, __b: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_le(__a: LongDouble, __b: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_gt(__a: LongDouble, __b: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_ge(__a: LongDouble, __b: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_eq(__a: LongDouble, __b: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_ne(__a: LongDouble, __b: LongDouble) -> bool;
// CHECK-NEXT:     safe fn __slate_f80_from_i8(__a: i8) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_u8(__a: u8) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_i16(__a: i16) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_u16(__a: u16) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_i32(__a: i32) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_u32(__a: u32) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_i64(__a: i64) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_u64(__a: u64) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_i128(__a: i128) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_u128(__a: u128) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_f32(__a: f32) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_f64(__a: f64) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_from_bool(__a: bool) -> LongDouble;
// CHECK-NEXT:     safe fn __slate_f80_to_i8(__a: LongDouble) -> i8;
// CHECK-NEXT:     safe fn __slate_f80_to_u8(__a: LongDouble) -> u8;
// CHECK-NEXT:     safe fn __slate_f80_to_i16(__a: LongDouble) -> i16;
// CHECK-NEXT:     safe fn __slate_f80_to_u16(__a: LongDouble) -> u16;
// CHECK-NEXT:     safe fn __slate_f80_to_i32(__a: LongDouble) -> i32;
// CHECK-NEXT:     safe fn __slate_f80_to_u32(__a: LongDouble) -> u32;
// CHECK-NEXT:     safe fn __slate_f80_to_i64(__a: LongDouble) -> i64;
// CHECK-NEXT:     safe fn __slate_f80_to_u64(__a: LongDouble) -> u64;
// CHECK-NEXT:     safe fn __slate_f80_to_i128(__a: LongDouble) -> i128;
// CHECK-NEXT:     safe fn __slate_f80_to_u128(__a: LongDouble) -> u128;
// CHECK-NEXT:     safe fn __slate_f80_to_f32(__a: LongDouble) -> f32;
// CHECK-NEXT:     safe fn __slate_f80_to_f64(__a: LongDouble) -> f64;
// CHECK-NEXT:     safe fn __slate_f80_to_bool(__a: LongDouble) -> bool;
// CHECK-NEXT:     fn __slate_creall__rf80_cf80(_0: num_complex::Complex<LongDouble>) -> LongDouble;
// CHECK-NEXT:     fn __slate_icall__rf80_f80(_0: *const (), _1: LongDouble) -> LongDouble;
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut instance: hidden = hidden {
// CHECK-NEXT:     value: LongDouble([0, 0, 0, 0, 0, 0, 0, 208, 1, 64]),
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::strcpy;
// CHECK-NEXT: use slate_support::strlen;
// CHECK-EMPTY:
// CHECK-NEXT: pub fn meter_name(meter: &*mut meter, name: &core::ffi::CStr) -> i32 {
// CHECK-NEXT:     __slate_f80_to_i32(
// CHECK-NEXT:         (unsafe { (*(*meter)).scale }) * LongDouble([0, 0, 0, 0, 0, 0, 0, 128, 0, 64]),
// CHECK-NEXT:     ) + ((name.count_bytes() as u64) as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(export_name = "__slate_ld__meter_scale__rv_px_f80")]
// CHECK-NEXT: extern "C-unwind" fn meter_scale(meter: *mut meter, factor: LongDouble) {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*meter).scale *= factor;
// CHECK-NEXT:         (*meter).count += 1;
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn meter_less(a: *const meter, b: &meter) -> i32 {
// CHECK-NEXT:     ((unsafe { (*a).scale }) < (*b).scale) as i32
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn parse(text: &core::ffi::CStr, out: &mut LongDouble) -> i32 {
// CHECK-NEXT:     *out = __slate_f80_from_u64(text.count_bytes() as u64)
// CHECK-NEXT:         / LongDouble([0, 0, 0, 0, 0, 0, 0, 128, 0, 64]);
// CHECK-NEXT:     unsafe { *(text.as_ptr() as *const i8).add(0) as i32 }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[unsafe(export_name = "__slate_ld__total__rf80_pf80_i32")]
// CHECK-NEXT: extern "C-unwind" fn total(values: *const LongDouble, count: i32) -> LongDouble {
// CHECK-NEXT:     let mut sum: LongDouble = LongDouble([0, 0, 0, 0, 0, 0, 0, 0, 0, 0]);
// CHECK-NEXT:     for i in 0..count {
// CHECK-NEXT:         sum += unsafe { *values.offset(i as isize) };
// CHECK-NEXT:     }
// CHECK-NEXT:     sum
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn measure(values: &[LongDouble]) -> i32 {
// CHECK-NEXT:     let count: i32 = values.len() as i32;
// CHECK-NEXT:     let mut sum: i32 = 0;
// CHECK-NEXT:     for i in 0..count {
// CHECK-NEXT:         sum += __slate_f80_to_i32(values[i as usize]);
// CHECK-NEXT:     }
// CHECK-NEXT:     sum
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn complex_name(
// CHECK-NEXT:     value: &num_complex::Complex<LongDouble>,
// CHECK-NEXT:     name: &core::ffi::CStr,
// CHECK-NEXT: ) -> i32 {
// CHECK-NEXT:     __slate_f80_to_i32(unsafe { __slate_creall__rf80_cf80(*value) })
// CHECK-NEXT:         + ((name.count_bytes() as u64) as i32)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn buffer_add(buffer: *mut buffer, text: &core::ffi::CStr) -> i32 {
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*buffer).data = (*buffer).init.b.as_mut_ptr();
// CHECK-NEXT:     }
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = unsafe { (*buffer).size };
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         (*buffer).size = [[V_0]] + ((text.count_bytes() as u64) as i32);
// CHECK-NEXT:     }
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         strcpy(
// CHECK-NEXT:             (*buffer).data as *mut core::ffi::c_char,
// CHECK-NEXT:             (text.as_ptr() as *const i8) as *const core::ffi::c_char,
// CHECK-NEXT:         ) as *mut i8
// CHECK-NEXT:     };
// CHECK-NEXT:     unsafe { (*buffer).size }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn hooks_run(hooks: &mut hooks, name: &core::ffi::CStr) -> i32 {
// CHECK-NEXT:     let [[V_0]]: i32 = (*hooks).calls;
// CHECK-NEXT:     (*hooks).calls = [[V_0]] + ((name.count_bytes() as u64) as i32);
// CHECK-NEXT:     __slate_f80_to_i32(
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             __slate_icall__rf80_f80(
// CHECK-NEXT:                 core::mem::transmute::<Option<unsafe extern "C-unwind" fn(LongDouble) -> LongDouble>, *const ()>(
// CHECK-NEXT:                     (*hooks).apply,
// CHECK-NEXT:                 ),
// CHECK-NEXT:                 LongDouble([0, 0, 0, 0, 0, 0, 0, 192, 255, 63]),
// CHECK-NEXT:             )
// CHECK-NEXT:         },
// CHECK-NEXT:     ) + (*hooks).calls
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn hidden_new() -> *mut hidden {
// CHECK-NEXT:     core::ptr::addr_of_mut!(instance)
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: pub fn hidden_name(hidden: *mut hidden, name: &core::ffi::CStr) -> i32 {
// CHECK-NEXT:     __slate_f80_to_i32(
// CHECK-NEXT:         (unsafe { (*hidden).value }) * LongDouble([0, 0, 0, 0, 0, 0, 0, 128, 0, 64]),
// CHECK-NEXT:     ) + ((name.count_bytes() as u64) as i32)
// CHECK-NEXT: }
// CHECK-NOT: {{.}}
// SLATE-FILECHECK-END
