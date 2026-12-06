#include <stdio.h>
#include <string.h>

struct Point {
  int x;
  int y;
};

struct Shape {
  struct Point origin;
  struct Point size;
  int          tags[4];
  const char  *name;
};

struct Padded {
  char tag;
  long value;
};

struct Holder {
  long          id;
  struct Padded inner;
};

struct Flags {
  unsigned ready : 1;
  unsigned count : 31;
  int      extra;
};

union Word {
  char      byte;
  long long whole;
};

struct Tagged {
  long long  id;
  union Word word;
};

static struct Shape  static_shape  = {.size = {.y = 4}, .tags = {[1] = 6}};
static struct Padded static_padded = {.tag = 1};
static struct Holder static_holder = {.id = 2};
static struct Tagged static_tagged = {.id = 3};
static const char   *names[3]      = {[1] = "one"};

static int calls;

static int next(void) {
  return ++calls;
}

static int nonzero_bytes(const void *object, size_t size) {
  const unsigned char *bytes = object;
  int                  count = 0;
  for (size_t i = 0; i < size; i++) {
    count += bytes[i] != 0;
  }
  return count;
}

static int area(struct Shape shape) {
  return shape.size.x * shape.size.y + shape.origin.x;
}

int main(void) {
  struct Shape shape = {.size = {.x = next(), .y = next()}, .name = "shape"};
  printf("%d %d %d %d %s\n", shape.origin.x, shape.size.x, shape.size.y,
         shape.tags[3], shape.name);
  printf("%d\n", area((struct Shape){.size = {3, 5}}));

  int    ints[5]   = {next(), [3] = next()};
  double reals[3]  = {1.5};
  _Bool  flags[3]  = {[2] = 1};
  int   *ptrs[3]   = {[1] = &ints[3]};
  int    large[40] = {7, [39] = 8};
  printf("%d %d %d %d\n", ints[0], ints[1], ints[3], ints[4]);
  printf("%.1f %.1f %d %d\n", reals[0], reals[2], flags[0], flags[2]);
  printf("%d %d %d\n", ptrs[0] == NULL, *ptrs[1], ptrs[2] == NULL);
  printf("%d %d %d\n", large[0], large[20], large[39]);

  char zeros[64] = {0};
  printf("%d\n", nonzero_bytes(zeros, sizeof zeros));

  struct Flags bits = {.count = 9};
  printf("%d %d %d\n", bits.ready, bits.count, bits.extra);

  struct Padded padded = {.value = 11};
  struct Holder holder = {.id = 12};
  struct Tagged tagged = {.id = 13};
  printf("%d %ld\n", padded.tag, padded.value);
  printf("%ld %d %ld\n", holder.id, holder.inner.tag, holder.inner.value);
  printf("%lld %lld\n", tagged.id, tagged.word.whole);

  struct Shape same = {.size = {.y = 4}, .tags = {[1] = 6}};
  printf("%d\n", memcmp(&same, &static_shape, sizeof same));
  printf("%d %d %d\n", nonzero_bytes(&static_padded, sizeof static_padded),
         nonzero_bytes(&static_holder, sizeof static_holder),
         nonzero_bytes(&static_tagged, sizeof static_tagged));
  printf("%d %s %d\n", names[0] == NULL, names[1], names[2] == NULL);
  return 0;
}

// SLATE-FILECHECK-BEGIN x86_64-unknown-linux-gnu
// CHECK: {{^}}#![allow(non_camel_case_types, non_snake_case, non_upper_case_globals)]
// CHECK-NEXT: #![no_main]
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Point {
// CHECK-NEXT:     x: i32,
// CHECK-NEXT:     y: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Point {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         x: 0i32,
// CHECK-NEXT:         y: 0i32,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Shape {
// CHECK-NEXT:     origin: Point,
// CHECK-NEXT:     size: Point,
// CHECK-NEXT:     tags: [i32; 4],
// CHECK-NEXT:     name: *const i8,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Shape {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         origin: Point::ZERO,
// CHECK-NEXT:         size: Point::ZERO,
// CHECK-NEXT:         tags: [0i32; 4],
// CHECK-NEXT:         name: core::ptr::null(),
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Padded {
// CHECK-NEXT:     tag: i8,
// CHECK-NEXT:     value: i64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Padded {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         tag: 0i8,
// CHECK-NEXT:         value: 0i64,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Holder {
// CHECK-NEXT:     id: i64,
// CHECK-NEXT:     inner: Padded,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Holder {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         id: 0i64,
// CHECK-NEXT:         inner: Padded::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Flags {
// CHECK-NEXT:     __slate_bits_0: __slate_bits::__SlateBits5U0,
// CHECK-NEXT:     extra: i32,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: union Word {
// CHECK-NEXT:     byte: i8,
// CHECK-NEXT:     whole: i64,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Word {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         whole: 0i64,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C)]
// CHECK-NEXT: #[derive(Clone, Copy)]
// CHECK-NEXT: struct Tagged {
// CHECK-NEXT:     id: i64,
// CHECK-NEXT:     word: Word,
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: impl Tagged {
// CHECK-NEXT:     const ZERO: Self = Self {
// CHECK-NEXT:         id: 0i64,
// CHECK-NEXT:         word: Word::ZERO,
// CHECK-NEXT:     };
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: #[repr(C, align(16))]
// CHECK-NEXT: struct __SlateAlign16<T>(T);
// CHECK-EMPTY:
// CHECK-NEXT: unsafe impl<T> Sync for __SlateAlign16<T> {}
// CHECK-EMPTY:
// CHECK-NEXT: mod __slate_bits {
// CHECK-NEXT:     #[bitfields::bitfield(u32, c_names = true, new = false, from_into_bits = false, from_traits = false, default = false, debug = false, builder = false, bit_ops = false)]
// CHECK-NEXT:     pub struct __SlateBits5U0 {
// CHECK-NEXT:         #[bits(1)]
// CHECK-NEXT:         pub ready: u32,
// CHECK-NEXT:         #[bits(31)]
// CHECK-NEXT:         pub count: u32,
// CHECK-NEXT:     }
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: static mut static_shape: Shape = Shape {
// CHECK-NEXT:     size: Point { y: 4i32, ..Point::ZERO },
// CHECK-NEXT:     tags: [0i32, 6i32, 0i32, 0i32],
// CHECK-NEXT:     ..Shape::ZERO
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut static_padded: Padded = {
// CHECK-NEXT:     let mut [[T_0:__t[0-9]+]]: Padded = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].tag = 1i8;
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut static_holder: Holder = {
// CHECK-NEXT:     let mut [[T_0]]: Holder = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].id = 2i64;
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut static_tagged: Tagged = {
// CHECK-NEXT:     let mut [[T_0]]: Tagged = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     [[T_0]].id = 3i64;
// CHECK-NEXT:     [[T_0]]
// CHECK-NEXT: };
// CHECK-EMPTY:
// CHECK-NEXT: static mut names: __SlateAlign16<[*const i8; 3]> = __SlateAlign16(
// CHECK-NEXT:     [core::ptr::null::<i8>(), c"one".as_ptr(), core::ptr::null::<i8>()],
// CHECK-NEXT: );
// CHECK-EMPTY:
// CHECK-NEXT: static mut calls: i32 = unsafe { core::mem::zeroed() };
// CHECK-EMPTY:
// CHECK-NEXT: use slate_support::memcmp;
// CHECK-EMPTY:
// CHECK-NEXT: fn next() -> i32 {
// CHECK-NEXT:     let [[V_0:__v[0-9]+]]: i32 = (unsafe { calls }) + 1;
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         calls = [[V_0]];
// CHECK-NEXT:     }
// CHECK-NEXT:     [[V_0]]
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn nonzero_bytes(object: *const (), size: u64) -> i32 {
// CHECK-NEXT:     let bytes: *const u8 = object as *const u8;
// CHECK-NEXT:     let mut count: i32 = 0;
// CHECK-NEXT:     for i in 0..size {
// CHECK-NEXT:         count += ((unsafe { *bytes.add(i as usize) as i32 }) != 0) as i32;
// CHECK-NEXT:     }
// CHECK-NEXT:     count
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn area(shape: Shape) -> i32 {
// CHECK-NEXT:     shape.size.x * shape.size.y + shape.origin.x
// CHECK-NEXT: }
// CHECK-EMPTY:
// CHECK-NEXT: fn __slate_main() -> i32 {
// CHECK-NEXT:     let mut [[SLATE_COMPOUND_0:__slate_compound_[0-9]+]]: Shape = unsafe { core::mem::zeroed() };
// CHECK-NEXT:     let shape: Shape = Shape {
// CHECK-NEXT:         size: Point { x: next(), y: next() },
// CHECK-NEXT:         name: c"shape".as_ptr(),
// CHECK-NEXT:         ..Shape::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %d %d %d %s\n".as_ptr(),
// CHECK-NEXT:             shape.origin.x,
// CHECK-NEXT:             shape.size.x,
// CHECK-NEXT:             shape.size.y,
// CHECK-NEXT:             shape.tags[3],
// CHECK-NEXT:             shape.name,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{}",
// CHECK-NEXT:         area(
// CHECK-NEXT:             unsafe {
// CHECK-NEXT:                 *{
// CHECK-NEXT:                     [[SLATE_COMPOUND_0]] = Shape {
// CHECK-NEXT:                         size: Point { x: 3, y: 5 },
// CHECK-NEXT:                         ..Shape::ZERO
// CHECK-NEXT:                     };
// CHECK-NEXT:                     core::ptr::addr_of_mut!([[SLATE_COMPOUND_0]])
// CHECK-NEXT:                 }
// CHECK-NEXT:             },
// CHECK-NEXT:         )
// CHECK-NEXT:     );
// CHECK-NEXT:     let mut ints: __SlateAlign16<[i32; 5]> = __SlateAlign16(
// CHECK-NEXT:         [next(), 0i32, 0i32, next(), 0i32],
// CHECK-NEXT:     );
// CHECK-NEXT:     let reals: __SlateAlign16<[f64; 3]> = __SlateAlign16([1.5f64, 0.0f64, 0.0f64]);
// CHECK-NEXT:     let flags: [bool; 3] = [false, false, true];
// CHECK-NEXT:     let ptrs: __SlateAlign16<[*mut i32; 3]> = __SlateAlign16(
// CHECK-NEXT:         [
// CHECK-NEXT:             core::ptr::null_mut::<i32>(),
// CHECK-NEXT:             unsafe { ints.0.as_mut_ptr().add(3) },
// CHECK-NEXT:             core::ptr::null_mut::<i32>(),
// CHECK-NEXT:         ],
// CHECK-NEXT:     );
// CHECK-NEXT:     let large: __SlateAlign16<[i32; 40]> = __SlateAlign16(
// CHECK-NEXT:         {
// CHECK-NEXT:             let mut [[T_0]]: [i32; 40] = unsafe { core::mem::zeroed() };
// CHECK-NEXT:             [[T_0]][0] = 7i32;
// CHECK-NEXT:             [[T_0]][39] = 8i32;
// CHECK-NEXT:             [[T_0]]
// CHECK-NEXT:         },
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{} {} {} {}", ints.0[0], ints.0[1], ints.0[3], ints.0[4]);
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%.1f %.1f %d %d\n".as_ptr(),
// CHECK-NEXT:             reals.0[0],
// CHECK-NEXT:             reals.0[2],
// CHECK-NEXT:             flags[0] as i32,
// CHECK-NEXT:             flags[2] as i32,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         ptrs.0[0].is_null() as i32,
// CHECK-NEXT:         unsafe { *ptrs.0[1] },
// CHECK-NEXT:         ptrs.0[2].is_null() as i32
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{} {} {}", large.0[0], large.0[20], large.0[39]);
// CHECK-NEXT:     let mut zeros: __SlateAlign16<[i8; 64]> = __SlateAlign16([0i8; 64]);
// CHECK-NEXT:     let __slate_printf_arg0 = nonzero_bytes(
// CHECK-NEXT:         zeros.0.as_mut_ptr() as *const (),
// CHECK-NEXT:         core::mem::size_of::<[i8; 64]>() as u64,
// CHECK-NEXT:     );
// CHECK-NEXT:     println!("{}", __slate_printf_arg0);
// CHECK-NEXT:     let bits: Flags = {
// CHECK-NEXT:         let mut [[T_1:__t[0-9]+]]: Flags = unsafe { core::mem::zeroed() };
// CHECK-NEXT:         [[T_1]].__slate_bits_0.__set_count(9u32);
// CHECK-NEXT:         [[T_1]]
// CHECK-NEXT:     };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         bits.__slate_bits_0.__get_ready() as i32,
// CHECK-NEXT:         bits.__slate_bits_0.__get_count() as i32,
// CHECK-NEXT:         bits.extra
// CHECK-NEXT:     );
// CHECK-NEXT:     let padded: Padded = Padded {
// CHECK-NEXT:         value: 11,
// CHECK-NEXT:         ..Padded::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     let holder: Holder = Holder { id: 12, ..Holder::ZERO };
// CHECK-NEXT:     let tagged: Tagged = Tagged { id: 13, ..Tagged::ZERO };
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%d %ld\n".as_ptr(), padded.tag as i32, padded.value)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%ld %d %ld\n".as_ptr(),
// CHECK-NEXT:             holder.id,
// CHECK-NEXT:             holder.inner.tag as i32,
// CHECK-NEXT:             holder.inner.value,
// CHECK-NEXT:         )
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let _ = std::io::Write::flush(&mut std::io::stdout());
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(c"%lld %lld\n".as_ptr(), tagged.id, tagged.word.whole)
// CHECK-NEXT:     };
// CHECK-NEXT:     slate_support::__slate_flush_stdout();
// CHECK-NEXT:     let mut same: Shape = Shape {
// CHECK-NEXT:         size: Point { y: 4, ..Point::ZERO },
// CHECK-NEXT:         tags: [0, 6, 0, 0],
// CHECK-NEXT:         ..Shape::ZERO
// CHECK-NEXT:     };
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{}",
// CHECK-NEXT:         unsafe {
// CHECK-NEXT:             memcmp(
// CHECK-NEXT:                 core::ptr::addr_of_mut!(same) as *const core::ffi::c_void,
// CHECK-NEXT:                 core::ptr::addr_of_mut!(static_shape) as *const core::ffi::c_void,
// CHECK-NEXT:                 (core::mem::size_of::<Shape>() as u64) as usize,
// CHECK-NEXT:             ) as i32
// CHECK-NEXT:         }
// CHECK-NEXT:     );
// CHECK-NEXT:     println!(
// CHECK-NEXT:         "{} {} {}",
// CHECK-NEXT:         nonzero_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(static_padded) as *const (),
// CHECK-NEXT:             core::mem::size_of::<Padded>() as u64,
// CHECK-NEXT:         ),
// CHECK-NEXT:         nonzero_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(static_holder) as *const (),
// CHECK-NEXT:             core::mem::size_of::<Holder>() as u64,
// CHECK-NEXT:         ),
// CHECK-NEXT:         nonzero_bytes(
// CHECK-NEXT:             core::ptr::addr_of_mut!(static_tagged) as *const (),
// CHECK-NEXT:             core::mem::size_of::<Tagged>() as u64,
// CHECK-NEXT:         )
// CHECK-NEXT:     );
// CHECK-NEXT:     unsafe {
// CHECK-NEXT:         slate_support::printf(
// CHECK-NEXT:             c"%d %s %d\n".as_ptr(),
// CHECK-NEXT:             names.0[0].is_null() as i32,
// CHECK-NEXT:             names.0[1],
// CHECK-NEXT:             names.0[2].is_null() as i32,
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
