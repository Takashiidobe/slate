#include <assert.h>
#include <stdio.h>

#define CHECK(x) assert((x) > 0)
#define CHECK_MESSAGE(x) assert((x) && "from a macro")
#define FORWARD(x) assert(x)
#define CHECK_TWICE(x) \
  do {                 \
    assert(x);         \
    assert((x) > 1);   \
  } while (0)

static int calls;

static int bump(void) { return ++calls; }

static int operands(int n) {
  n > 1 ? assert(bump() > 0) : (void)0;
  n > 100 ? assert(0) : (void)0;
  return (assert(n > 1), assert(n > 2), n);
}

static int effects(int n) {
  assert(n++ > 0);
  assert(n-- > 1 && "braces {n} and \"quotes\" and \\");
  assert(bump() && bump());
  assert("text first" && n);
  assert(n && "caf\xc3\xa9");
  assert(n && "not utf-8 \xff");
  return n;
}

static int types(double d, const char *text, _Bool flag, int bits) {
  int array[2] = {1, 2};
  struct {
    unsigned low : 3;
  } field = {3};
  assert(d);
  assert(text);
  assert(flag);
  assert(array);
  assert(types);
  assert(field.low);
  assert(bits & 4);
  assert(sizeof(int[bits++]) > 4);
  return bits + array[1];
}

static int macros(int n) {
  CHECK(n);
  CHECK(n + 1);
  CHECK_MESSAGE(n);
  FORWARD(n > 1);
  FORWARD(n && "forwarded");
  CHECK_TWICE(n);
  if (n)
    assert(n);
  else
    assert(!n);
  for (int i = 0; i < 2; assert(i >= 0), i++)
    assert(i < 2);
  return n;
}

int main(void) {
  printf("%d\n", operands(3));
  printf("%d\n", effects(3));
  printf("%d\n", types(1.5, "text", 1, 4));
  printf("%d\n", macros(3));
  printf("%d\n", calls);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CHECK_MESSAGE {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         assert!(($x) != 0, "from a macro");
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CHECK_TWICE {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         assert!(($x) != 0);
// CHECK-NEXT:         assert!(($x) > 1);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! CHECK {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         assert!(($x) > 0);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: macro_rules! FORWARD {
// CHECK-NEXT:     ($x:expr) => {
// CHECK-NEXT:         assert!($x);
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(4))]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct __SlateRecord_assert_shapes_c_35 {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits0U0,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[bitfields::bitfield(u8, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits0U0 {
// CHECK-NEXT:         #[bits(3)]
// CHECK-NEXT:         pub low: u32,
// CHECK-NEXT:         #[bits(5, access = na)]
// CHECK-NEXT:         pub __slate_pad_1: u8,
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: fn bump() -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = (unsafe { calls }) + 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls = [[V_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn operands(n: i32) -> i32 {
// CHECK-NEXT:     if n > 1 {
// CHECK-NEXT:         assert!(bump() > 0);
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0i32;
// CHECK-NEXT:     }
// CHECK-NEXT:     if n > 100 {
// CHECK-NEXT:         panic!("assertion failed: 0");
// CHECK-NEXT:     } else {
// CHECK-NEXT:         0i32;
// CHECK-NEXT:     }
// CHECK-NEXT:     assert!(n > 1);
// CHECK-NEXT:     assert!(n > 2);
// CHECK-NEXT:     n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn effects(mut n: i32) -> i32 {
// CHECK-NEXT:     let [[V_0]]: i32 = n;
// CHECK-NEXT:     n = [[V_0]] + 1;
// CHECK-NEXT:     assert!([[V_0]] > 0);
// CHECK-NEXT:     let [[V_1:__v[0-9]+]]: i32 = n;
// CHECK-NEXT:     n = [[V_1]] - 1;
// CHECK-NEXT:     assert!([[V_1]] > 1, "braces {{[{][{]}}n}} and \"quotes\" and \\");
// CHECK-NEXT:     assert!(bump() != 0 && bump() != 0);
// CHECK-NEXT:     assert!(n != 0, "text first");
// CHECK-NEXT:     assert!(n != 0, "caf\u{e9}");
// CHECK-NEXT:     assert!(n != 0, "not utf-8 \u{fffd}");
// CHECK-NEXT:     n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: extern "C-unwind" fn types(d: f64, text: *const i8, flag: bool, mut bits: i32) -> i32 {
// CHECK-NEXT:     let mut array: [i32; 2] = [1, 2];
// CHECK-NEXT:     let field: __SlateRecord_assert_shapes_c_35 = {
// CHECK-NEXT:         let mut [[T_0:__t[0-9]+]]: __SlateRecord_assert_shapes_c_35 = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_0]].__slate_bits_0.__set_low(3u32);
// CHECK-NEXT:         [[T_0]]
// CHECK-NEXT:     };
// CHECK-NEXT:     assert!(d != 0.0f64);
// CHECK-NEXT:     assert!(!text.is_null());
// CHECK-NEXT:     assert!(flag);
// CHECK-NEXT:     assert!(!array.as_mut_ptr().is_null());
// CHECK-NEXT:     assert!(
// CHECK-NEXT:         ({
// CHECK-NEXT:             let __slate_function: Option<unsafe extern "C-unwind" fn(f64, *const i8, bool, i32) -> i32> = Some(
// CHECK-NEXT:                 types,
// CHECK-NEXT:             );
// CHECK-NEXT:             __slate_function
// CHECK-NEXT:         }) != None
// CHECK-NEXT:     );
// CHECK-NEXT:     assert!((field.__slate_bits_0.__get_low() as i32) != 0);
// CHECK-NEXT:     assert!(bits & 4 != 0);
// CHECK-NEXT:     let [[V_0]]: i32 = bits;
// CHECK-NEXT:     bits = [[V_0]] + 1;
// CHECK-NEXT:     assert!(([[V_0]] as u64).wrapping_mul(4) > 4);
// CHECK-NEXT:     bits + array[1]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn macros(n: i32) -> i32 {
// CHECK-NEXT:     CHECK!(n);
// CHECK-NEXT:     CHECK!(n + 1);
// CHECK-NEXT:     CHECK_MESSAGE!(n);
// CHECK-NEXT:     FORWARD!(n > 1);
// CHECK-NEXT:     FORWARD!(n != 0 && !(c"forwarded".as_ptr() as *mut i8).is_null());
// CHECK-NEXT:     CHECK_TWICE!(n);
// CHECK-NEXT:     if n != 0 {
// CHECK-NEXT:         assert!(n != 0);
// CHECK-NEXT:     } else {
// CHECK-NEXT:         assert!(n == 0);
// CHECK-NEXT:     }
// CHECK-NEXT:     let mut i: i32 = 0;
// CHECK-NEXT:     while i < 2 {
// CHECK-NEXT:         assert!(i < 2);
// CHECK-NEXT:         assert!(i >= 0);
// CHECK-NEXT:         i += 1;
// CHECK-NEXT:     }
// CHECK-NEXT:     n
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     println!("{}", operands(3i32));
// CHECK-NEXT:     println!("{}", effects(3i32));
// CHECK-NEXT:     println!("{}", types(1.5f64, c"text".as_ptr(), true, 4i32));
// CHECK-NEXT:     println!("{}", macros(3i32));
// CHECK-NEXT:     println!("{}", unsafe { calls });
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
