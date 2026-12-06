#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <uchar.h>

#pragma STDC FENV_ROUND FE_TONEAREST
#ifdef __STDC_IEC_60559_DFP__
#pragma STDC FENV_DEC_ROUND FE_DEC_TONEAREST
#endif

#warning C23 warning directive probe

#define C23_OPTIONAL(base, ...) ((base)__VA_OPT__(+(__VA_ARGS__)))

#define C23_TYPE_KIND(T) _Generic(T, int: 1, double: 2, char *: 3, default: 4)

#define C23_BRANCH_VALUE 1
#if 0
#define C23_ELIFDEF_VALUE 0
#elifdef C23_BRANCH_VALUE
#define C23_ELIFDEF_VALUE 23
#else
#define C23_ELIFDEF_VALUE 0
#endif

#if 0
#define C23_ELIFNDEF_VALUE 0
#elifndef C23_MISSING_VALUE
#define C23_ELIFNDEF_VALUE 29
#else
#define C23_ELIFNDEF_VALUE 0
#endif

#if __has_include(<stdint.h>)
#define C23_HAS_INCLUDE_VALUE 1
#else
#define C23_HAS_INCLUDE_VALUE 0
#endif

#if __has_embed("c23_embed.bin") == __STDC_EMBED_FOUND__
#define C23_HAS_EMBED_VALUE 1
#else
#define C23_HAS_EMBED_VALUE 0
#endif

#if __has_c_attribute(reproducible)
#define C23_REPRODUCIBLE_VALUE 1
#else
#define C23_REPRODUCIBLE_VALUE 0
#endif

#if __has_c_attribute(unsequenced)
#define C23_UNSEQUENCED_VALUE 1
#else
#define C23_UNSEQUENCED_VALUE 0
#endif

#ifdef __STDC_IEC_60559_DFP__
#define C23_DECIMAL_VALUE 1
#else
#define C23_DECIMAL_VALUE 0
#endif

#define C23_STORAGE_COMPOUND_VALUE 0

static const unsigned char c23_embedded[] = {
#embed "c23_embed.bin" limit(3)
};

enum C23Fixed : unsigned short { C23_FIXED_FIRST = 31, C23_FIXED_SECOND = 37 };

enum C23Wide { C23_WIDE_VALUE = 0x1ffffffff };

struct C23Empty {
  int first;
  int second;
};

typedef int C23Array[3];

[[deprecated("C23 deprecated attribute")]]
static int c23_deprecated_value = 41;

[[maybe_unused, maybe_unused]]
static int c23_maybe_unused_value = 43;

[[nodiscard("C23 nodiscard attribute")]]
static int c23_nodiscard_value(void) {
  return 47;
}

[[noreturn]]
static void c23_never_return(void) {
  exit(99);
}

static thread_local int c23_thread_value = 53;
static volatile int     c23_never_flag;

constexpr int c23_file_constant = 59;

static int c23_unnamed_parameter(int, int value) { return value; }

static int c23_label_declaration(int value) {
  goto c23_label;
c23_label:
  int result = value + 1;
  return result;
}

static void c23_label_before_brace(void) {
  goto c23_end;
c23_end:
}

static int c23_switch_fallthrough(int value) {
  int result = 0;
  switch (value) {
  case 1:
    result += 3;
    [[fallthrough]];
  case 2:
    result += 5;
    break;
  default:
    break;
  }
  return result;
}

static int c23_relaxed_variadic(...) {
  va_list arguments;
  int     first;
  int     second;
  va_start(arguments);
  first  = va_arg(arguments, int);
  second = va_arg(arguments, int);
  va_end(arguments);
  return first + second;
}

int main(void) {
  constexpr int          local_constant            = 61;
  alignas(32) int        aligned_value             = 3;
  auto                   inferred_value            = 67;
  typeof(inferred_value) same_type_value           = 71;
  const int              qualified_value           = 73;
  typeof_unqual(qualified_value) unqualified_value = 79;
  int \u03b1                                       = 5;
  signed _BitInt(17) signed_precise                = -12345;
  unsigned _BitInt(17) unsigned_precise            = 100000uwb;
  int                  binary_value                = 0b1010'0101;
  char8_t              utf8_character              = u8'Z';
  static const char8_t utf8_text[]                 = u8"\u03a9";
  struct C23Empty      empty_struct                = {};
  int                  empty_array[3]              = {};
  const C23Array       qualified_array             = {2, 3, 5};
  enum C23Fixed        fixed_value                 = C23_FIXED_SECOND;
  enum C23Wide         wide_value                  = C23_WIDE_VALUE;
  nullptr_t            null_value                  = nullptr;
  int                 *null_pointer                = nullptr;
  bool                 boolean_value               = true;
  bool                 false_value                 = false;
  int                  static_compound_value       = 83;
  int                  language_total;
  int                  attribute_total;
  int                  preprocessor_total;
  int                  type_total;
  int                  control_total;
  int                  removal_total;
#ifdef __STDC_IEC_60559_DFP__
  _Decimal32 decimal_value = 1.5df;
#endif

  static_assert(sizeof(binary_value) == sizeof(int));
  _Static_assert(sizeof(signed_precise) >= 3);
  static_assert(-1 == ~0);

  language_total =
      c23_file_constant + local_constant + inferred_value + same_type_value +
      unqualified_value + (int)signed_precise + (int)unsigned_precise +
      binary_value + aligned_value + alignof(int) + \u03b1 + utf8_character +
      (unsigned char)utf8_text[0] + (unsigned char)utf8_text[1] +
      empty_struct.first + empty_array[0] + qualified_array[0] +
      qualified_array[2] + fixed_value + (int)(wide_value == C23_WIDE_VALUE) +
      static_compound_value + C23_OPTIONAL(7) + C23_OPTIONAL(11, 13) +
      C23_TYPE_KIND(int) + C23_TYPE_KIND(double) + C23_TYPE_KIND(char *) +
      C23_TYPE_KIND(long);

  attribute_total    = c23_nodiscard_value();
  preprocessor_total = C23_ELIFDEF_VALUE + C23_ELIFNDEF_VALUE +
                       C23_HAS_INCLUDE_VALUE + C23_HAS_EMBED_VALUE +
                       C23_REPRODUCIBLE_VALUE + C23_UNSEQUENCED_VALUE +
                       C23_DECIMAL_VALUE + C23_STORAGE_COMPOUND_VALUE +
                       c23_embedded[0] + c23_embedded[1] + c23_embedded[2];
  type_total         = (null_value == nullptr) + (null_pointer == nullptr) +
                       boolean_value + !false_value + c23_thread_value;
  control_total = c23_unnamed_parameter(89, 97) + c23_label_declaration(101) +
                  c23_switch_fallthrough(1) + c23_relaxed_variadic(103, 107);
  removal_total = (__STDC_VERSION__ == 202311L);

  if (c23_never_flag) {
    c23_never_return();
  }
  c23_label_before_brace();

  printf("%d %d %d %d %d %d\n", language_total, attribute_total,
         preprocessor_total, type_total, control_total, removal_total);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![feature(thread_local)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[deprecated(note = "C23 warning directive probe")]
// CHECK-NEXT: const __SLATE_WARNING_0: () = {};
// CHECK-EMPTY:
// CHECK-NEXT: const _: () = __SLATE_WARNING_0;
// CHECK-EMPTY:
// CHECK-NEXT: const C23_DECIMAL_VALUE: i32 = 0i32;
// CHECK-EMPTY:
// CHECK-NEXT: const C23_ELIFDEF_VALUE: i32 = 23i32;
// CHECK-EMPTY:
// CHECK-NEXT: const C23_ELIFNDEF_VALUE: i32 = 29i32;
// CHECK-EMPTY:
// CHECK-NEXT: const C23_HAS_EMBED_VALUE: i32 = 1i32;
// CHECK-EMPTY:
// CHECK-NEXT: const C23_HAS_INCLUDE_VALUE: i32 = 1i32;
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! C23_OPTIONAL {
// CHECK-NEXT:     ($base:expr, $__VA_ARGS__:expr) => {
// CHECK-NEXT:         ($base) + $__VA_ARGS__
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! C23_OPTIONAL__2 {
// CHECK-NEXT:     ($base:expr) => {
// CHECK-NEXT:         $base
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: const C23_REPRODUCIBLE_VALUE: i32 = 0i32;
// CHECK-EMPTY:
// CHECK-NEXT: const C23_STORAGE_COMPOUND_VALUE: i32 = 0i32;
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! C23_TYPE_KIND {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         4i32
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! C23_TYPE_KIND__2 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         1i32
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! C23_TYPE_KIND__3 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         2i32
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! C23_TYPE_KIND__4 {
// CHECK-NEXT:     () => {
// CHECK-NEXT:         3i32
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: const C23_UNSEQUENCED_VALUE: i32 = 0i32;
// CHECK-EMPTY:
// CHECK-NEXT: static c23_embedded: [u8; 3] = [67, 50, 51];
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(32))]
// CHECK-NEXT: struct __SlateAlign32<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign32<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct C23Empty {
// CHECK-NEXT:     first: i32,
// CHECK-NEXT:     second: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl C23Empty {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         first: 0i32,
// CHECK-NEXT:         second: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut c23_deprecated_value: i32 = 41;
// CHECK-EMPTY:
// CHECK-NEXT: static mut c23_maybe_unused_value: i32 = 43;
// CHECK-EMPTY:
// CHECK-NEXT: fn c23_nodiscard_value() -> i32 {
// CHECK-NEXT:     47
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn c23_never_return() {
// CHECK-NEXT:     std::process::exit(99i32);
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[thread_local]
// CHECK-NEXT: static mut c23_thread_value: i32 = 53;
// CHECK-EMPTY:
// CHECK-NEXT: static mut c23_never_flag: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: static c23_file_constant: i32 = 59;
// CHECK-EMPTY:
// CHECK-NEXT: fn c23_unnamed_parameter([[V_0:__v[0-9]+]]: i32, value: i32) -> i32 {
// CHECK-NEXT:     value
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn c23_label_declaration(value: i32) -> i32 {
// CHECK-NEXT:     let result: i32 = value + 1;
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn c23_label_before_brace() {}
// CHECK-EMPTY:
// CHECK-NEXT: fn c23_switch_fallthrough(value: i32) -> i32 {
// CHECK-NEXT:     let mut result: i32 = 0;
// CHECK-NEXT:     match value {
// CHECK-NEXT:         1 => {
// CHECK-NEXT:             result += 3;
// CHECK-NEXT:             result += 5;
// CHECK-NEXT:         }
// CHECK-NEXT:         2 => {
// CHECK-NEXT:             result += 5;
// CHECK-NEXT:         }
// CHECK-NEXT:         _ => {}
// CHECK-NEXT:     }
// CHECK-NEXT:     result
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: unsafe extern "C-unwind" fn c23_relaxed_variadic(mut __va_args: ...) -> i32 {
// CHECK-NEXT:     let mut arguments: core::ffi::VaList<'static> = unsafe {
// CHECK-NEXT:         core::mem::transmute::<core::ffi::VaList<'_>, core::ffi::VaList<'static>>(
// CHECK-NEXT:             __va_args.clone(),
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     let first: i32 = unsafe { arguments.next_arg::<i32>() };
// CHECK-NEXT:     let second: i32 = unsafe { arguments.next_arg::<i32>() };
// CHECK-NEXT:     first + second
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let local_constant: i32 = 61;
// CHECK-NEXT:     let aligned_value: __SlateAlign32<i32> = __SlateAlign32(3i32);
// CHECK-NEXT:     let inferred_value: i32 = 67;
// CHECK-NEXT:     let same_type_value: i32 = 71;
// CHECK-NEXT:     let qualified_value: i32 = 73;
// CHECK-NEXT:     let unqualified_value: i32 = 79;
// CHECK-NEXT:     let α: i32 = 5;
// CHECK-NEXT:     let signed_precise: i32 = -12345;
// CHECK-NEXT:     let unsigned_precise: u32 = 100000;
// CHECK-NEXT:     let binary_value: i32 = 0b10100101;
// CHECK-NEXT:     let utf8_character: u8 = b'Z';
// CHECK-NEXT:     let empty_struct: C23Empty = C23Empty { ..C23Empty::ZERO };
// CHECK-NEXT:     let empty_array: [i32; 3] = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: [i32; 3] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     let qualified_array: [i32; 3] = [2, 3, 5];
// CHECK-NEXT:     let fixed_value: u16 = 37;
// CHECK-NEXT:     let wide_value: u64 = 8589934591;
// CHECK-NEXT:     let null_value: *mut () = core::ptr::null_mut::<()>();
// CHECK-NEXT:     let null_pointer: Option<&i32> = None;
// CHECK-NEXT:     let boolean_value: bool = true;
// CHECK-NEXT:     let false_value: bool = false;
// CHECK-NEXT:     let static_compound_value: i32 = 83;
// CHECK-NEXT:     let language_total: i32 = (((unsafe { c23_file_constant }) + local_constant
// CHECK-NEXT:             + inferred_value + same_type_value + unqualified_value
// CHECK-NEXT:             + (signed_precise as i32) + ((unsigned_precise as u32) as i32) + binary_value
// CHECK-NEXT:             + aligned_value.0) as u64)
// CHECK-NEXT:         .wrapping_add(core::mem::align_of::<i32>() as u64)
// CHECK-NEXT:         .wrapping_add(α as u64)
// CHECK-NEXT:         .wrapping_add(utf8_character as u64)
// CHECK-NEXT:         .wrapping_add((utf8_text[0] as u8) as u64)
// CHECK-NEXT:         .wrapping_add((utf8_text[1] as u8) as u64)
// CHECK-NEXT:         .wrapping_add(empty_struct.first as u64)
// CHECK-NEXT:         .wrapping_add(empty_array[0] as u64)
// CHECK-NEXT:         .wrapping_add(qualified_array[0] as u64)
// CHECK-NEXT:         .wrapping_add(qualified_array[2] as u64)
// CHECK-NEXT:         .wrapping_add(fixed_value as u64)
// CHECK-NEXT:         .wrapping_add(((wide_value == 8589934591) as i32) as u64)
// CHECK-NEXT:         .wrapping_add(static_compound_value as u64)
// CHECK-NEXT:         .wrapping_add(C23_OPTIONAL__2!(7i32) as u64)
// CHECK-NEXT:         .wrapping_add(C23_OPTIONAL!(11i32, 13i32) as u64)
// CHECK-NEXT:         .wrapping_add(C23_TYPE_KIND__2!() as u64)
// CHECK-NEXT:         .wrapping_add(C23_TYPE_KIND__3!() as u64)
// CHECK-NEXT:         .wrapping_add(C23_TYPE_KIND__4!() as u64)
// CHECK-NEXT:         .wrapping_add(C23_TYPE_KIND!() as u64) as i32;
// CHECK-NEXT:     let attribute_total: i32 = c23_nodiscard_value();
// CHECK-NEXT:     let preprocessor_total: i32 = C23_ELIFDEF_VALUE + C23_ELIFNDEF_VALUE
// CHECK-NEXT:         + C23_HAS_INCLUDE_VALUE + C23_HAS_EMBED_VALUE + C23_REPRODUCIBLE_VALUE
// CHECK-NEXT:         + C23_UNSEQUENCED_VALUE + C23_DECIMAL_VALUE + C23_STORAGE_COMPOUND_VALUE
// CHECK-NEXT:         + (c23_embedded[0] as i32) + (c23_embedded[1] as i32) + (c23_embedded[2] as i32);
// CHECK-NEXT:     let type_total: i32 = (null_value.is_null() as i32) + (null_pointer.is_none() as i32)
// CHECK-NEXT:         + (boolean_value as i32) + (!false_value as i32) + unsafe { c23_thread_value };
// CHECK-NEXT:     let control_total: i32 = c23_unnamed_parameter(89i32, 97i32)
// CHECK-NEXT:         + c23_label_declaration(101i32) + c23_switch_fallthrough(1i32)
// CHECK-NEXT:         + unsafe { c23_relaxed_variadic(103i32, 107i32) };
// CHECK-NEXT:     let removal_total: i32 = true as i32;
// CHECK-NEXT:     if (unsafe { core::ptr::read_volatile(core::ptr::addr_of!(c23_never_flag)) }) != 0 {
// CHECK-NEXT:         c23_never_return();
// CHECK-NEXT:         unsafe { core::hint::unreachable_unchecked() };
// CHECK-NEXT:     }
// CHECK-NEXT:     c23_label_before_brace();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {} {} {} {}",
// CHECK-NEXT:         language_total,
// CHECK-NEXT:         attribute_total,
// CHECK-NEXT:         preprocessor_total,
// CHECK-NEXT:         type_total,
// CHECK-NEXT:         control_total,
// CHECK-NEXT:         removal_total
// CHECK-NEXT:     );
// CHECK-NEXT:     0
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static utf8_text: [u8; 3] = *b"\xce\xa9\0";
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
